#ifndef _UNHINGED_EVENT_
#define _UNHINGED_EVENT_
#include <kamek.hpp>

//Random events that happen during a race, for one or more laps of the player in 1st.
//To add one: derive from Event and create a single static instance, nothing else has to change.

namespace Unhinged {
namespace Events {

//Will become in-game settings
static const int EVENTS_PER_RACE = 4; //0 turns the events off
static const int EVENT_LAPS = 2;

class Event {
public:
    bool IsActive() const { return this->active; } //true from the start to the end of the event
    float GetStrength() const { return this->strength; } //0 to 1, changes gradually

protected:
    Event();
    virtual bool IsEnabled() const { return true; }

private:
    Event* next;
    bool active;
    float strength;
    static Event* first;
    friend class Mgr;
};

class Mgr {
public:
    static void OnRaceLoad(); //forgets the events of the previous race
    static void OnRaceFrame();

private:
    static void Plan();
    static const int MAX_PLANNED = 4;
    struct Planned {
        int firstLap; //starts when 1st begins this lap...
        int lastLap; //...and ends when 1st completes this one
        Event* event;
    };
    static Planned planned[MAX_PLANNED];
    static int plannedCount;
    static bool isPlanned;
};

}//namespace Events
}//namespace Unhinged
#endif
