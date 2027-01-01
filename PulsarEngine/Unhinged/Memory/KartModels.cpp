#include <kamek.hpp>
#include <core/egg/mem/ExpHeap.hpp>

//The game takes one block of MEM1, the tight memory, for the models of every racer: 300 KB each, up to 3.1 MB, part of
//which is never used. Racers who do not fit there go in MEM2, which the graphics chip reads directly too.
//With a block too small for anyone they all do, each taking only what it needs

namespace Unhinged {

static EGG::ExpHeap* CreateKartHeap(int, EGG::Heap* parent, u16 flags) {
    return EGG::ExpHeap::Create(0x1000, parent, flags);
}
kmCall(0x80553cd0, CreateKartHeap);

}//namespace Unhinged
