#ifndef _UNHINGED_CUSTOMITEM_
#define _UNHINGED_CUSTOMITEM_
#include <kamek.hpp>
#include <MarioKartWii/Item/ItemPlayer.hpp>
#include <MarioKartWii/System/Identifiers.hpp>
#include <Unhinged/Items/ItemTable.hpp>

/*
Items added by the mod. The game only knows its own 19 items, so each new one sits on top of a "host" item:
the game gives, keeps and throws away the host, while the mod remembers which players hold the new version
and runs its own code when it is used.

To add an item, make a file in this folder with:

    class Bubble : public CustomItem {
    public:
        Bubble() : CustomItem(L"BOLLA", MUSHROOM, CAT_DEFENSE, 3, false) {}
        void OnUse(Item::Player& player) const override { ... }
    };
    static Bubble bubble;

The host must be an item that is used with a single press and does not stay behind the kart, like the mushroom.
Offline GP and VS only until the held items can be synchronised.
*/
namespace Unhinged {
namespace Items {

class CustomItem {
public:
    static const int MAX_ITEMS = 16;

    CustomItem(const wchar_t* name, ItemId host, Category category, u8 share, bool notFirst);
    virtual void OnUse(Item::Player& player) const = 0; //the item is removed afterwards

    static int Count() { return count; }
    static const CustomItem& Get(int index) { return *items[index]; }

    //The custom item of a player, nullptr if they hold nothing or an original item
    static const CustomItem* GetHeld(u8 playerId);
    static void SetHeld(u8 playerId, int index); //-1 for none
    static void ForgetAll();

    const wchar_t* name;
    ItemId host;
    Category category;
    u8 share; //how common it is compared to the other items with the same label
    bool notFirst; //1st place cannot get it

private:
    static const int MAX_PLAYERS = 24;
    static void HookHost(ItemId host);
    static void Use(Item::Player& player);

    static CustomItem* items[MAX_ITEMS];
    static int count;
    static s8 held[MAX_PLAYERS];
};

}//namespace Items
}//namespace Unhinged
#endif
