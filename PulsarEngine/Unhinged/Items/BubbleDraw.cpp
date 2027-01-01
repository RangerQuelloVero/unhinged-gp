#include <kamek.hpp>
#include <core/nw4r/g3d/ScnRoot.hpp>
#include <core/rvl/gx/GX.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <core/egg/Math/Math.hpp>
#include <core/rvl/OS/OSCache.hpp>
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
void GXCallDisplayList(const void* list, u32 size);
}

namespace Unhinged {
namespace Events {
void SetDrawingFog(); //FogEvent.cpp
}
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
    GX::ClearVtxDesc();
    GX::SetVtxDesc(GX::GX_VA_POS, GX::GX_DIRECT);
    GX::SetVtxAttrFmt(GX::GX_VTXFMT0, GX::GX_VA_POS, GX::GX_POS_XYZ, GX::GX_S16, 14);
}

//The sphere of radius 1, built once as a ready list of graphics commands: 12 strips, points of 3 x s16 (1.0 = 0x4000)
static const int RINGS = 12;
static const int SLICES = 20;
static const u32 STRIP = 3 + (SLICES + 1) * 2 * 6;
static const u32 LIST_SIZE = (RINGS * STRIP + 31) & ~31;
static u8 listRoom[LIST_SIZE + 32];
static u8* list;

static void BuildSphere() {
    u8* at = reinterpret_cast<u8*>((reinterpret_cast<u32>(listRoom) + 31) & ~31);
    u8* const start = at;
    for(int ring = 0; ring < RINGS; ++ring) {
        *at++ = 0x98; //triangle strip, format 0
        *at++ = 0;
        *at++ = (SLICES + 1) * 2;
        for(int slice = 0; slice <= SLICES; ++slice) {
            for(int edge = 1; edge >= 0; --edge) { //from the pole down, 256 steps a turn
                const float down = (ring + edge) * 128.0f / RINGS;
                const float round = (slice % SLICES) * 256.0f / SLICES;
                const float wide = EGG::Math::Sin(down * 0.02454369f);
                const float xyz[3] = { wide * EGG::Math::Cos(round * 0.02454369f),
                    wide * EGG::Math::Sin(round * 0.02454369f), EGG::Math::Cos(down * 0.02454369f) };
                for(int i = 0; i < 3; ++i) {
                    const s32 value = static_cast<s32>(xyz[i] * 16384.0f);
                    *at++ = static_cast<u8>(value >> 8);
                    *at++ = static_cast<u8>(value);
                }
            }
        }
    }
    while(at < start + LIST_SIZE) *at++ = 0; //does nothing
    OS::DCFlushRange(start, LIST_SIZE);
    list = start;
}

//view is the camera's matrix: the sphere gets view * (move to centre, grow to radius)
void DrawBubble(const float view[3][4], const Vec3& centre, float radius) {
    float matrix[3][4];
    for(int row = 0; row < 3; ++row) {
        for(int column = 0; column < 3; ++column) matrix[row][column] = view[row][column] * radius;
        matrix[row][3] = view[row][0] * centre.x + view[row][1] * centre.y + view[row][2] * centre.z + view[row][3];
    }
    UgpLoadPosMtx(matrix, 0);
    GXCallDisplayList(list, LIST_SIZE);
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
    if(list == nullptr) BuildSphere();
    SetState();
    Events::SetDrawingFog();
    DrawBubbles(reinterpret_cast<const float(*)[4]>(&camera.cameraMtx));
    nw4r::g3d::G3DState::Invalidate(0x7ff);
}
kmCall(0x8023cb3c, DrawSceneThenBubbles);

}//namespace Items
}//namespace Unhinged
