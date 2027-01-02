#include <kamek.hpp>
#include <MarioKartWii/Kart/KartDamage.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <UI/UI.hpp>
#include <Unhinged/Items/BubbleShield.hpp>
#include <Unhinged/Items/Boo.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <Unhinged/Modes.hpp>

//Bubble Shield: for a few seconds no hit does anything, blue shell included. A sphere surrounds who has it.
//During the item rain bubbles also fall on the road, and touching one gives the shield at once.
//Online every console learns of the use and protects that player; hits are decided by the console which drives it

namespace Unhinged {
namespace Items {

static const u32 DURATION = 7 * 60; //frames
static const int MAX_PLAYERS = 24;

static u32 protectedUntil[MAX_PLAYERS]; //race frame

u32 ShieldFramesLeft(u8 playerId) {
    if(playerId >= MAX_PLAYERS) return 0;
    const u32 now = Raceinfo::sInstance->raceFrames;
    return protectedUntil[playerId] > now ? protectedUntil[playerId] - now : 0;
}

//volatile: otherwise it becomes a jump into memset, which the WiiCompiled translator does not see as a function
static const int MAX_BUBBLES = 16; //on the road at once, the oldest makes way
static const float FALL_SPEED = 15.0f; //per frame
static const float REST_HEIGHT = 80.0f; //middle of a lying bubble, above the road
static const float PICKUP_RADIUS = 90.0f;
static const float SHIELD_RADIUS = 170.0f; //around a kart
static const float TOUCH_DISTANCE = 180.0f;
static const float TOUCH_HEIGHT = 400.0f;
static const u32 LIFETIME = 20 * 60;
static const u32 BLINK = 90; //frames before the end in which the shield flickers

struct Bubble {
    Vec3 position;
    float rest;
    u32 until; //race frame at which it goes away, 0 for none
};
static Bubble bubbles[MAX_BUBBLES];
static u32 nextBubble;

static void Reset() {
    for(int i = 0; i < MAX_PLAYERS; ++i) static_cast<volatile u32&>(protectedUntil[i]) = 0;
    for(int i = 0; i < MAX_BUBBLES; ++i) static_cast<volatile u32&>(bubbles[i].until) = 0;
}
static RaceLoadHook reset(Reset);

void DropBubble(const Vec3& position, float ground) {
    Bubble& bubble = bubbles[nextBubble++ % MAX_BUBBLES];
    bubble.position = position;
    bubble.rest = ground + REST_HEIGHT;
    bubble.until = Raceinfo::sInstance->raceFrames + LIFETIME;
}

//Every console checks every kart: the bubbles fall in the same places on all of them
static void UpdateBubbles() {
    if(Item::Manager::sInstance == nullptr) return;
    const u32 now = Raceinfo::sInstance->raceFrames;
    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    for(int i = 0; i < MAX_BUBBLES; ++i) {
        Bubble& bubble = bubbles[i];
        if(bubble.until <= now) continue;
        if(bubble.position.y > bubble.rest) bubble.position.y -= FALL_SPEED;
        for(u32 id = 0; id < playerCount && id < MAX_PLAYERS; ++id) {
            const Vec3& kart = Item::Manager::sInstance->players[id].GetPosition();
            const float x = kart.x - bubble.position.x;
            const float y = kart.y - bubble.position.y;
            const float z = kart.z - bubble.position.z;
            if(x * x + z * z > TOUCH_DISTANCE * TOUCH_DISTANCE || y > TOUCH_HEIGHT || y < -TOUCH_HEIGHT) continue;
            protectedUntil[id] = now + DURATION;
            bubble.until = 0;
            break;
        }
    }
}
static RaceFrameHook updateBubbles(UpdateBubbles);

void DrawBubble(const float view[3][4], const Vec3& centre, float radius); //BubbleDraw.cpp

void DrawBubbles(const float view[3][4]) {
    const u32 now = Raceinfo::sInstance->raceFrames;
    for(int i = 0; i < MAX_BUBBLES; ++i) {
        if(bubbles[i].until > now) DrawBubble(view, bubbles[i].position, PICKUP_RADIUS);
    }
    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    for(u32 id = 0; id < playerCount && id < MAX_PLAYERS; ++id) {
        const u32 left = ShieldFramesLeft(id);
        if(left == 0 || (left < BLINK && (left & 8) != 0)) continue;
        Vec3 centre = Item::Manager::sInstance->players[id].GetPosition();
        centre.y += 50.0f;
        DrawBubble(view, centre, SHIELD_RADIUS);
    }
}

class BubbleShield : public NewItem {
public:
    //the icon takes the place of the mega thundercloud's, which this mod does not use
    BubbleShield() : NewItem(22, "megaTC", CAT_DEFENSE, 2, false) {}

