#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBase.hpp>
#include <UI/CtrlRaceBase/CustomCtrlRaceBase.hpp>
#include <UI/UI.hpp>
#include <Unhinged/Items/CustomItem.hpp>

//The item window shows the icon of the host: write the name of the new item under it.
//Single screen only, like the lap counter

namespace Unhinged {
namespace Items {

//Offset of the text from the place where CTInfo.brctr puts it, y goes up
static const float NAME_X = 22.0f;
static const float NAME_Y = 261.0f;

class CtrlRaceItemName : public CtrlRaceBase {
public:
    static u32 Count() {
        const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
        const GameMode mode = scenario.settings.gamemode;
        return (mode == MODE_GRAND_PRIX || mode == MODE_VS_RACE) && scenario.localPlayerCount == 1 && CustomItem::Count() > 0 ? 1 : 0;
    }
    static void Create(Page& page, u32 index, u32) {
        CtrlRaceItemName* label = new(CtrlRaceItemName);
        page.AddControl(index, *label, 0);
        label->Load();
    }
    void OnUpdate() override {
        this->UpdatePausePosition();
        const CustomItem* item = CustomItem::GetHeld(this->GetPlayerId());

        nw4r::lyt::Pane* textBox = this->layout.GetPaneByName("TextBox_00");
        textBox->trans.x = NAME_X;
        textBox->trans.y = item == nullptr ? 2000.0f : NAME_Y; //off screen when there is nothing to say
        if(item == nullptr || item == this->shown) return;
        this->shown = item;

        Text::Info info;
        info.strings[0] = const_cast<wchar_t*>(item->name);
        this->SetMessage(Pulsar::UI::BMG_TEXT, &info);
    }
private:
    void Load() {
        this->hudSlotId = 0;
        this->shown = nullptr;
        ControlLoader loader(this);
        loader.Load("game_image", "CTInfo", "CTInfo", nullptr);
    }
    const CustomItem* shown;
};
static Pulsar::UI::CustomCtrlBuilder ITEMNAME(CtrlRaceItemName::Count, CtrlRaceItemName::Create);

}//namespace Items
}//namespace Unhinged
