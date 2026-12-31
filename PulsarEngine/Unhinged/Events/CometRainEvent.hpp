#ifndef _UNHINGED_COMET_RAIN_
#define _UNHINGED_COMET_RAIN_

namespace Unhinged {
namespace Events {

float GetRedSkyStrength();

//Leaves the comets out of the track when the race has no comet rain
void PrepareComets(); //0 to 1, the sky of the comet rain

}//namespace Events
}//namespace Unhinged
#endif
