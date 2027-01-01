#include <kamek.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPointers.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <Unhinged/Events/TurboEvent.hpp>
#include <Unhinged/Modes.hpp>

//Charge of the mini turbo while drifting, in place of the game's own for karts and bikes.
//driftState: 1 charging, 2 mini turbo (blue), 3 super (orange), 4 ultra (purple), 5 fourth level (green).
//Karts reach 4 and bikes 3; the drift frenzy event adds one level to both. Time trials stay as the game's (ghosts).
//The boosts and the sparks of levels 4 and 5 are in Race/UltraMiniTurbos.cpp

namespace Unhinged {
namespace Race {

//Values of the game
static const int ADD = 2;
static const int STICK_BONUS = 3; //more, with the stick towards the inside of the drift
static const float STICK_THRESHOLD = 0.4f;
static const int MT_CHARGE = 270;
//Outside time trials every level charges faster: 3 a frame, 8 with the stick inwards, in place of 2 and 5
static const int FAST_ADD = 3;
static const int FAST_STICK_BONUS = 5;
//smtCharge needed for levels 3, 4 and 5
static const int LEVEL_CHARGE[3] = { 300, 550, 800 };
static const int TURBO_RATE = 3; //times faster during the turbo event
static const u32 NO_SUPER = 0x8; //bit of Kart::Status::bitfield4 with which the game stops karts at level 2

static int Charge(Kart::Movement& movement) {
    const int state = movement.driftState;
    if(state < 1) return 0;

    const bool isBike = movement.GetStats().type != KART;
    const bool isUnhinged = IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode);
    const bool isTurbo = isUnhinged && Events::IsTurboEvent();
    int maxState = isBike ? 2 : 3; //the game's
    if(isUnhinged) ++maxState; //three levels for karts, two for bikes
    if(isTurbo) ++maxState;
    if(state >= maxState) return 0;

    const Kart::Status& status = *movement.pointers->kartStatus;
    int add = isUnhinged ? FAST_ADD : ADD;
    //hopStickX is 1 for a drift to the left and -1 for one to the right, the opposite of the stick
    const float inwards = movement.hopStickX == -1 ? status.stickX : -status.stickX;
    //Outside time trials holding the stick down counts too
    const bool isDown = isUnhinged && status.stickY < -STICK_THRESHOLD;
    if(inwards > STICK_THRESHOLD || isDown) add += isUnhinged ? FAST_STICK_BONUS : STICK_BONUS;
    if(isTurbo) add *= TURBO_RATE;

    if(state == 1) {
        const int charge = movement.mtCharge + add;
        movement.mtCharge = charge > MT_CHARGE ? MT_CHARGE : charge;
        if(charge > MT_CHARGE) movement.driftState = 2;
    }
    if(movement.driftState < 2 || maxState < 3 || (!isBike && (status.bitfield4 & NO_SUPER) != 0)) return 0;

    const int max = LEVEL_CHARGE[maxState - 3];
    int charge = movement.smtCharge + add;
    if(charge > max) charge = max;
    movement.smtCharge = charge;
    for(int level = maxState; level > movement.driftState; --level) {
        if(charge >= LEVEL_CHARGE[level - 3]) {
            movement.driftState = level;
            break;
        }
    }
    return 0;
}
kmBranch(0x8057ee50, Charge); //Kart::Movement::UpdateMTCharge
kmBranch(0x80588888, Charge); //Kart::MovementBike::UpdateMTCharge

}//namespace Race
}//namespace Unhinged
