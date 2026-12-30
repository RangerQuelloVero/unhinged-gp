#include <kamek.hpp>
#include <Unhinged/Items/Behaviours.hpp>

namespace Unhinged {
namespace Items {

Item::Behavior behaviours[BEHAVIOUR_SLOTS];

//The game keeps its table where there is no room for more items. Each instruction that holds half of its address
//is replaced by one that holds half of ours. The patches are fixed ones, made before the game runs, as a
//WiiCompiled build translates the code ahead and cannot have it rewritten later
#define BEHAVIOUR_PATCH(address, ...) \
    kmBranchDefAsm(address, address + 4) { \
        nofralloc; \
        __VA_ARGS__; \
        blr; \
    }

BEHAVIOUR_PATCH(0x8065e0bc, lis r31, behaviours@ha)
BEHAVIOUR_PATCH(0x8065e0d8, addi r31, r31, behaviours@l)
BEHAVIOUR_PATCH(0x8065f778, lis r22, behaviours@ha)
BEHAVIOUR_PATCH(0x8065f788, addi r22, r22, behaviours@l)
BEHAVIOUR_PATCH(0x80733c40, lis r3, behaviours@ha)
BEHAVIOUR_PATCH(0x80733c44, addi r3, r3, behaviours@l)
BEHAVIOUR_PATCH(0x8076ef58, lis r4, behaviours@ha)
BEHAVIOUR_PATCH(0x8076ef60, addi r4, r4, behaviours@l)
BEHAVIOUR_PATCH(0x80790fcc, lis r5, behaviours@ha)
BEHAVIOUR_PATCH(0x80790fdc, addi r5, r5, behaviours@l)
BEHAVIOUR_PATCH(0x80791960, lis r3, behaviours@ha)
BEHAVIOUR_PATCH(0x80791964, addi r3, r3, behaviours@l)
BEHAVIOUR_PATCH(0x80798270, lis r3, behaviours@ha)
BEHAVIOUR_PATCH(0x80798274, addi r3, r3, behaviours@l)
BEHAVIOUR_PATCH(0x80798f20, lis r5, behaviours@ha)
BEHAVIOUR_PATCH(0x80798f24, addi r5, r5, behaviours@l)
BEHAVIOUR_PATCH(0x80798f58, lis r3, behaviours@ha)
BEHAVIOUR_PATCH(0x80798f5c, addi r3, r3, behaviours@l)
BEHAVIOUR_PATCH(0x80799b34, lis r4, behaviours@ha)
BEHAVIOUR_PATCH(0x80799b40, addi r4, r4, behaviours@l)
BEHAVIOUR_PATCH(0x80799c08, lis r4, behaviours@ha)
BEHAVIOUR_PATCH(0x80799c10, addi r4, r4, behaviours@l)
BEHAVIOUR_PATCH(0x807baa3c, lis r23, behaviours@ha)
BEHAVIOUR_PATCH(0x807baa44, addi r23, r23, behaviours@l)
BEHAVIOUR_PATCH(0x807bb6b4, lis r26, behaviours@ha)
BEHAVIOUR_PATCH(0x807bb6c4, addi r26, r26, behaviours@l)
BEHAVIOUR_PATCH(0x807bc3f4, lis r4, behaviours@ha)
BEHAVIOUR_PATCH(0x807bc400, addi r4, r4, behaviours@l)
BEHAVIOUR_PATCH(0x807bc454, lis r8, behaviours@ha)
BEHAVIOUR_PATCH(0x807bc468, addi r8, r8, behaviours@l)
BEHAVIOUR_PATCH(0x807bc7c0, lis r3, behaviours@ha)
BEHAVIOUR_PATCH(0x807bc7c4, addi r3, r3, behaviours@l)
BEHAVIOUR_PATCH(0x807bc898, lis r3, behaviours@ha)
BEHAVIOUR_PATCH(0x807bc89c, addi r3, r3, behaviours@l)
BEHAVIOUR_PATCH(0x807bc90c, lis r7, behaviours@ha)
BEHAVIOUR_PATCH(0x807bc918, addi r7, r7, behaviours@l)
BEHAVIOUR_PATCH(0x807bc944, lis r6, behaviours@ha)
BEHAVIOUR_PATCH(0x807bc950, addi r6, r6, behaviours@l)
BEHAVIOUR_PATCH(0x807bcb68, lis r6, behaviours@ha)
BEHAVIOUR_PATCH(0x807bcb6c, addi r16, r6, behaviours@l)
BEHAVIOUR_PATCH(0x807bcb7c, lis r3, behaviours@ha)
BEHAVIOUR_PATCH(0x807bcb84, stb r30, behaviours@l(r3))

//The table is filled while the game runs; this takes along anything it had already put in its own
static void CopyBehaviourTable() {
    const u32* original = reinterpret_cast<const u32*>(&Item::Behavior::behaviourTable[0]);
    u32* copy = reinterpret_cast<u32*>(&behaviours[0]);
    for(u32 i = 0; i < 19 * sizeof(Item::Behavior) / sizeof(u32); ++i) {
        if(copy[i] == 0) copy[i] = original[i];
    }
}
static BootHook copyBehaviourTable(CopyBehaviourTable, 5);

}//namespace Items
}//namespace Unhinged
