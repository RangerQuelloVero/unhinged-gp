#include <kamek.hpp>
#include <MarioKartWii/GlobalFunctions.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Item/ItemPlayer.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Objects/Object.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <Unhinged/Items/Boo.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <Unhinged/Items/Reserve.hpp>
#include <Unhinged/Modes.hpp>
#include <Unhinged/Rules.hpp>

//Second item, as in Mario Kart 8 Deluxe: with an item in hand (or in the roulette) the next box fills a reserve,
//which comes to hand once the window is empty. The game still sees one item per kart: the reserve is ours.
//Online each console keeps the reserve of its own karts, the others only ever see the item in hand

extern "C" void Itembox_Update(Object* box);

namespace Unhinged {
namespace Items {

static const int MAX_PLAYERS = 24;
static const u32 HAND_OVER_FRAMES = 30; //the window stays empty this long before the reserve comes in
static const u32 BOX_COOLDOWN = 150; //frames after the box of the first item before one can fill the reserve
static const u32 SPIN_FRAMES = 60; //of the reserve's own roulette

static ItemId reserve[MAX_PLAYERS];
static u32 emptyFrames[MAX_PLAYERS];
static u32 filledAt[MAX_PLAYERS]; //race frame, for the animation
static u32 boxAt[MAX_PLAYERS]; //race frame of the box which gave the item in hand

static void Reset() {
    ForgetItemSlot(); //not last: as a tail jump it hides the next function from the PC translator
    for(int i = 0; i < MAX_PLAYERS; ++i) {
        reserve[i] = ITEM_NONE;
        emptyFrames[i] = 0;
        boxAt[i] = 0;
    }
}
static RaceLoadHook reserveReset(Reset);

//Takes the place of the calls made by the item boxes: the game ignores a box if there already is an item
static void GoThroughBox(Item::Player& player, u16 boxType, u16 cpuBoxType, u32 lotteryType) {
    const bool taken = player.inventory.currentItemId != ITEM_NONE || player.roulette.isTheRouletteSpinning != 0;
    const u8 id = player.id;
    if(!taken || id >= MAX_PLAYERS || player.isRemote || reserve[id] != ITEM_NONE
        || !IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode) || !Rules::HasSecondItem()) {
        if(!taken && id < MAX_PLAYERS) boxAt[id] = Raceinfo::sInstance->raceFrames;
        player.DecideItem(boxType, cpuBoxType, lotteryType);
        return;
    }
    if((Raceinfo::sInstance->players[id]->stateFlags & 2) != 0) return; //has finished
    if(Raceinfo::sInstance->raceFrames - boxAt[id] < BOX_COOLDOWN) return; //too close to the first box
    reserve[id] = PickReserveItem(player);
    filledAt[id] = Raceinfo::sInstance->raceFrames;
}
kmCall(0x80828d70, GoThroughBox);
kmCall(0x80828da4, GoThroughBox);

static void UpdateReserves() {
    if(Item::Manager::sInstance == nullptr || Raceinfo::sInstance->stage != RACESTAGE_RACE) return;
    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    for(u32 id = 0; id < playerCount && id < MAX_PLAYERS; ++id) {
        if(reserve[id] == ITEM_NONE) continue;
        Item::Player& player = Item::Manager::sInstance->players[id];
        //A ghost keeps its window free for what the Boo brings
        if(player.inventory.currentItemId != ITEM_NONE || player.roulette.isTheRouletteSpinning != 0
            || player.inventory.loseDelayDueToDmg != 0 || GhostFramesLeft(id) != 0
            || Raceinfo::sInstance->raceFrames - filledAt[id] < SPIN_FRAMES) {
            emptyFrames[id] = 0;
            continue;
        }
        if(++emptyFrames[id] < HAND_OVER_FRAMES) continue;
        const ItemId item = reserve[id];
        reserve[id] = ITEM_NONE;
        emptyFrames[id] = 0;
        //if too many of it are around by now, another one is drawn
        ItemId given = item;
        if(!Item::Manager::IsThereCapacityForItem(given)) given = PickReserveItem(player);
        player.inventory.SetItem(given == ITEM_NONE ? MUSHROOM : given, false);
    }
}
static RaceFrameHook reserveFrame(UpdateReserves);

//A Bullet Bill flies through the boxes without the game taking notice: here it is looked for by hand.
//If the game notices too, the second time does nothing: the window or the reserve is already taken
static const u32 IN_A_BULLET = 0x8000000; //bit of Kart::Status::bitfield2
static const float BILL_REACH = 450.0f; //it follows the middle of the road, the boxes stand beside each other

//The game's header of the item box does not compile: the box is used as the object it is, plus this one field
static const u32 BOX_IS_ACTIVE = 0xB0; //offset of a u32, 0 while the box is broken

static void UpdateBox(Object& box) {
    Itembox_Update(&box);
    if(*reinterpret_cast<const u32*>(reinterpret_cast<const u8*>(&box) + BOX_IS_ACTIVE) == 0) return;
    if(Item::Manager::sInstance == nullptr || Kart::Manager::sInstance == nullptr
        || Raceinfo::sInstance->stage != RACESTAGE_RACE) return;
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    if(!IsUnhingedRace(scenario.settings.gamemode)) return;
    for(u32 id = 0; id < scenario.playerCount && id < MAX_PLAYERS; ++id) {
        Item::Player& player = Item::Manager::sInstance->players[id];
        if(player.isRemote
            || (Kart::Manager::sInstance->players[id]->pointers.kartStatus->bitfield2 & IN_A_BULLET) == 0) continue;
        const Vec3& kart = player.GetPosition();
        const float x = kart.x - box.position.x;
        const float y = kart.y - box.position.y;
        const float z = kart.z - box.position.z;
        if(x * x + y * y + z * z > BILL_REACH * BILL_REACH) continue;
        GoThroughBox(player, 0, 0, 0);
    }
}
kmWritePointer(0x808d7bd4, UpdateBox); //Objects::Itembox::Update

//The reserve on screen: a smaller copy of the game's item window, with its glass box, beside it. Same layout and pictures,
//which are already loaded for the window itself
static const float OFFSET_X = 40.0f; //layout units from the middle of the game's window
static const float SIZE = 0.5f;
static const u32 POP_FRAMES = 14; //it arrives: from nothing to a bit too big, then its size
static const float POP_EXTRA = 0.45f;
static const u32 ROLL_FRAMES = 4; //each picture of the roulette
static const float ROLL_DROP = 16.0f; //how far it falls while shown
static const u32 SLIDE_FRAMES = 10; //the last ones of the wait: it grows while going to the game's window

class CtrlRaceReserve : public CtrlRaceBase {
public:
    static u32 Count() {
        const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
        return IsUnhingedRace(scenario.settings.gamemode) ? scenario.localPlayerCount : 0;
    }
    static void Create(Page& page, u32 index, u32 count) {
        for(u32 i = 0; i < count; ++i) {
            CtrlRaceReserve* control = new(CtrlRaceReserve);
            page.AddControl(index + i, *control, 0);
            control->Load(count, i);
        }
    }
    void OnUpdate() override {
        this->UpdatePausePosition();
        const u8 playerId = this->GetPlayerId();
        const ItemId item = playerId < MAX_PLAYERS ? reserve[playerId] : ITEM_NONE;
        this->SetPaneVisibility("item_next_null", false);
        this->SetPaneVisibility("item_curr_null", item != ITEM_NONE);
        if(item == ITEM_NONE) return;

        nw4r::lyt::Pane* pane = this->layout.GetPaneByName("item_curr_null");
        float x = OFFSET_X;
        float size = SIZE;
        const u32 age = Raceinfo::sInstance->raceFrames - filledAt[playerId];
        const bool spinning = age < SPIN_FRAMES;
        if(!spinning && age - SPIN_FRAMES < POP_FRAMES) {
            const float t = static_cast<float>(age - SPIN_FRAMES) / POP_FRAMES;
            const float peak = 0.7f; //part of the pop at which it is biggest
            size *= t < peak ? 1.0f + POP_EXTRA * t / peak : 1.0f + POP_EXTRA * (1.0f - t) / (1.0f - peak);
        }
        if(emptyFrames[playerId] > HAND_OVER_FRAMES - SLIDE_FRAMES) {
            const float t = static_cast<float>(emptyFrames[playerId] - (HAND_OVER_FRAMES - SLIDE_FRAMES)) / SLIDE_FRAMES;
            const float eased = t * t;
            x *= 1.0f - eased;
            size += (1.0f - size) * eased;
        }
        pane->trans.x = x;
        pane->trans.y = 0.0f;
        pane->scale.x = size;
        pane->scale.z = size;
        //While it rolls, the items of the game pass by one after the other
        const ItemId drawn = spinning ? static_cast<ItemId>(age / ROLL_FRAMES % BLOOPER) : item;
        this->layout.GetPaneByName("item_curr")->trans.y =
            spinning ? ROLL_DROP * (0.5f - static_cast<float>(age % ROLL_FRAMES) / ROLL_FRAMES) : 0.0f;
        const NewItem* added = NewItem::FromId(drawn);
        const bool triple = drawn == TRIPLE_MUSHROOM || drawn == TRIPLE_GREEN_SHELL || drawn == TRIPLE_RED_SHELL
            || drawn == TRIPLE_BANANA;
        const char* icon = added != nullptr ? added->iconPane : GetItemIconPaneName(drawn, triple ? 3 : 1);
        if(this->PicturePaneExists(icon)) this->SetPicturePane("item_curr", icon);
    }
private:
    void Load(u32 screens, u32 screen) {
        this->hudSlotId = screen;
        char variant[0x20];
        snprintf(variant, 0x20, "CtrlRaceItemWindow_%d_%d", screens == 1 ? 1 : (screens == 2 ? 2 : 4), screen);
        ControlLoader loader(this);
        loader.Load("game_image", "item_window_new", variant, nullptr);
        this->LoadPictureLayout("game_image", "item"); //the pictures of the items, without it any icon crashes
    }
};
static Pulsar::UI::CustomCtrlBuilder RESERVE_WINDOW(CtrlRaceReserve::Count, CtrlRaceReserve::Create);

}//namespace Items
}//namespace Unhinged
