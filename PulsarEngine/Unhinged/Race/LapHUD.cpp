#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <UI/UI.hpp>

//The game's lap counter only has one digit per number: replace it with a text one.
//Single screen only for now, split screen keeps the original
#include <Unhinged/Modes.hpp>
#include <Unhinged/Race/LapCount.hpp>

extern "C" u8 SCGetAspectRatio(); //of the console's settings: 0 is 4:3, 1 is 16:9

namespace Unhinged {
namespace Race {

//Offset of the text from the place where CTInfo.brctr puts it, y goes up
static const float LAPHUD_X = 570.0f; //16:9
//CTInfo.brctr puts its control 110 further right on 4:3, where the game's own counter is 95 further left
static const float LAPHUD_X_4_3 = 365.0f;
static const float LAPHUD_Y = 313.0f;

static bool UsesTextCounter() {
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    const GameMode mode = scenario.settings.gamemode;
    return IsUnhingedRace(mode) && scenario.localPlayerCount == 1 && scenario.settings.lapCount > 9;
}

class CtrlRaceLapText : public CtrlRaceBase {
public:
    static u32 Count() { return UsesTextCounter() ? 1 : 0; }
    static void Create(Page& page, u32 index, u32) {
        CtrlRaceLapText* counter = new(CtrlRaceLapText);
        page.AddControl(index, *counter, 0);
        counter->Load();
    }
    void OnUpdate() override {
        this->UpdatePausePosition();
        nw4r::lyt::Pane* textBox = this->layout.GetPaneByName("TextBox_00");
        textBox->trans.x = SCGetAspectRatio() == 0 ? LAPHUD_X_4_3 : LAPHUD_X;
        textBox->trans.y = LAPHUD_Y;
        //The counter never says how long the race really is, and from the second to last lap it says nothing
        const u32 maxLap = GetShownLapCount(Racedata::sInstance->racesScenario.settings.lapCount);
        u32 lap = Raceinfo::sInstance->players[this->GetPlayerId()]->currentLap;
        if(lap > maxLap) lap = maxLap;
        if(lap < 1) lap = 1; //0 until the start line is crossed
        this->SetPaneVisibility("TextBox_00", !HasHiddenLaps(maxLap) || lap + 1 < maxLap);
        if(lap == this->shownLap) return;
        this->shownLap = lap;

        swprintf(this->text, 16, L"LAP %d/%d", lap, maxLap);
        Text::Info info;
        info.strings[0] = this->text;
        this->SetMessage(Pulsar::UI::BMG_TEXT, &info);
    }
private:
    void Load() {
        this->hudSlotId = 0;
        this->shownLap = 0xFFFFFFFF;
        ControlLoader loader(this);
        loader.Load("game_image", "CTInfo", "CTInfo", nullptr);
    }
    u32 shownLap;
    wchar_t text[16];
};
static Pulsar::UI::CustomCtrlBuilder LAPTEXT(CtrlRaceLapText::Count, CtrlRaceLapText::Create);

//Called every frame by the original lap counter, in place of its GetPlayerId call
static u8 HideOriginalCounter(CtrlRaceBase* counter) {
    if(UsesTextCounter()) counter->SetPaneVisibility("race_null", false);
    return counter->GetPlayerId();
}
kmCall(0x807ef83c, HideOriginalCounter);

}//namespace Race
}//namespace Unhinged
