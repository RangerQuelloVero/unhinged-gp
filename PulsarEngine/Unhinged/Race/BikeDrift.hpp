#ifndef _UNHINGED_BIKEDRIFT_
#define _UNHINGED_BIKEDRIFT_
#include <kamek.hpp>
#include <MarioKartWii/Kart/KartFunctions.hpp>

//The "Bike Drift" setting: who plays chooses whether the bike drifts inside or outside

namespace Unhinged {
namespace Race {

//Changes the stats of a player about to be built, if they drive a bike
void ApplyBikeDrift(Kart::Stats& stats, u32 playerId);

}//namespace Race
}//namespace Unhinged
#endif
