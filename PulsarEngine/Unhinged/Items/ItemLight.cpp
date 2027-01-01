#include <kamek.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>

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

//Before that the game reads the light through the kart of the user, which can also be missing altogether
//(invalid read of 0x48, PC 0x80591434). The light of any kart that has one is used instead
static void* LightOf(const u8* pointers) {
    return pointers == nullptr ? nullptr : *reinterpret_cast<void* const*>(pointers + 0x48);
}
static void* GetObjLight(const u8* const* link) {
    void* light = LightOf(*link);
    const Kart::Manager* manager = Kart::Manager::sInstance;
    for(int i = 0; light == nullptr && i < manager->playerCount; ++i) {
        light = LightOf(reinterpret_cast<const u8*>(&manager->players[i]->pointers));
    }
    return light;
}
//The three places that ask for it
kmCall(0x8079dbac, GetObjLight);
kmCall(0x8079dc14, GetObjLight);
kmCall(0x8079eb8c, GetObjLight);

}//namespace Items
}//namespace Unhinged
