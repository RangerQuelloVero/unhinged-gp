#include <kamek.hpp>
#include <Unhinged/Items/Behaviours.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <MarioKartWii/GlobalFunctions.hpp>

namespace Unhinged {
namespace Items {

NewItem* NewItem::items[NewItem::MAX_ITEMS];
int NewItem::count = 0;

NewItem::NewItem(u8 id, const char* iconPane, Category category, u8 share, bool notFirst) :
    iconPane(iconPane), category(category), share(share), notFirst(notFirst), notFirstOnline(false), id(0) {
    //ids go from FIRST_ID on without holes: the other code walks them
    if(id >= FIRST_ID && id < FIRST_ID + MAX_ITEMS) {
        this->id = id;
        items[id - FIRST_ID] = this;
        ++count;
    }
}

const NewItem* NewItem::FromId(int id) {
    if(id < FIRST_ID || id >= FIRST_ID + count) return nullptr;
    return items[id - FIRST_ID];
}

void NewItem::Prepare() {
    for(int i = 0; i < count; ++i) {
        Item::Behavior& behavior = behaviours[FIRST_ID + i];
        behavior = behaviours[MUSHROOM];
        behavior.useFunction = &NewItem::Use;
    }
}

void NewItem::Use(Item::Player& player) {
    const NewItem* item = FromId(player.inventory.currentItemId);
    if(item != nullptr) item->OnUse(player);
}

//Every frame, not only when a box is opened: online another player may use a new item first
static RaceFrameHook prepareNewItems(NewItem::Prepare);

//The game looks the icon up in a list without checking the id. Pulsar already takes over the other calls,
//see Race/MiscRace.cpp
static const char* IconPaneName(ItemId id, u32 itemCount) {
    const NewItem* item = NewItem::FromId(id);
    if(item != nullptr) return item->iconPane;
    return GetItemIconPaneName(id, itemCount);
}
kmCall(0x807f2bfc, IconPaneName);
kmCall(0x807f2c48, IconPaneName);
kmCall(0x807f355c, IconPaneName);
kmCall(0x807f35b4, IconPaneName);
kmCall(0x807f3600, IconPaneName);

}//namespace Items
}//namespace Unhinged
