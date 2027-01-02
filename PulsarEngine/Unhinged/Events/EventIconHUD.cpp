#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <Unhinged/Events/Event.hpp>

//Badge beside the lap counter while an event is going on.
//Its layout, ugp_event, is made by tools/make_pack.py: one picture for each event
#include <Unhinged/Modes.hpp>

extern "C" u8 SCGetAspectRatio(); //0 is 4:3

namespace Unhinged {
namespace Events {

const UIControl* eventIconControl; //events which hide the HUD must leave this one

static const float ICON_X = 86.0f; //layout units from the middle of the screen, on 16:9
static const float ICON_X_4_3 = 38.0f; //to stay beside the lap counter, which is further left
static const float SECOND_ICON = 34.0f; //a second event's badge goes this far to the left of the first
static const float ICON_Y = 57.0f;

class CtrlRaceEventIcon : public CtrlRaceBase {
public:
    static u32 Count() {
        const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
        const GameMode mode = scenario.settings.gamemode;
        return IsUnhingedRace(mode) && scenario.localPlayerCount == 1 ? 2 : 0;
    }
    static void Create(Page& page, u32 index, u32 count) {
        for(u32 i = 0; i < count; ++i) { //one for each of two events going on at once
            CtrlRaceEventIcon* icon = new(CtrlRaceEventIcon);
            page.AddControl(index + i, *icon, 0);
            icon->Load(i);
            if(i == 0) eventIconControl = icon;
        }
    }
    void OnUpdate() override {
        this->UpdatePausePosition();
        nw4r::lyt::Pane* root = this->layout.GetPaneByName("ugp_event_null");
        root->trans.x = (SCGetAspectRatio() == 0 ? ICON_X_4_3 : ICON_X) - SECOND_ICON * this->number;
        root->trans.y = ICON_Y;

        const Event* event = Mgr::GetActive(this->number);
        const char* pane = event == nullptr ? static_cast<const char*>(nullptr) : event->GetIconPane();
        for(int i = 0; i < PANE_COUNT; ++i) this->SetPaneVisibility(panes[i], panes[i] == pane || (pane != nullptr && strcmp(panes[i], pane) == 0));
    }
private:
    static const int PANE_COUNT = 7;
    static const char* const panes[PANE_COUNT];
    u32 number;
    void Load(u32 number) {
        this->number = number;
        this->hudSlotId = 0;
        ControlLoader loader(this);
        loader.Load("game_image", "ugp_event", "ugp_event", nullptr);
    }
};
//The layout's names for its pictures
const char* const CtrlRaceEventIcon::panes[CtrlRaceEventIcon::PANE_COUNT] = { "chara", "crown", "comet", "ice", "frenzy", "horde", "tornado" };
static Pulsar::UI::CustomCtrlBuilder EVENT_ICON(CtrlRaceEventIcon::Count, CtrlRaceEventIcon::Create);

}//namespace Events
}//namespace Unhinged
