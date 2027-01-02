#ifndef _UNHINGED_EVENT_
#define _UNHINGED_EVENT_
#include <kamek.hpp>

//Random events that happen during a race, for some laps of the player in 1st.
//To add one: derive from Event, give it an intensity and create a single static instance, nothing else has to change.

namespace Unhinged {
namespace Events {

//Will become in-game settings
static const int EVENT_LAPS = 2;
static const int BREAK_LAPS = 2; //laps without events between two of them, as a rule
static const int MIN_EVENTS = 4; //per race, short races have fewer
static const int MAX_EVENTS = 5; //as a rule...
static const int RARE_EVENTS = 6; //...but once in a while the race is packed, with 1 lap breaks
static const int RARE_ONE_IN = 20; //races
static const int MIN_EXTREME = 2; //of those, the extreme ones: the others are light
static const int MAX_EXTREME = 3;
static const int HIDDEN_EVENTS = 2; //more, at most, on the laps past the ones the counter shows
static const int PAIR_ONE_IN = 3; //light events which come with a second light one
//What the events of one race can cost in memory, adding up each kind once
static const int MEMORY_BUDGET = 2;
//Longest stretches without events: before the first one, between two, after the last one
static const int MAX_LEAD_LAPS = 2;
static const int MAX_BREAK_LAPS = 4;
static const int MAX_TAIL_LAPS = 3;

//How much an event changes the race
enum Intensity {
    LIGHT, //the race goes on as usual, with something more to deal with
    EXTREME, //changes how you have to drive
    INTENSITY_COUNT
};

//What has to be loaded for an event, which counts towards MEMORY_BUDGET
enum MemoryCost {
    FREE, //only code: it can be in every race
    SMALL, //a few objects
    HEAVY //a model for every racer
};

class Event {
public:
    bool IsActive() const { return this->active; } //true from the start to the end of the event
    float GetStrength() const { return this->strength; } //0 to 1, changes gradually
    //Picture of the layout ugp_event shown while the event goes on, nullptr for none
    virtual const char* GetIconPane() const { return nullptr; }
    virtual const char* GetName() const = 0; //shown by the development window, plain ASCII

protected:
    explicit Event(Intensity intensity, MemoryCost cost = FREE);
    virtual bool IsEnabled() const { return true; }

private:
    Event* next;
    const Intensity intensity;
    const MemoryCost cost;
    bool active;
    float strength;
    static Event* first;
    friend class Mgr;
};

class Mgr {
public:
    static void OnRaceLoad(); //forgets the events of the previous race
    static void OnRaceFrame();
    //True if the race being loaded will have this event, so only what is needed gets loaded.
    //The plan depends only on the race, so it can be made before the race starts
    static bool IsInRace(const Event& wanted);
    //nullptr when no event is going on. Two light events can go on at once: which is 0 or 1
    static const Event* GetActive(int which = 0);
    static const Event* Get(int index); //every event of the mod, nullptr past the last

private:
    static void Plan();
    static Event* Pick(Intensity intensity);
    static const Event* FindPartner(const Event& event);
    static void Add(int firstLap, int lastLap, Intensity intensity);
    static const int MAX_PLANNED = RARE_EVENTS + HIDDEN_EVENTS;
    struct Planned {
        int firstLap; //starts when 1st begins this lap...
        int lastLap; //...and ends when 1st completes this one
        Event* event;
        const Event* partner; //a second light event on the same laps, or nullptr
    };
    static Planned planned[MAX_PLANNED];
    static int plannedCount;
    static bool isPlanned;
};

}//namespace Events
}//namespace Unhinged
#endif
