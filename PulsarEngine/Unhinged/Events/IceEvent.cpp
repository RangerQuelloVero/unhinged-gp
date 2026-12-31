#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Item/Obj/ObjProperties.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Events/BlizzardEvent.hpp>
#include <Unhinged/Modes.hpp>

//Blizzard: the road is slippery, thrown shells are slower and bananas slide on the ice before they stop.
//The white sky is in FogEvent.cpp, the snow in BlizzardDraw.cpp.
//For the road: each frame the game moves the direction of travel of a kart towards where it points, by kclRotFactor
//(1 on a normal road, set again from the ground under the wheels): a small part of it makes the road slippery

namespace Unhinged {
namespace Events {

static const float ICE_GRIP = 0.08f; //part of the normal grip left, lower slides more
static const float ICE_DRIFT_GRIP = 0.2f; //same while drifting: with less the kart goes sideways and misses turns
static const u32 DRIFTING = 0x8 | 0x10000000; //bits of Kart::Status::bitfield0, manual and automatic drift
static const int MAX_KARTS = 24;
static const float SHELL_SPEED = 0.65f; //part of the speed of the shells left

class BlizzardEvent : public Event {
public:
    BlizzardEvent() : Event(EXTREME) {}
    const char* GetName() const override { return "Bufera"; }
    const char* GetIconPane() const override { return "ice"; } //the snowflake
};
static BlizzardEvent blizzard;

float GetBlizzardStrength() { return blizzard.GetStrength(); }

//What was written the last time: the game does not set the value again for karts in the air,
//which must not lose grip a second time
static float written[MAX_KARTS];

static void FreezeRoad(float strength) {
    const Kart::Manager* manager = Kart::Manager::sInstance;
    for(int i = 0; i < manager->playerCount && i < MAX_KARTS; ++i) {
        const Kart::Pointers& pointers = manager->players[i]->pointers;
        Kart::Movement* movement = pointers.kartMovement;
        if(movement->kclRotFactor == written[i]) continue;
        const float left = (pointers.kartStatus->bitfield0 & DRIFTING) != 0 ? ICE_DRIFT_GRIP : ICE_GRIP;
        movement->kclRotFactor *= 1.0f - strength * (1.0f - left);
        written[i] = movement->kclRotFactor;
    }
}

//The speeds of the shells, which the race sets while it loads (Race/LapSpeedModifier.cpp)
static float* const SHELL_SPEEDS[] = { &Item::greenShellSpeed, &Item::redShellInitialSpeed, &Item::redShellSpeed,
    &Item::blueShellSpeed, &Item::blueShellHomingSpeed };
static const int SHELL_COUNT = 5;
static float shellSpeeds[SHELL_COUNT]; //without the blizzard
static float shellStrength; //the one applied, negative until the speeds are saved

static void SlowShells(float strength) {
    if(shellStrength < 0.0f) {
        for(int i = 0; i < SHELL_COUNT; ++i) shellSpeeds[i] = *SHELL_SPEEDS[i];
        shellStrength = 0.0f;
    }
    if(strength == shellStrength) return;
    shellStrength = strength;
    for(int i = 0; i < SHELL_COUNT; ++i) *SHELL_SPEEDS[i] = shellSpeeds[i] * (1.0f - strength * (1.0f - SHELL_SPEED));
}

//Bananas and fake item boxes which fall on the ice slide on a little
static const ItemObjId SLIDERS[] = { OBJ_BANANA, OBJ_FAKE_ITEM_BOX };
static const int SLIDER_TYPES = 2;
static const int MAX_SLIDERS = 64; //of each kind
static const int SLIDE_FRAMES = 45;
static const float SLIDE_KEPT = 0.93f; //part of the speed left after each frame
static const float SLIDE_SPEED = 0.7f; //part of the speed it was falling with
static const float FASTEST_SLIDE = 20.0f; //per frame, along each axis
static const u32 KILLED = 0x1; //Item::Obj::bitfield74

struct Slider {
    const Item::Obj* obj;
    float lastX, lastY, lastZ;
    float x, z; //speed
    bool falling;
    int frames; //left to slide
};
static Slider sliders[SLIDER_TYPES][MAX_SLIDERS];

static float Clamp(float value) {
    if(value > FASTEST_SLIDE) return FASTEST_SLIDE;
    if(value < -FASTEST_SLIDE) return -FASTEST_SLIDE;
    return value;
}

static void Slide(Item::Obj& obj, Slider& slider, bool icy) {
    if(slider.obj != &obj || (obj.bitfield74 & KILLED) != 0) {
        slider.obj = &obj;
        slider.falling = false;
        slider.frames = 0;
    }
    else if(slider.frames > 0) {
        --slider.frames;
        obj.position.x += slider.x;
        obj.position.z += slider.z;
        slider.x *= SLIDE_KEPT;
        slider.z *= SLIDE_KEPT;
    }
    else {
        const float x = obj.position.x - slider.lastX;
        const float y = obj.position.y - slider.lastY;
        const float z = obj.position.z - slider.lastZ;
        const float across = x * x + z * z;
        if(y < -3.0f && across > 25.0f) { //coming down from a throw
            slider.falling = true;
            slider.x = Clamp(x * SLIDE_SPEED);
            slider.z = Clamp(z * SLIDE_SPEED);
        }
        else if(slider.falling && across < 4.0f && y < 2.0f && y > -2.0f) { //it has landed
            slider.falling = false;
            if(icy) slider.frames = SLIDE_FRAMES;
        }
    }
    slider.lastX = obj.position.x;
    slider.lastY = obj.position.y;
    slider.lastZ = obj.position.z;
}

static void SlideItems(bool icy) {
    for(int type = 0; type < SLIDER_TYPES; ++type) {
        const Item::ObjHolder& holder = Item::Manager::sInstance->itemObjHolders[SLIDERS[type]];
        for(u32 i = 0; i < holder.bodyCount && i < holder.capacity; ++i) {
            Item::Obj& obj = *holder.itemObj[i];
            if(obj.idx < MAX_SLIDERS) Slide(obj, sliders[type][obj.idx], icy);
        }
    }
}

static void ResetBlizzard() {
    for(int i = 0; i < MAX_KARTS; ++i) written[i] = -1.0f;
    shellStrength = -1.0f;
    for(int type = 0; type < SLIDER_TYPES; ++type) {
        for(int i = 0; i < MAX_SLIDERS; ++i) sliders[type][i].obj = nullptr;
    }
}
static RaceLoadHook blizzardLoad(ResetBlizzard);

static void BlizzardFrame() {
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return;
    if(Raceinfo::sInstance->stage != RACESTAGE_RACE) return;
    const float strength = blizzard.GetStrength();
    SlowShells(strength);
    SlideItems(strength > 0.5f);
    if(strength > 0.0f) FreezeRoad(strength);
}
static RaceFrameHook blizzardFrame(BlizzardFrame);

}//namespace Events
}//namespace Unhinged
