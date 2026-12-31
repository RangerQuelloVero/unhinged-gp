#ifndef _UNHINGED_ITEMTABLE_
#define _UNHINGED_ITEMTABLE_
#include <kamek.hpp>

namespace Unhinged {
namespace Items {

//Labels decide how often an item appears, depending on the distance from 1st place
enum Category {
    CAT_DEFENSE,
    CAT_LIGHT_ATTACK,
    CAT_LIGHT_SPEED,
    CAT_MEDIUM_ATTACK,
    CAT_MEDIUM_SPEED,
    CAT_DEVASTATING_ATTACK,
    CAT_DEVASTATING_SPEED,
    CAT_RANDOM, //items with a random effect
    CAT_COUNT
};

enum Cooldown { //order of ItemSlotData::itemSpawnTimers, starting from 0
    COOLDOWN_NONE = -1,
    COOLDOWN_LIGHTNING,
    COOLDOWN_BLUE_SHELL,
    COOLDOWN_BLOOPER,
    COOLDOWN_POW
};

struct ItemInfo {
    u8 category;
    u8 share; //how common it is compared to the other items with the same label
    bool notFirst; //1st place cannot get it
    s8 cooldown;
};

static const int ITEM_TOTAL = 19; //ids of the base game, new items will go after them
static const int GAP_COUNT = 6;

extern const ItemInfo ItemTable[ITEM_TOTAL];
extern const u8 GapSteps[GAP_COUNT];
extern const u8 CategoryWeights[CAT_COUNT][GAP_COUNT + 1];

}//namespace Items
}//namespace Unhinged
#endif
