#include <kamek.hpp>
#include <MarioKartWii/RKNet/EVENT.hpp>

/* The item events of a racer travel in a part of the race packet that holds 0xe0 bytes of data. Before adding
one the game checks the space left, and keeps it in a queue for later if there is none. The counter it looks at is
only updated when a packet is made though, so many events in the same instant (item rain) all passed: the packet
came out bigger than allowed and the others kicked who sent it. The counter is now updated at every event
*/

namespace Unhinged {
namespace Online {

static const u32 DATA_SIZE = 0xe0;

static void AddAndCount(RKNet::EVENTHandler* handler, ItemObjId objId, RKNet::EVENTAction action, const void* data, u32 length) {
    u32 used = 0;
    bool hasFreeEntry = false;
    for(int i = 0; i < 24; ++i) {
        const RKNet::EVENTEntry& entry = handler->toSendEntries[i];
        if(entry.state == RKNet::EVENTENTRYSTATE_FREE) hasFreeEntry = true;
        else if(entry.state == RKNet::EVENTENTRYSTATE_FULL) used += entry.dataLength;
    }
    //The game asks first, this is only for safety: with no free entry it writes through a null pointer
    if(!hasFreeEntry || used + length > DATA_SIZE) return;
    handler->AddEntry(objId, action, data, length);
    handler->freeDataInSendBuffer = DATA_SIZE - used - length;
}
//The game's only way to add an event: the last instruction of the function that looks up the handler
kmBranch(0x80654754, AddAndCount);

}//namespace Online
}//namespace Unhinged
