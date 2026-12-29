#include <kamek.hpp>
#include <MarioKartWii/Item/ItemBehaviour.hpp>
#include <Unhinged/Items/CustomItem.hpp>

namespace Unhinged {
namespace Items {

CustomItem* CustomItem::items[CustomItem::MAX_ITEMS];
int CustomItem::count = 0;
s8 CustomItem::held[CustomItem::MAX_PLAYERS];

//Original use functions of the hosts, by item id
typedef void (*UseFunction)(Item::Player& player);
static UseFunction originalUse[ITEM_TOTAL];

CustomItem::CustomItem(const wchar_t* name, ItemId host, Category category, u8 share, bool notFirst) :
    name(name), host(host), category(category), share(share), notFirst(notFirst) {
    if(count < MAX_ITEMS) items[count++] = this;
}

const CustomItem* CustomItem::GetHeld(u8 playerId) {
    if(playerId >= MAX_PLAYERS || held[playerId] < 0) return nullptr;
    return items[held[playerId]];
}

void CustomItem::SetHeld(u8 playerId, int index) {
    if(playerId >= MAX_PLAYERS) return;
    held[playerId] = static_cast<s8>(index);
    if(index >= 0) HookHost(items[index]->host);
}

void CustomItem::ForgetAll() {
    for(int i = 0; i < MAX_PLAYERS; ++i) held[i] = -1;
}

//Puts our function in front of the host's one. Done here since the table is surely filled by now
void CustomItem::HookHost(ItemId host) {
    Item::Behavior& behavior = Item::Behavior::behaviourTable[host];
    if(behavior.useFunction == &CustomItem::Use) return;
    originalUse[host] = behavior.useFunction;
    behavior.useFunction = &CustomItem::Use;
}

void CustomItem::Use(Item::Player& player) {
    const ItemId current = player.inventory.currentItemId;
    const CustomItem* item = GetHeld(player.id);
    if(item != nullptr && item->host == current) {
        SetHeld(player.id, -1);
        item->OnUse(player);
        player.inventory.RemoveItems(1);
    }
    else if(originalUse[current] != nullptr) originalUse[current](player);
}

static void ResetHeldItems() { CustomItem::ForgetAll(); }
static RaceLoadHook resetHeldItems(ResetHeldItems);

}//namespace Items
}//namespace Unhinged
