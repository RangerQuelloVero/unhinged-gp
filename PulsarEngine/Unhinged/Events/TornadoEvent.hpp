#ifndef _UNHINGED_TORNADO_
#define _UNHINGED_TORNADO_

namespace Unhinged {
namespace Events {

float GetTornadoStrength(); //0 to 1, the grey sky of the tornado
void DrawTornado(const float view[3][4]); //TornadoDraw.cpp, the funnel on the horizon

}//namespace Events
}//namespace Unhinged
#endif
