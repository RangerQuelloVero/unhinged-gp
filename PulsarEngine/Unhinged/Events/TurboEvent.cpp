#include <kamek.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Events/TurboEvent.hpp>

//Drift frenzy: a quiet event. Drifts charge much faster and have one more level (karts 4, bikes 3).
//The charge itself is in Race/DriftCharge.cpp

namespace Unhinged {
namespace Events {

class TurboEvent : public Event {
public:
    TurboEvent() : Event(LIGHT) {}
    const char* GetName() const override { return "Frenesia derapata"; }
    const char* GetIconPane() const override { return "frenzy"; }
};
static TurboEvent turboEvent;

bool IsTurboEvent() { return turboEvent.IsActive(); }

}//namespace Events
}//namespace Unhinged
