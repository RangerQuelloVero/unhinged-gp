#include <kamek.hpp>
#include <MarioKartWii/Effect/EffectMgr.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <Unhinged/Modes.hpp>

//Hybrid drift instead of automatic: who picks automatic drifts on its own until the drift button is pressed,
//then drifts by hand, with mini turbos, until that drift is over.
//The way of switching between the two comes from Retro Rewind, PulsarEngine/Extra/HybridDrift.cpp of
//https://github.com/Retro-Rewind-Team/rr-pulsar (GPL-3.0; original code by Ismy and CLF78, with fixes by Ro),
//changed on 2027-01-01 to apply to local hybrid players only and to keep the camera of automatic drift.
//Time trials keep the game's automatic drift (ghosts)

namespace Unhinged {
namespace Race {

static const u32 CPU = 0x1, REAL_LOCAL = 0x2, AUTOMATIC = 0x10, GHOST = 0x40; //Kart::Status::bitfield4
//Kart::Status::bitfield0
static const u32 DRIFT_INPUT = 0x4, HOP_START = 0x80, AUTO_DRIFT = 0x10000000;

//The local players with hybrid drift. Extern for the assembly, which relies on the layout: 8 bytes each
struct HybridSlot {
    const Kart::Status* status;
    u32 type; //of the vehicle: kart, outside drift bike, inside drift bike
};
extern "C" { HybridSlot ugpHybrid[4]; }
static int hybridCount;
static void ResetHybrid() {
    for(int i = 0; i < 4; ++i) ugpHybrid[i].status = nullptr;
    hybridCount = 0;
}
static RaceLoadHook hybridLoad(ResetHybrid);

//Runs for every kart right after its inputs have been read, before its movement is updated
extern "C" void ugpHybridInput(Kart::Status* status) {
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return;
    const u32 flags = status->bitfield4;
    if((flags & (CPU | GHOST)) != 0 || (flags & REAL_LOCAL) == 0) return;

    int slot = 0;
    while(slot < hybridCount && ugpHybrid[slot].status != status) ++slot;

    const Kart::Manager* manager = Kart::Manager::sInstance;
    int index = 0;
    while(index < manager->playerCount && manager->players[index]->pointers.kartStatus != status) ++index;
    if(index >= manager->playerCount) return;
    Kart::Player* player = manager->players[index];

    if(slot == hybridCount) { //not known yet
        if((flags & AUTOMATIC) == 0 || hybridCount >= 4) return;
        ugpHybrid[slot].status = status;
        ugpHybrid[slot].type = player->GetStats().type;
        ++hybridCount;
    }

    if((status->bitfield0 & (DRIFT_INPUT | HOP_START)) != 0) {
        status->bitfield4 &= ~AUTOMATIC;
        status->bitfield0 &= ~AUTO_DRIFT;
    }

    //the drift sparks follow their own copy of the choice
    Effects::Mgr* effects = Effects::Mgr::sInstance;
    if(effects != nullptr && effects->players[index] != nullptr) {
        effects->players[index]->isAutomaticDrift = (status->bitfield4 & AUTOMATIC) != 0;
    }
}

//Replaces "mr r3,r30", the status, at the end of the input update
static asmFunc InputDone() {
    ASM(
        nofralloc;
        stwu r1, -0x10(r1);
        mflr r0;
        stw r0, 0x14(r1);
        mr r3, r30;
        bl ugpHybridInput;
        mr r3, r30;
        lwz r0, 0x14(r1);
        mtlr r0;
        addi r1, r1, 0x10;
        blr;
    )
}
kmCall(0x80594aa8, InputDone);

//Replaces "lwz r0,0x14(r4)" before the game decides whether to read the drift button, which it does not do
//with automatic drift. Only r0, r12 and cr0 can be used in this hook and in the next one
static asmFunc DriftButtonFlags() {
    ASM(
        nofralloc;
        lis r12, ugpHybrid@ha;
        addi r12, r12, ugpHybrid@l;
        lwz r0, 0(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 8(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 16(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 24(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 0x14(r4);
        blr;
    hybrid:
        lwz r0, 0x14(r4);
        rlwinm r0, r0, 0, 28, 26; //not automatic
        blr;
    )
}
kmCall(0x80594a58, DriftButtonFlags);

//Replaces "lwz r0,0x14(status)" where the movement picks between the two drifts. Karts, and outside drift
//bikes while not drifting on their own, take the manual path: it is what straightens them after a drift.
//Inside drift bikes are left as they are
static asmFunc DriftPathFlags() {
    ASM(
        nofralloc;
        lis r12, ugpHybrid@ha;
        addi r12, r12, ugpHybrid@l;
        lwz r0, 0(r12); cmplw r3, r0; beq found;
        lwzu r0, 8(r12); cmplw r3, r0; beq found;
        lwzu r0, 8(r12); cmplw r3, r0; beq found;
        lwzu r0, 8(r12); cmplw r3, r0; beq found;
    vanilla:
        lwz r0, 0x14(r3);
        blr;
    found:
        lwz r0, 4(r12);
        cmpwi r0, 2; //inside drift bike
        beq vanilla;
        cmpwi r0, 0; //kart
        beq manual;
        lwz r0, 4(r3);
        andis. r0, r0, 0x1000; //drifting on its own
        bne vanilla;
    manual:
        lwz r0, 0x14(r3);
        rlwinm r0, r0, 0, 28, 26;
        blr;
    )
}
kmCall(0x8057930c, DriftPathFlags);
kmCall(0x80578dcc, DriftPathFlags);

//Automatic drift comes back when the game ends a drift, not before. Replaces "lwz r0,4(status)" in the two
//places that do it. Only r0, r12 and cr0 can be used in these hooks
static asmFunc DriftEndR3() {
    ASM(
        nofralloc;
        lis r12, ugpHybrid@ha;
        addi r12, r12, ugpHybrid@l;
        lwz r0, 0(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 8(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 16(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 24(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 4(r3);
        blr;
    hybrid:
        lwz r0, 0x14(r3);
        ori r0, r0, 0x10;
        stw r0, 0x14(r3);
        lwz r0, 4(r3);
        blr;
    )
}
kmCall(0x8057dfa8, DriftEndR3);

static asmFunc DriftEndR4() {
    ASM(
        nofralloc;
        lis r12, ugpHybrid@ha;
        addi r12, r12, ugpHybrid@l;
        lwz r0, 0(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 8(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 16(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 24(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 4(r4);
        blr;
    hybrid:
        lwz r0, 0x14(r4);
        ori r0, r0, 0x10;
        stw r0, 0x14(r4);
        lwz r0, 4(r4);
        blr;
    )
}
kmCall(0x8057e018, DriftEndR4);

//The angle of the automatic drift never builds up: left to grow it makes the kart slide sideways.
//Replaces the test of the automatic drift flag, which the code after it still needs in cr0
static asmFunc AutoDriftAngle() {
    ASM(
        nofralloc;
        lis r12, ugpHybrid@ha;
        addi r12, r12, ugpHybrid@l;
        lwz r0, 0(r12); cmplw r6, r0; beq hybrid;
        lwz r0, 8(r12); cmplw r6, r0; beq hybrid;
        lwz r0, 16(r12); cmplw r6, r0; beq hybrid;
        lwz r0, 24(r12); cmplw r6, r0; beq hybrid;
        b test;
    hybrid:
        li r0, 0;
        stw r0, 0x1c8(r3); //autoDriftAngle
    test:
        lwz r0, 0x14(r6);
        rlwinm. r0, r0, 0, 27, 27;
        blr;
    )
}
kmCall(0x8057e108, AutoDriftAngle);

//The camera of a hybrid player moves like the one of automatic drift, also while drifting by hand: it never
//swings to the side, so there is nothing for it to snap back from when the drift ends.
//Replaces "lwz r5,4(r4)", the status flags with which the camera decides to swing out. Only r0, r12 and cr0
//can be used
static asmFunc CameraDriftFlags() {
    ASM(
        nofralloc;
        lis r12, ugpHybrid@ha;
        addi r12, r12, ugpHybrid@l;
        lwz r0, 0(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 8(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 16(r12); cmplw r4, r0; beq hybrid;
        lwz r0, 24(r12); cmplw r4, r0; beq hybrid;
        lwz r5, 4(r4);
        blr;
    hybrid:
        lwz r5, 4(r4);
        rlwinm r5, r5, 0, 29, 27; //no manual drift
        rlwinm r5, r5, 0, 13, 11; //no hop
        blr;
    )
}
kmCall(0x805a30b0, CameraDriftFlags);

//The camera also asks "is the drift automatic?" to scale its position, which would jump each time a hybrid
//player changes drift. Replaces that call: for hybrid players the answer is always yes
static asmFunc CameraIsAutomatic() {
    ASM(
        nofralloc;
        lwz r3, 0(r3);
        lwz r3, 4(r3);
        lis r12, ugpHybrid@ha;
        addi r12, r12, ugpHybrid@l;
        lwz r0, 0(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 8(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 16(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 24(r12); cmplw r3, r0; beq hybrid;
        lwz r0, 0x14(r3);
        rlwinm r3, r0, 28, 31, 31;
        blr;
    hybrid:
        li r3, 1;
        blr;
    )
}
kmCall(0x805a35bc, CameraIsAutomatic);

}//namespace Race
}//namespace Unhinged