    void OnUse(Item::Player& player) const override {
        if(player.id < MAX_PLAYERS) protectedUntil[player.id] = Raceinfo::sInstance->raceFrames + DURATION;
        player.inventory.RemoveItems(1);
    }
};
static BubbleShield bubbleShield;

//Shielded, or turned into a ghost by the Boo
static bool IsProtected(u8 playerId) { return ShieldFramesLeft(playerId) > 0 || GhostFramesLeft(playerId) > 0; }

//In front of Kart::Damage::SetDamage, which every hit goes through
static bool SetDamageUnlessShielded(Kart::Damage* damage, DamageType newDamage, u32 r5, bool affectsMegas,
    DamageType* appliedDamage, u32 playerObjIdx, u32 r9) {
    if(IsProtected(damage->GetPlayerIdx())) return false;
    return damage->Kart::Damage::SetDamage(newDamage, r5, affectsMegas, appliedDamage, playerObjIdx, r9);
}
kmWritePointer(0x808b5014, SetDamageUnlessShielded); //vtable
kmCall(0x80569f54, SetDamageUnlessShielded);
kmCall(0x80569fdc, SetDamageUnlessShielded);
kmCall(0x8058d6b8, SetDamageUnlessShielded);

//Lightning shrinks before it damages, so it needs its own check
static u32 ApplyLightningUnlessShielded(Kart::Movement* movement) {
    //the shield stops it, and it passes through a Boo's ghost: no shrinking, no spin and the item stays
    const u8 id = movement->GetPlayerIdx();
    if(IsProtected(id) || GhostFramesLeft(id) > 0) return 0; //as for karts which are immune
    return movement->ApplyLightning();
}
kmCall(0x80798790, ApplyLightningUnlessShielded);

//Seconds of protection left, under the item window
class CtrlRaceShield : public CtrlRaceBase {
public:
    static u32 Count() {
        const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
        const GameMode mode = scenario.settings.gamemode;
        return IsUnhingedRace(mode) && scenario.localPlayerCount == 1 ? 1 : 0;
    }
    static void Create(Page& page, u32 index, u32) {
        CtrlRaceShield* label = new(CtrlRaceShield);
        page.AddControl(index, *label, 0);
        label->Load();
    }
    void OnUpdate() override {
        this->UpdatePausePosition();
        const u32 seconds = (ShieldFramesLeft(this->GetPlayerId()) + 59) / 60;

        nw4r::lyt::Pane* textBox = this->layout.GetPaneByName("TextBox_00");
        textBox->trans.x = 22.0f;
        textBox->trans.y = seconds == 0 ? 2000.0f : 261.0f; //off screen when there is no shield
        if(seconds == 0 || seconds == this->shown) return;
        this->shown = seconds;

        swprintf(this->text, 16, L"SCUDO %d", seconds);
        Text::Info info;
        info.strings[0] = this->text;
        this->SetMessage(Pulsar::UI::BMG_TEXT, &info);
    }
private:
    void Load() {
        this->hudSlotId = 0;
        this->shown = 0;
        ControlLoader loader(this);
        loader.Load("game_image", "CTInfo", "CTInfo", nullptr);
    }
    u32 shown;
    wchar_t text[16];
};
static Pulsar::UI::CustomCtrlBuilder SHIELD(CtrlRaceShield::Count, CtrlRaceShield::Create);

}//namespace Items
}//namespace Unhinged
