#ifndef _UNHINGED_BOO_
#define _UNHINGED_BOO_
#include <kamek.hpp>

namespace Unhinged {
namespace Items {

//Frames for which a player is still a ghost: everything goes through it and rivals do not see it
u32 GhostFramesLeft(u8 playerId);

//Whether kart and driver have to be left undrawn
bool IsGhostHidden(u8 playerId);

//For the kart to kart collisions
bool IsEitherGhost(u8 first, u8 second);

}//namespace Items
}//namespace Unhinged
#endif
