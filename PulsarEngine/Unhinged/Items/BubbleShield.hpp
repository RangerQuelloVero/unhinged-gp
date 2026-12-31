#ifndef _UNHINGED_BUBBLESHIELD_
#define _UNHINGED_BUBBLESHIELD_
#include <kamek.hpp>

namespace Unhinged {
namespace Items {

//Lets a bubble fall from position down to the height of the road: the first kart to touch it is shielded
void DropBubble(const Vec3& position, float ground);

//Frames of protection a player has left
u32 ShieldFramesLeft(u8 playerId);

}//namespace Items
}//namespace Unhinged
#endif
