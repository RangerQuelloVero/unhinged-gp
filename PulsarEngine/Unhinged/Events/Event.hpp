#ifndef _UNHINGED_EVENT_
#define _UNHINGED_EVENT_
#include <kamek.hpp>

//Random events that happen during a race, for some laps of the player in 1st.
//To add one: derive from Event, give it an intensity and create a single static instance, nothing else has to change.

namespace Unhinged {
namespace Events {

//Will become in-game settings
static const int EVENT_LAPS = 2;
static const int BREAK_LAPS = 2; //laps without events between two of them, at least
static const int EXTREME_BREAK_LAPS = 6; //same between two extreme events
static const int MAX_EXTREME = 2; //per race
static const int SECOND_EXTREME_BEFORE_LAP = 7; //there is a second one only if the first starts before this lap
static const int MAX_LIGHT = 3; //per race, with one extreme event
static const int MAX_LIGHT_WITH_TWO_EXTREME = 1;
static const u32 ANNOUNCEMENT_FRAMES = 4 * 60;

//How much an event changes the race
enum Intensity {
    LIGHT, //the race goes on as usual, with something more to deal with
    EXTREME, //changes how you have to drive
    INTENSITY_COUNT
};

class Event {
public:
    bool IsActive() const { return this->active; } //true from the start to the end of the event
    float GetStrength() const { return this->strength; } //0 to 1, changes gradually

protected:
    explicit Event(Intensity intensity);
    virtual bool IsEnabled() const { return true; }
    //Shown when the event begins and ends, nullptr for no notice
    virtual const wchar_t* GetStartText() const { return nullptr; }
    virtual const wchar_t* GetEndText() const { return nullptr; }

private:
    Event* next;
    const Intensity intensity;
    bool active;
    float strength;
    static Event* first;
    friend class Mgr;
};

class Mgr {
public:
    static void OnRaceLoad(); //forgets the events of the previous race
    static void OnRaceFrame();
    static const wchar_t* GetAnnouncement(); //nullptr when there is nothing to say

private:
    static void Plan();
    static Event* Pick(Intensity intensity, const Event* previous);
    static const int MAX_PLANNED = MAX_EXTREME + MAX_LIGHT;
    struct Planned {
        int firstLap; //starts when 1st begins this lap...
        int lastLap; //...and ends when 1st completes this one
        Event* event;
    };
    static Planned planned[MAX_PLANNED];
    static int plannedCount;
    static bool isPlanned;
    static const wchar_t* announcement;
    static u32 announcementEnd; //race frame
};

}//namespace Events
}//namespace Unhinged
#endif
