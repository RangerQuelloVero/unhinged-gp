#include <kamek.hpp>
#include <MarioKartWii/Kart/KartDamage.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <UI/UI.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <Unhinged/Modes.hpp>

//Bubble Shield: for a few seconds no hit does anything, blue shell included.
//Online every console learns of the use and protects that player; hits are decided by the console which drives it

namespace Unhinged {
namespace Items {

static const u32 DURATION = 7 * 60; //frames
static const int MAX_PLAYERS = 24;

static u32 protectedUntil[MAX_PLAYERS]; //race frame

static u32 FramesLeft(u8 playerId) {
    if(playerId >= MAX_PLAYERS) return 0;
    const u32 now = Raceinfo::sInstance->raceFrames;
    return protectedUntil[playerId] > now ? protectedUntil[playerId] - now : 0;
}

//volatile: otherwise it becomes a jump into memset, which the WiiCompiled translator does not see as a function
static void Reset() { for(int i = 0; i < MAX_PLAYERS; ++i) static_cast<volatile u32&>(protectedUntil[i]) = 0; }
static RaceLoadHook reset(Reset);

class BubbleShield : public NewItem {
public:
    //the icon takes the place of the mega thundercloud's, which this mod does not use
    BubbleShield() : NewItem("megaTC", CAT_DEFENSE, 2, false) {}

    void OnUse(Item::Player& player) const override {
        if(player.id < MAX_PLAYERS) protectedUntil[player.id] = Raceinfo::sInstance->raceFrames + DURATION;
        player.inventory.RemoveItems(1);
    }
};
static BubbleShield bubbleShield;

//In front of Kart::Damage::SetDamage, which every hit goes through
static bool SetDamageUnlessShielded(Kart::Damage* damage, DamageType newDamage, u32 r5, bool affectsMegas,
    DamageType* appliedDamage, u32 playerObjIdx, u32 r9) {
    if(FramesLeft(damage->GetPlayerIdx()) > 0) return false;
    return damage->Kart::Damage::SetDamage(newDamage, r5, affectsMegas, appliedDamage, playerObjIdx, r9);
}
kmWritePointer(0x808b5014, SetDamageUnlessShielded); //vtable
kmCall(0x80569f54, SetDamageUnlessShielded);
kmCall(0x80569fdc, SetDamageUnlessShielded);
kmCall(0x8058d6b8, SetDamageUnlessShielded);

//Lightning shrinks before it damages, so it needs its own check
static u32 ApplyLightningUnlessShielded(Kart::Movement* movement) {
    if(FramesLeft(movement->GetPlayerIdx()) > 0) return 0; //as for karts which are immune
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
        const u32 seconds = (FramesLeft(this->GetPlayerId()) + 59) / 60;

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
