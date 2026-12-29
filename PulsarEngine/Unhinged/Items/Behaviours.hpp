#ifndef _UNHINGED_BEHAVIOURS_
#define _UNHINGED_BEHAVIOURS_
#include <kamek.hpp>
#include <MarioKartWii/Item/ItemBehaviour.hpp>

namespace Unhinged {
namespace Items {

//The game's table of item behaviours, moved to a bigger copy: see docs/ITEM_EXPANSION.md
static const int BEHAVIOUR_SLOTS = 32;
extern Item::Behavior behaviours[BEHAVIOUR_SLOTS]; //ids of the game first, new items from 21

}//namespace Items
}//namespace Unhinged
#endif
