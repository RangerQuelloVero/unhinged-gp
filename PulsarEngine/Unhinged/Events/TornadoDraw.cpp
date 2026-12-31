#include <kamek.hpp>
#include <core/nw4r/g3d/ScnRoot.hpp>
#include <core/rvl/gx/GX.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/TornadoEvent.hpp>
#include <Unhinged/Modes.hpp>

//The giant tornado on the horizon: the game has no model for it, so it is a funnel drawn by code at the end of
//the 3D scene (the hook is the one of the bubbles, Items/BubbleDraw.cpp). It stays at the same distance from the
//camera and always in the same direction of the world, like a mountain very far away: nothing can reach it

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

static const float DISTANCE = 40000.0f;
static const float HEIGHT = 28000.0f;
static const float BELOW = 4000.0f; //how far under the camera it starts, behind the ground
static const float BOTTOM_RADIUS = 900.0f;
static const float TOP_RADIUS = 11000.0f;
static const float SWAY = 2200.0f;
static const int RINGS = 16;
static const int SIDES = 24;
static const int STEPS = 96; //of the circle, 4 for each side
static const u32 ALPHA = 0xE0;

static float circle[STEPS][2]; //cosine and sine

static void MakeCircle() {
    float x = 1.0f, y = 0.0f;
    for(int i = 0; i < STEPS; ++i) {
        circle[i][0] = x;
        circle[i][1] = y;
        const float next = x * 0.99785892f - y * 0.06540313f; //turned by a step
        y = x * 0.06540313f + y * 0.99785892f;
        x = next;
    }
}
static RaceLoadHook tornadoLoad(MakeCircle);

static void SetState(const float view[3][4]) {
    const u8 noColour[4] = {0, 0, 0, 0};
    GXSetFog(0, noColour, 0.0f, 0.0f, 0.0f, 0.0f); //or the haze would hide it

    GXSetNumChans(1);
    GX::SetChanCtrl(GX::GX_COLOR0A0, false, GX::GX_SRC_REG, GX::GX_SRC_VTX, 0, GX::GX_DF_NONE, GX::GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumIndStages(0);
    GXSetNumTevStages(1);
    GXSetTevDirect(GX::GX_TEVSTAGE0);
    GX::SetTevOrder(GX::GX_TEVSTAGE0, GX::GX_TEXCOORD_NULL, GX::GX_TEXMAP_NULL, GX::GX_COLOR0A0);
    GX::SetTevOp(GX::GX_TEVSTAGE0, GX::GX_PASSCLR);
    GX::SetBlendMode(GX::GX_BM_BLEND, GX::GX_BL_SRCALPHA, GX::GX_BL_INVSRCALPHA, GX::GX_LO_COPY);
    GX::SetZMode(true, GX::GX_LEQUAL, false); //hidden by the track in front of it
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
void DrawTornado(const float view[3][4]) {
    const float strength = GetTornadoStrength();
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(strength <= 0.0f || raceinfo == nullptr || raceinfo->stage != RACESTAGE_RACE) return;

    //Where the camera is, from its matrix
    float camera[3];
    for(int i = 0; i < 3; ++i) camera[i] = -(view[0][i] * view[0][3] + view[1][i] * view[1][3] + view[2][i] * view[2][3]);

    const u32 frame = raceinfo->raceFrames;
    const u32 place = Hash(GetRaceSeed() + 0x7041) % STEPS;
    const float centreX = camera[0] + DISTANCE * circle[place][0];
    const float centreZ = camera[2] + DISTANCE * circle[place][1];
    const u32 alpha = static_cast<u32>(ALPHA * strength);

    SetState(view);
    float x[2], z[2], y[2], radius[2];
    for(int ring = 0; ring < RINGS; ++ring) {
        for(int edge = 0; edge < 2; ++edge) {
            const float up = static_cast<float>(ring + edge) / RINGS; //0 to 1
            radius[edge] = BOTTOM_RADIUS + (TOP_RADIUS - BOTTOM_RADIUS) * up * up;
            //The funnel bends and straightens again, more in the middle of it than at its foot
            const u32 bend = (frame / 3 + (ring + edge) * 5) % STEPS;
            x[edge] = centreX + SWAY * up * circle[bend][0];
            z[edge] = centreZ + SWAY * up * circle[bend][1];
            y[edge] = camera[1] - BELOW + HEIGHT * up;
        }

        GX::Begin(GX::GX_TRIANGLESTRIP, GX::GX_VTXFMT0, (SIDES + 1) * 2);
        for(int side = 0; side <= SIDES; ++side) {
            for(int edge = 0; edge < 2; ++edge) {
                //Turns faster at the foot than at the top
                const u32 turn = (side % SIDES) * (STEPS / SIDES) + frame * (RINGS + 8 - ring) / 12 + (ring + edge) * 6;
                const float* point = circle[turn % STEPS];
                //Dark and light stripes, which turn with it; lighter the higher
                const u32 grey = 50 + ring * 5 + ((side % SIDES) % 3 == 0 ? 45 : 0) + ((side % 2) == 0 ? 12 : 0);
                GX_Position3f32(x[edge] + radius[edge] * point[0], y[edge], z[edge] + radius[edge] * point[1]);
                GX_Color4u8(grey, grey + 3, grey + 10, alpha);
            }
        }
    }
    nw4r::g3d::G3DState::Invalidate(0x7ff);
}

}//namespace Events
}//namespace Unhinged
