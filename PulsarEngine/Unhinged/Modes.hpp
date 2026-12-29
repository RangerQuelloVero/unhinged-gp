#ifndef _UNHINGED_MODES_
#define _UNHINGED_MODES_
#include <MarioKartWii/Race/RaceData.hpp>

//Which races Unhinged GP changes

namespace Unhinged {

inline bool IsOnlineRace(GameMode mode) { return mode == MODE_PRIVATE_VS || mode == MODE_PUBLIC_VS; }

//Time trials, battles and ghosts stay as they are
inline bool IsUnhingedRace(GameMode mode) { return mode == MODE_GRAND_PRIX || mode == MODE_VS_RACE || IsOnlineRace(mode); }

}//namespace Unhinged
#endif
