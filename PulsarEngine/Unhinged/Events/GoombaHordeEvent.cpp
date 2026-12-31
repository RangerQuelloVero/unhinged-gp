#include <kamek.hpp>
#include <MarioKartWii/Archive/ArchiveMgr.hpp>
#include <MarioKartWii/System/Random.hpp>
#include <MarioKartWii/Objects/Object.hpp>
#include <Unhinged/Events/Event.hpp>

//Goomba horde: groups of Goombas walk across the road.
//They are the game's own Goombas (spin out, die to items, come back), added to every track by
//tools/add_comets.py from the user's copy. Outside the event they are hidden, without collision and still.
//Meant to be between a light and an extreme event: for now it is planned like a light one

extern "C" void KuriboUpdate(Object* goomba); //the game's, the name is in GameSource/symbols.txt

namespace Unhinged {
namespace Events {

static const u16 HORDE_MAGIC = 0x60BA; //setting 8 of the Goombas added to the tracks, setting 7 is their number
static const u32 HORDE = 32; //per track at most

static bool isHidden[HORDE];

class GoombaHordeEvent : public Event {
public:
    GoombaHordeEvent() : Event(LIGHT, SMALL) {}
    const char* GetName() const override { return "Orda di Goomba"; }
    const char* GetIconPane() const override { return "horde"; }
protected:
    bool IsEnabled() const override { //the track has the Goombas
        return ArchiveMgr::sInstance->GetFile(ARCHIVE_HOLDER_COURSE, "ugp_horde.bin") != nullptr;
    }
};
static GoombaHordeEvent horde;

//Replaces the update of every Goomba, those of the track itself keep working as usual
static void UpdateGoomba(Object* goomba) {
    const u16* settings = reinterpret_cast<const u16*>(goomba->gobj.raw) + 0x2A / 2;
    const u32 index = settings[6];
    if(settings[7] != HORDE_MAGIC || index >= HORDE) {
        KuriboUpdate(goomba);
        return;
    }

    const bool active = horde.IsActive();
    if(active == isHidden[index]) {
        goomba->ToggleVisible(active);
        if(active) goomba->EnableCollision();
        else goomba->DisableCollision();
        isHidden[index] = !active;
    }
    if(active) KuriboUpdate(goomba);
}
kmWritePointer(0x808c5e24, UpdateGoomba);

//Done while the race loads, when the files of the track are there
static void LoadHorde() {
    for(u32 i = 0; i < HORDE; ++i) isHidden[i] = false; //the first update hides them
}
static RaceLoadHook hordeLoad(LoadHorde);

}//namespace Events
}//namespace Unhinged
