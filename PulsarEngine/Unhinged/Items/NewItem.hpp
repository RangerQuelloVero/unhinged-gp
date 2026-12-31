#ifndef _UNHINGED_NEWITEM_
#define _UNHINGED_NEWITEM_
#include <kamek.hpp>
#include <MarioKartWii/Item/ItemPlayer.hpp>
#include <MarioKartWii/System/Identifiers.hpp>
#include <Unhinged/Items/ItemTable.hpp>

/*
Items added by the mod, with ids of their own (from 21: 20 means "no item" for the game).
Their behaviour starts as a copy of the mushroom's, so they are used with a single press and leave nothing
on the track, and then runs their own code. See docs/ITEM_EXPANSION.md

To add one, make a file in this folder with:

    class Bubble : public NewItem {
    public:
        Bubble() : NewItem(24, "paneName", CAT_DEFENSE, 3, false) {} //the next free id
        void OnUse(Item::Player& player) const override { ...; player.inventory.RemoveItems(1); }
    };
    static Bubble bubble;

OnUse must remove the item, unless it calls the use function of an original item that already does.
Online every console runs OnUse when it learns that someone used the item, not at the same frame:
what it does must not depend on the time or on the positions.
*/
namespace Unhinged {
namespace Items {

class NewItem {
public:
    static const int FIRST_ID = 21;
    static const int MAX_ITEMS = 11; //the behaviour table has 32 slots

    //The id is written down, not counted: it must not depend on the order in which the files are linked
    NewItem(u8 id, const char* iconPane, Category category, u8 share, bool notFirst);
    virtual void OnUse(Item::Player& player) const = 0;

    static int Count() { return count; }
    static const NewItem& Get(int index) { return *items[index]; }
    static const NewItem* FromId(int id); //nullptr for the items of the game
    static void Prepare(); //fills their behaviours, once the game has made its own

    const char* iconPane; //pane of the item window layout
    Category category;
    u8 share; //how common it is compared to the other items with the same label
    bool notFirst; //1st place cannot get it
    bool notFirstOnline; //same, only online
    u8 id;

private:
    static void Use(Item::Player& player);
    static NewItem* items[MAX_ITEMS];
    static int count;
};

}//namespace Items
}//namespace Unhinged
#endif
