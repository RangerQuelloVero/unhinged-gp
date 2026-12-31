#include <kamek.hpp>
#include <core/nw4r/g3d/ScnRoot.hpp>
#include <core/rvl/gx/GX.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Items/BubbleShield.hpp>
#include <Unhinged/Events/TornadoEvent.hpp>
#include <Unhinged/Events/BlizzardEvent.hpp>

//The bubbles: the game has no model for them, so they are spheres drawn by code at the end of the 3D scene.
//One around every shielded kart, and one for each bubble lying on the road (Items/BubbleShield.cpp)

namespace nw4r {
namespace g3d {
namespace G3DState {
void Invalidate(u32 flags); //the game's materials have to set everything again after we changed it
}
}
}

extern "C" {
void GXSetNumChans(u8 count);
void GXSetChanMatColor(int channel, const u32* rgba);
void GXSetNumTexGens(u8 count);
void GXSetNumTevStages(u8 count);
void GXSetNumIndStages(u8 count);
void GXSetTevDirect(int stage);
void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1);
void GXSetColorUpdate(int enable);
void GXSetCurrentMtx(u32 id);
void UgpLoadPosMtx(const float matrix[3][4], u32 id); //GXLoadPosMtxImm
void GXDrawSphere(u8 rings, u8 slices); //of radius 1
}

namespace Unhinged {
namespace Items {

static const u32 COLOUR = 0x20E0B099; //green-cyan, 40% see through

static void SetState() {
    GXSetNumChans(1);
    GX::SetChanCtrl(GX::GX_COLOR0A0, false, GX::GX_SRC_REG, GX::GX_SRC_REG, 0, GX::GX_DF_NONE, GX::GX_AF_NONE);
    const u32 colour = COLOUR;
    GXSetChanMatColor(GX::GX_COLOR0A0, &colour);
    GXSetNumTexGens(0);
    GXSetNumIndStages(0);
    GXSetNumTevStages(1);
    GXSetTevDirect(GX::GX_TEVSTAGE0);
    GX::SetTevOrder(GX::GX_TEVSTAGE0, GX::GX_TEXCOORD_NULL, GX::GX_TEXMAP_NULL, GX::GX_COLOR0A0);
    GX::SetTevOp(GX::GX_TEVSTAGE0, GX::GX_PASSCLR);
    GX::SetBlendMode(GX::GX_BM_BLEND, GX::GX_BL_SRCALPHA, GX::GX_BL_INVSRCALPHA, GX::GX_LO_COPY);
    GX::SetZMode(true, GX::GX_LEQUAL, false); //hidden by what is in front, hides nothing itself
    GXSetAlphaCompare(7, 0, 0, 7, 0); //always
    GXSetColorUpdate(1);
    GX::SetCullMode(GX::GX_CULL_BACK);
    GXSetCurrentMtx(0);
}

//view is the camera's matrix: the sphere gets view * (move to centre, grow to radius)
void DrawBubble(const float view[3][4], const Vec3& centre, float radius) {
    float matrix[3][4];
    for(int row = 0; row < 3; ++row) {
        for(int column = 0; column < 3; ++column) matrix[row][column] = view[row][column] * radius;
        matrix[row][3] = view[row][0] * centre.x + view[row][1] * centre.y + view[row][2] * centre.z + view[row][3];
    }
    UgpLoadPosMtx(matrix, 0);
    GXDrawSphere(12, 20);
}

void DrawBubbles(const float view[3][4]); //BubbleShield.cpp

static void DrawSceneThenBubbles(nw4r::g3d::ScnRoot* root) {
    root->DrawXlu();
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(raceinfo == nullptr || Item::Manager::sInstance == nullptr) return;
    const nw4r::g3d::CameraData& camera = root->camera[root->curCameraIdx];
    if((camera.flags & nw4r::g3d::CameraData::FLAG_PROJ_ORTHO) != 0) return; //flat scenes are not the track
    Events::DrawTornado(reinterpret_cast<const float(*)[4]>(&camera.cameraMtx)); //far behind the bubbles
    Events::DrawBlizzard(reinterpret_cast<const float(*)[4]>(&camera.cameraMtx));
    SetState();
    DrawBubbles(reinterpret_cast<const float(*)[4]>(&camera.cameraMtx));
    nw4r::g3d::G3DState::Invalidate(0x7ff);
}
kmCall(0x8023cb3c, DrawSceneThenBubbles);

}//namespace Items
}//namespace Unhinged
