#ifndef _UNHINGED_LAPCOUNT_
#define _UNHINGED_LAPCOUNT_
#include <kamek.hpp>

namespace Unhinged {
namespace Race {

//Laps the race being loaded says it has. trackLaps is what the track asks for
u8 GetShownLapCount(u8 trackLaps);

//True if the race can go on past those, by an amount nobody is told: long races only
bool HasHiddenLaps(u8 shownLaps);

//Laps the race being loaded really has, which is what the game is told
u8 GetRaceLapCount(u8 trackLaps);

}//namespace Race
}//namespace Unhinged
#endif
