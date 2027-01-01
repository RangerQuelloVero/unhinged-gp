#ifndef _UGP_FRIEND_JOIN_
#define _UGP_FRIEND_JOIN_

#include <kamek.hpp>

//Join a friend's room straight from boot, asked by a launcher. See FriendJoin.cpp
namespace Unhinged {
namespace Online {

//License to open (1 to 4) if a launcher asked to enter a room, 0 otherwise. The request is used up
u8 TakeJoinRequest();

}//namespace Online
}//namespace Unhinged

#endif
