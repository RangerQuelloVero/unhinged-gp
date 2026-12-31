#ifndef _UNHINGED_FILTERGRID_
#define _UNHINGED_FILTERGRID_
#include <kamek.hpp>
#include <MarioKartWii/UI/Page/Menu/Menu.hpp>
#include <MarioKartWii/UI/Ctrl/PushButton.hpp>
#include <UI/UI.hpp>

namespace Pulsar {
namespace UI {

//The filters of the VS races as a grid of icons: a press turns an item or an event on or off
class FilterGrid : public Pages::MenuInteractable {
public:
    static const PulPageId id = PULPAGE_FILTERGRID;
    static const int ITEM_BUTTONS = 22;
    static const int EVENT_BUTTONS = 6;
    static const int BUTTONS = ITEM_BUTTONS + EVENT_BUTTONS;

    FilterGrid();
    ~FilterGrid() override;
    void ShowEvents(bool events) { this->showsEvents = events; } //before the page is opened
    void OnInit() override;
    void OnActivate() override;
    int GetActivePlayerBitfield() const override;
    int GetPlayerBitfield() const override;
    ManipulatorManager& GetManipulatorManager() override;
    UIControl* CreateExternalControl(u32 id) override;
    UIControl* CreateControl(u32 id) override;
    void SetButtonHandlers(PushButton& button) override;

private:
    void OnToggle(PushButton& button, u32 hudSlotId);
    void OnSelect(PushButton& button, u32 hudSlotId);
    void OnDeselect(PushButton& button, u32 hudSlotId) {}
    void OnBack(u32 hudSlotId);
    void OnArrow(PushButton& button, u32 hudSlotId);
    void LoadIcons();
    void Show(int button);
    void Explain(int button);

    PtmfHolder_2A<FilterGrid, void, PushButton&, u32> onToggleHandler;
    PtmfHolder_2A<FilterGrid, void, PushButton&, u32> onSelectHandler;
    PtmfHolder_2A<FilterGrid, void, PushButton&, u32> onDeselectHandler;
    PtmfHolder_2A<FilterGrid, void, PushButton&, u32> onArrowHandler;
    PushButton buttons[BUTTONS];
    bool hasIcons;
    bool showsEvents; //the page of the events, otherwise of the items
    void* textures[BUTTONS]; //read from the disc, freed with the page
    EGG::Heap* texturesHeap;
};

}//namespace UI
}//namespace Pulsar
#endif
