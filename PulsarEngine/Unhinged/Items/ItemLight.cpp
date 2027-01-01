#include <kamek.hpp>

//An object appearing on the road takes the light of the kart that left it. Seen in the item rain: that kart had none,
//and the game read through the null pointer (Dolphin: invalid read from 0x20, PC 0x80560814). The object then keeps
//the light it has
extern "C" void CopyLightFromKart(void* light, const void* source); //the game's, the name is in GameSource/symbols.txt

namespace Unhinged {
namespace Items {

static void CopyLightIfAny(void* light, const void* source) {
    if(light != nullptr && source != nullptr) CopyLightFromKart(light, source);
}
kmCall(0x8079dbb8, CopyLightIfAny);

}//namespace Items
}//namespace Unhinged
