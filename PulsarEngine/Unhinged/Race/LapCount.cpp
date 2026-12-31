#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <Unhinged/Race/LapCount.hpp>
#include <Unhinged/Modes.hpp>
#include <Unhinged/Rules.hpp>

namespace Unhinged {
namespace Race {

u8 GetRaceLapCount(u8 trackLaps) {
    const GameMode mode = Racedata::sInstance->racesScenario.settings.gamemode;
    if(!IsUnhingedRace(mode)) return trackLaps; //time trials and ghosts keep the track's laps
    return Rules::GetLaps(); //20 unless the settings say otherwise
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
