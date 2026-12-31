#ifndef _UNHINGED_ROADSHELL_
#define _UNHINGED_ROADSHELL_
#include <Network/PacketExpansion.hpp>

namespace Unhinged {
namespace Items {

//Puts the road shells thrown by this console in its RH1 packet, two slots, one for each local player
void WriteShellThrows(Pulsar::Network::PulShellThrow* dest);

}//namespace Items
}//namespace Unhinged
#endif
