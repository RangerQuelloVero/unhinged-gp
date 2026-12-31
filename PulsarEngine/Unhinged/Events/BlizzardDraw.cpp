#include <kamek.hpp>
#include <core/nw4r/g3d/ScnRoot.hpp>
#include <core/rvl/gx/GX.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/BlizzardEvent.hpp>
#include <Unhinged/Modes.hpp>

//The snow of the blizzard: flakes blown sideways, drawn by code at the end of the 3D scene (same hook as the
//tornado and the bubbles, Items/BubbleDraw.cpp). They live in a box which follows the camera: what leaves it
//on one side comes back from the other

namespace nw4r {
namespace g3d {
namespace G3DState {
void Invalidate(u32 flags); //the game's materials have to set everything again after we changed it
}
}
}

extern "C" {
void GXSetNumChans(u8 count);
void GXSetNumTexGens(u8 count);
void GXSetNumTevStages(u8 count);
void GXSetNumIndStages(u8 count);
void GXSetTevDirect(int stage);
void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1);
void GXSetColorUpdate(int enable);
void GXSetCurrentMtx(u32 id);
void GXSetFog(u32 type, const u8* color, float start, float end, float nearz, float farz);
void UgpLoadPosMtx(const float matrix[3][4], u32 id); //GXLoadPosMtxImm
}

namespace Unhinged {
namespace Events {

static const u32 FLAKES = 900;
static const int BOX = 4096; //side of the box, a power of 2
static const float AHEAD = 1500.0f; //how far in front of the camera the box is centred
static const int WIND_X = 34; //units per frame
static const int WIND_Z = 14;
static const int FALL = 12;
static const float SIZE = 9.0f;
static const float STREAK = 2.5f; //frames of movement left behind by a flake
static const u32 ALPHA = 0xD0;

static void SetState(const float view[3][4]) {
    const u8 noColour[4] = {0, 0, 0, 0};
    GXSetFog(0, noColour, 0.0f, 0.0f, 0.0f, 0.0f);

    GXSetNumChans(1);
    GX::SetChanCtrl(GX::GX_COLOR0A0, false, GX::GX_SRC_REG, GX::GX_SRC_VTX, 0, GX::GX_DF_NONE, GX::GX_AF_NONE);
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
    GX::SetCullMode(GX::GX_CULL_NONE);

    GX::ClearVtxDesc();
    GX::SetVtxDesc(GX::GX_VA_POS, GX::GX_DIRECT);
    GX::SetVtxDesc(GX::GX_VA_CLR0, GX::GX_DIRECT);
    GX::SetVtxAttrFmt(GX::GX_VTXFMT0, GX::GX_VA_POS, GX::GX_POS_XYZ, GX::GX_F32, 0);
    GX::SetVtxAttrFmt(GX::GX_VTXFMT0, GX::GX_VA_CLR0, GX::GX_CLR_RGBA, GX::GX_RGBA8, 0);
    UgpLoadPosMtx(view, 0); //the vertices are points of the world
    GXSetCurrentMtx(0);
}

//view is the camera's matrix
void DrawBlizzard(const float view[3][4]) {
    const float strength = GetBlizzardStrength();
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(strength <= 0.0f || raceinfo == nullptr || raceinfo->stage != RACESTAGE_RACE) return;

    //Where the camera is, from its matrix, and the middle of the box, in front of it
    int middle[3];
    for(int i = 0; i < 3; ++i) {
        const float camera = -(view[0][i] * view[0][3] + view[1][i] * view[1][3] + view[2][i] * view[2][3]);
        middle[i] = static_cast<int>(camera - view[2][i] * AHEAD);
    }

    const u32 frame = raceinfo->raceFrames;
    const u32 alpha = static_cast<u32>(ALPHA * strength);

    SetState(view);
    GX::Begin(GX::GX_TRIANGLES, GX::GX_VTXFMT0, FLAKES * 3);
    for(u32 flake = 0; flake < FLAKES; ++flake) {
        const u32 first = Hash(flake + 0x5E0);
        const u32 second = Hash(first + 1);
        //Each flake a little faster or slower, so they do not move as one sheet
        const int velocity[3] = { WIND_X + static_cast<int>(second % 11) - 5,
            -(FALL + static_cast<int>((second >> 8) % 9) - 4), WIND_Z + static_cast<int>((second >> 16) % 11) - 5 };
        const u32 start[3] = { first, first >> 10, first >> 20 };
        float position[3];
        for(int i = 0; i < 3; ++i) {
            const u32 moved = start[i] + static_cast<u32>(velocity[i]) * frame - static_cast<u32>(middle[i]);
            position[i] = static_cast<float>(middle[i] + static_cast<int>(moved & (BOX - 1)) - BOX / 2);
        }

        //A thin triangle: two points across the screen and the tail where the flake was
        GX_Position3f32(position[0] + view[1][0] * SIZE, position[1] + view[1][1] * SIZE, position[2] + view[1][2] * SIZE);
        GX_Color4u8(0xFF, 0xFF, 0xFF, alpha);
        GX_Position3f32(position[0] - view[0][0] * SIZE, position[1] - view[0][1] * SIZE, position[2] - view[0][2] * SIZE);
        GX_Color4u8(0xFF, 0xFF, 0xFF, alpha);
        GX_Position3f32(position[0] - velocity[0] * STREAK, position[1] - velocity[1] * STREAK,
            position[2] - velocity[2] * STREAK);
        GX_Color4u8(0xE0, 0xEC, 0xFF, 0);
    }
    nw4r::g3d::G3DState::Invalidate(0x7ff);
}

}//namespace Events
}//namespace Unhinged
