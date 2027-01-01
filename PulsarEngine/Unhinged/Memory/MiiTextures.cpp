#include <kamek.hpp>
#include <MarioKartWii/Scene/GameScene.hpp>

//The pictures of the Miis take 640 KB of MEM1, the tight memory, in every race. MEM2 has room and the graphics
//chip reads it directly, so they are made there

extern "C" void MiiRenderMgrCreateTextures(void* renderer); //the game's, the name is in GameSource/symbols.txt

namespace Unhinged {

static void MiiTexturesInMem2(void* renderer) {
    EGG::Heap* before = GameScene::GetCurrent()->structsMem2->BecomeCurrentHeap();
    MiiRenderMgrCreateTextures(renderer);
    before->BecomeCurrentHeap();
}
kmCall(0x80554598, MiiTexturesInMem2);

}//namespace Unhinged
