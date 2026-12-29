#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <UI/UI.hpp>
#include <Unhinged/Events/Event.hpp>

//Big notice at the top of the screen when an event begins and ends

namespace Unhinged {
namespace Events {

const UIControl* announcementControl; //events which hide the HUD must leave this one

class CtrlRaceAnnouncement : public CtrlRaceBase {
public:
    static u32 Count() {
        const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
        const GameMode mode = scenario.settings.gamemode;
        return (mode == MODE_GRAND_PRIX || mode == MODE_VS_RACE) && scenario.localPlayerCount == 1 ? 1 : 0;
    }
    static void Create(Page& page, u32 index, u32) {
        CtrlRaceAnnouncement* label = new(CtrlRaceAnnouncement);
        page.AddControl(index, *label, 0);
        label->Load();
        announcementControl = label;
    }
    void OnUpdate() override {
        this->UpdatePausePosition();
        const wchar_t* announcement = Mgr::GetAnnouncement();

        nw4r::lyt::Pane* textBox = this->layout.GetPaneByName("TextBox_00");
        textBox->trans.x = 405.0f;
        textBox->trans.y = announcement == nullptr ? 2000.0f : 235.0f; //off screen when there is nothing to say
        textBox->scale.x = 1.1f;
        textBox->scale.z = 1.1f;
        if(announcement == nullptr || announcement == this->shown) return;
        this->shown = announcement;

        Text::Info info;
        info.strings[0] = const_cast<wchar_t*>(announcement);
        this->SetMessage(Pulsar::UI::BMG_TEXT, &info);
    }
private:
    void Load() {
        this->hudSlotId = 0;
        this->shown = nullptr;
        ControlLoader loader(this);
        loader.Load("game_image", "CTInfo", "CTInfo", nullptr);
    }
    const wchar_t* shown;
};
static Pulsar::UI::CustomCtrlBuilder ANNOUNCEMENT(CtrlRaceAnnouncement::Count, CtrlRaceAnnouncement::Create);

}//namespace Events
}//namespace Unhinged
