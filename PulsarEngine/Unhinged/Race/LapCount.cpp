#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <Unhinged/Race/LapCount.hpp>

namespace Unhinged {
namespace Race {

static const u8 RACE_LAPS = 20; //will become an in-game setting

u8 GetRaceLapCount(u8 trackLaps) {
    const GameMode mode = Racedata::sInstance->racesScenario.settings.gamemode;
    //Time trials and ghosts keep the track's laps, online is not supported yet
    if(mode != MODE_GRAND_PRIX && mode != MODE_VS_RACE) return trackLaps;
    return RACE_LAPS;
}

//The game only accepts 1 to 9 laps and falls back to 3: raise the limit to 99 (cmplwi r0, 8 -> 98).
//Pulsar already removes some of the checks, see Race/LapSpeedModifier.cpp
kmWrite32(0x805328C0, 0x28000062);
kmWrite32(0x805336C8, 0x28000062); //Raceinfo::GetLapCount
kmWrite32(0x80534360, 0x28000062);
kmWrite32(0x80534BCC, 0x28000062);
kmWrite32(0x80534D04, 0x28000062);
kmWrite32(0x80534CF4, 0x60000000); //a player that leaves the race also used 3 laps

}//namespace Race
}//namespace Unhinged
