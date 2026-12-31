#ifndef _UNHINGED_BLIZZARD_
#define _UNHINGED_BLIZZARD_

namespace Unhinged {
namespace Events {

float GetBlizzardStrength(); //0 to 1, the white sky of the blizzard
void DrawBlizzard(const float view[3][4]); //BlizzardDraw.cpp, the snow in the wind

}//namespace Events
}//namespace Unhinged
#endif
