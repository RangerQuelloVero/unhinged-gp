#include <kamek.hpp>
#include <core/rvl/OS/OSCache.hpp>
#include <Unhinged/Items/Behaviours.hpp>

//Address halves inside the game's code, one pair for each place that uses the table (symbols.txt)
extern u16 BehaviourRefHi00[], BehaviourRefLo00[];
extern u16 BehaviourRefHi01[], BehaviourRefLo01[];
extern u16 BehaviourRefHi02[], BehaviourRefLo02[];
extern u16 BehaviourRefHi03[], BehaviourRefLo03[];
extern u16 BehaviourRefHi04[], BehaviourRefLo04[];
extern u16 BehaviourRefHi05[], BehaviourRefLo05[];
extern u16 BehaviourRefHi06[], BehaviourRefLo06[];
extern u16 BehaviourRefHi07[], BehaviourRefLo07[];
extern u16 BehaviourRefHi08[], BehaviourRefLo08[];
extern u16 BehaviourRefHi09[], BehaviourRefLo09[];
extern u16 BehaviourRefHi10[], BehaviourRefLo10[];
extern u16 BehaviourRefHi11[], BehaviourRefLo11[];
extern u16 BehaviourRefHi12[], BehaviourRefLo12[];
extern u16 BehaviourRefHi13[], BehaviourRefLo13[];
extern u16 BehaviourRefHi14[], BehaviourRefLo14[];
extern u16 BehaviourRefHi15[], BehaviourRefLo15[];
extern u16 BehaviourRefHi16[], BehaviourRefLo16[];
extern u16 BehaviourRefHi17[], BehaviourRefLo17[];
extern u16 BehaviourRefHi18[], BehaviourRefLo18[];
extern u16 BehaviourRefHi19[], BehaviourRefLo19[];
extern u16 BehaviourRefHi20[], BehaviourRefLo20[];

namespace Unhinged {
namespace Items {

Item::Behavior behaviours[BEHAVIOUR_SLOTS];

struct Reference {
    u16* high;
    u16* low;
};

static const Reference references[] = {
    { BehaviourRefHi00, BehaviourRefLo00 },
    { BehaviourRefHi01, BehaviourRefLo01 },
    { BehaviourRefHi02, BehaviourRefLo02 },
    { BehaviourRefHi03, BehaviourRefLo03 },
    { BehaviourRefHi04, BehaviourRefLo04 },
    { BehaviourRefHi05, BehaviourRefLo05 },
    { BehaviourRefHi06, BehaviourRefLo06 },
    { BehaviourRefHi07, BehaviourRefLo07 },
    { BehaviourRefHi08, BehaviourRefLo08 },
    { BehaviourRefHi09, BehaviourRefLo09 },
    { BehaviourRefHi10, BehaviourRefLo10 },
    { BehaviourRefHi11, BehaviourRefLo11 },
    { BehaviourRefHi12, BehaviourRefLo12 },
    { BehaviourRefHi13, BehaviourRefLo13 },
    { BehaviourRefHi14, BehaviourRefLo14 },
    { BehaviourRefHi15, BehaviourRefLo15 },
    { BehaviourRefHi16, BehaviourRefLo16 },
    { BehaviourRefHi17, BehaviourRefLo17 },
    { BehaviourRefHi18, BehaviourRefLo18 },
    { BehaviourRefHi19, BehaviourRefLo19 },
    { BehaviourRefHi20, BehaviourRefLo20 },
};
static const int REFERENCE_COUNT = sizeof(references) / sizeof(references[0]);

static u16 HighHalf(u32 address) { return static_cast<u16>((address + 0x8000) >> 16); }

static void Write(u16* half, u16 value) {
    *half = value;
    OS::DCFlushRange(half, sizeof(u16));
    OS::ICInvalidateRange(half, sizeof(u16));
}

static void MoveBehaviourTable() {
    const u32 original = reinterpret_cast<u32>(&Item::Behavior::behaviourTable[0]);
    const u32 copy = reinterpret_cast<u32>(&behaviours[0]);

    //All or nothing: if a single place does not hold the expected address, the game keeps its own table
    for(int i = 0; i < REFERENCE_COUNT; ++i) {
        if(*references[i].high != HighHalf(original) || *references[i].low != static_cast<u16>(original)) return;
    }
    //In case the game has already filled it
    memcpy(&behaviours[0], &Item::Behavior::behaviourTable[0], 19 * sizeof(Item::Behavior));

    for(int i = 0; i < REFERENCE_COUNT; ++i) {
        Write(references[i].high, HighHalf(copy));
        Write(references[i].low, static_cast<u16>(copy));
    }
}
//A WiiCompiled build cannot change the game's code while it runs: the game keeps its own table
#ifndef UGP_PC
static BootHook moveBehaviourTable(MoveBehaviourTable, 5);
#endif

}//namespace Items
}//namespace Unhinged
