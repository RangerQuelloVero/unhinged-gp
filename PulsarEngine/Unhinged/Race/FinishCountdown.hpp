#ifndef _UNHINGED_FINISHCOUNTDOWN_
#define _UNHINGED_FINISHCOUNTDOWN_
#include <kamek.hpp>

namespace Unhinged {
//Time of the race at which an online race is closed, in ms: 5 minutes after the first kart finishes
u32 GetOnlineRaceEnd();
}//namespace Unhinged
#endif
