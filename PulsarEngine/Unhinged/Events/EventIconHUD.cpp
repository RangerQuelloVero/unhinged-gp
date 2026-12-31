#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <Unhinged/Events/Event.hpp>

//Badge beside the lap counter while an event is going on.
//Its layout, ugp_event, is made by tools/make_pack.py: one picture for each event
#include <Unhinged/Modes.hpp>

namespace Unhinged {
namespace Events {

const UIControl* eventIconControl; //events which hide the HUD must leave this one

static const float ICON_X = 86.0f; //layout units from the middle of the screen
static const float ICON_Y = 57.0f;

class CtrlRaceEventIcon : public CtrlRaceBase {
public:
    static u32 Count() {
        const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
        const GameMode mode = scenario.settings.gamemode;
        return IsUnhingedRace(mode) && scenario.localPlayerCount == 1 ? 1 : 0;
    }
    static void Create(Page& page, u32 index, u32) {
        CtrlRaceEventIcon* icon = new(CtrlRaceEventIcon);
        page.AddControl(index, *icon, 0);
        icon->Load();
        eventIconControl = icon;
    }
    void OnUpdate() override {
        this->UpdatePausePosition();
        nw4r::lyt::Pane* root = this->layout.GetPaneByName("ugp_event_null");
        root->trans.x = ICON_X;
        root->trans.y = ICON_Y;

        const Event* event = Mgr::GetActive();
        const char* pane = event == nullptr ? static_cast<const char*>(nullptr) : event->GetIconPane();
        for(int i = 0; i < PANE_COUNT; ++i) this->SetPaneVisibility(panes[i], panes[i] == pane || (pane != nullptr && strcmp(panes[i], pane) == 0));
    }
private:
    static const int PANE_COUNT = 7;
    static const char* const panes[PANE_COUNT];
    void Load() {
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
