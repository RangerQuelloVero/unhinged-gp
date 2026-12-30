#include <kamek.hpp>
#include <MarioKartWii/Effect/EffectMgr.hpp>
#include <MarioKartWii/Input/ControllerHolder.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <Unhinged/Modes.hpp>

//Hybrid drift instead of automatic: who picks automatic still drifts on its own, but pressing the drift button
//drifts by hand, with mini turbos. It works by turning the kart's automatic drift flag off while doing so.
//Time trials keep the game's automatic drift (ghosts)

namespace Unhinged {
namespace Race {

static const u32 CPU = 0x1, REAL_LOCAL = 0x2, AUTOMATIC = 0x10, GHOST = 0x40; //Kart::Status::bitfield4
static const u32 MANUAL_DRIFT = 0x8, HOP = 0x80000; //Kart::Status::bitfield0
static const u16 DRIFT_BUTTON = 0x8; //Input::State::buttonActions
static const int MAX_KARTS = 24;

static bool isHybrid[MAX_KARTS]; //picked automatic: the flag alone is not enough, it is off while drifting by hand

//Both drifts turn the direction of the kart by an angle of their own, and the game only changes the one of the
//drift in use: the other has to be brought back to zero, at the pace the game uses (a stat of the vehicle)
static void Straighten(float& angle, float step) {
    if(angle > step) angle -= step;
    else if(angle < -step) angle += step;
    else angle = 0.0f;
}

//Status of the local players with hybrid drift, read by the camera hooks. Extern for the assembly
extern "C" { const Kart::Status* ugpHybridStatus[4]; }
static int hybridStatusCount;
//Part of the game's pace at which the camera comes back behind a hybrid kart, lower is softer
extern "C" { float ugpCameraSoftness = 0.35f; }

static void ResetHybrid() {
    for(int i = 0; i < 4; ++i) ugpHybridStatus[i] = nullptr;
    hybridStatusCount = 0;
    for(int i = 0; i < MAX_KARTS; ++i) isHybrid[i] = false;
}
static RaceLoadHook hybridLoad(ResetHybrid);

static void UpdateHybrid() {
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return;
    const Kart::Manager* manager = Kart::Manager::sInstance;
    for(int i = 0; i < manager->playerCount && i < MAX_KARTS; ++i) {
        Kart::Player* player = manager->players[i];
        Kart::Status* status = player->pointers.kartStatus;
        const u32 flags = status->bitfield4;
        if((flags & (CPU | GHOST)) != 0 || (flags & REAL_LOCAL) == 0) continue;
        if((flags & AUTOMATIC) != 0 && !isHybrid[i]) {
            isHybrid[i] = true;
            if(hybridStatusCount < 4) ugpHybridStatus[hybridStatusCount++] = status;
        }
        if(!isHybrid[i]) continue;

        const bool pressed = (player->GetControllerHolder().inputStates[0].buttonActions & DRIFT_BUTTON) != 0;
        const bool manual = pressed || (status->bitfield0 & (MANUAL_DRIFT | HOP)) != 0;
        Kart::Movement* movement = player->pointers.kartMovement;
        const float step = player->GetStats().unknown_0x68;
        if(manual) {
            status->bitfield4 &= ~AUTOMATIC;
            //left in place it would add to the manual drift and whip the kart around
            Straighten(movement->autoDriftAngle, step);
        }
        else {
            status->bitfield4 |= AUTOMATIC;
            //left in place the kart would keep sliding sideways while going straight
            Straighten(movement->outsideDriftAngle, step);
        }

        //the drift sparks follow their own copy of the choice
        Effects::Mgr* effects = Effects::Mgr::sInstance;
        if(effects != nullptr && effects->players[i] != nullptr) effects->players[i]->isAutomaticDrift = !manual;
    }
}
static RaceFrameHook hybridFrame(UpdateHybrid);

//The camera has its own way of following a drift by hand: turned sideways, then snapping back when the drift
//ends. For hybrid players it always reads the flag as automatic. These replace "lwz r0,0x14(status)";
//only r0, r12 and cr0 can be used
#define CAMERA_FLAGS(name, status) \
    static asmFunc name() { \
        ASM( \
            nofralloc; \
            lis r12, ugpHybridStatus@ha; \
            addi r12, r12, ugpHybridStatus@l; \
            lwz r0, 0(r12); cmplw status, r0; beq hybrid; \
            lwz r0, 4(r12); cmplw status, r0; beq hybrid; \
            lwz r0, 8(r12); cmplw status, r0; beq hybrid; \
            lwz r0, 12(r12); cmplw status, r0; beq hybrid; \
            lwz r0, 0x14(status); \
            blr; \
        hybrid: \
            lwz r0, 0x14(status); \
            ori r0, r0, 0x10; \
            blr; \
        ) \
    }

CAMERA_FLAGS(CameraOffsetFlags, r3)
kmCall(0x805a311c, CameraOffsetFlags);
CAMERA_FLAGS(CameraReturnFlags, r4)
kmCall(0x805a3294, CameraReturnFlags);

//Replaces "lfs f2,0x10c(r30)", the pace of the return with automatic drift. r4 is still the status;
//f0 is loaded again right after
static asmFunc CameraReturnPace() {
    ASM(
        nofralloc;
        lis r12, ugpHybridStatus@ha;
        addi r12, r12, ugpHybridStatus@l;
        lwz r0, 0(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 4(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 8(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 12(r12); cmplw r4, r0; beq hybrid;
        lfs f2, 0x10c(r30);
        blr;
    hybrid:
        lfs f2, 0x10c(r30);
        lis r12, ugpCameraSoftness@ha;
        lfs f0, ugpCameraSoftness@l(r12);
        fmuls f2, f2, f0;
        blr;
    )
}
kmCall(0x805a32a0, CameraReturnPace);

}//namespace Race
}//namespace Unhinged
