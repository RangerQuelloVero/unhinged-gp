#ifndef _UNHINGED_RESERVE_
#define _UNHINGED_RESERVE_
#include <kamek.hpp>
#include <MarioKartWii/Item/ItemPlayer.hpp>

namespace Unhinged {
namespace Items {

//In ItemPicker.cpp: the second item is chosen the same way as the first
ItemId PickReserveItem(Item::Player& player);
void ForgetItemSlot(); //at the start of every race

}//namespace Items
}//namespace Unhinged
#endif
