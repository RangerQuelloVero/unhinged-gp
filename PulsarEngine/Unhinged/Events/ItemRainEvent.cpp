#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <core/egg/Math/Math.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Items/Behaviours.hpp>

//Item rain: items keep falling on the road ahead of the racers. Some are good to drive into, some are not
#include <Unhinged/Modes.hpp>

namespace Unhinged {
namespace Events {

static const u32 INTERVAL = 15; //frames between two items
static const float NEAREST = 2500.0f; //distance ahead of the kart
static const float SPREAD = 3500.0f;
static const float SIDE = 600.0f;
static const float HEIGHT = 900.0f;

struct Drop {
    ItemId item;
    u8 weight;
};
static const Drop drops[] = {
    { BANANA, 40 },
    { MUSHROOM, 25 },
    { FAKE_ITEM_BOX, 15 },
    { BOBOMB, 10 },
    { STAR, 10 },
};
static const int DROP_COUNT = sizeof(drops) / sizeof(drops[0]);

class ItemRainEvent : public Event {
public:
    ItemRainEvent() : Event(LIGHT), seed(0) {}
    const char* GetName() const override { return "Pioggia oggetti"; }
    void Update();
    const char* GetIconPane() const override { return "crown"; }
protected:
    //The items it drops exist only on this console: not online until they are sent to the others
    bool IsEnabled() const override { return !IsOnlineRace(Racedata::sInstance->racesScenario.settings.gamemode); }
private:
    u32 NextRandom(u32 limit) {
        this->seed = this->seed * 1664525 + 1013904223;
        return (this->seed >> 16) % limit;
    }
    u32 seed;
};
static ItemRainEvent itemRain;

void ItemRainEvent::Update() {
    if(!this->IsActive()) return;
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(raceinfo->raceFrames % INTERVAL != 0) return;

    u32 roll = this->NextRandom(100);
    int i = 0;
    while(i < DROP_COUNT - 1 && roll >= drops[i].weight) roll -= drops[i++].weight;
    const ItemId item = drops[i].item;
    if(!Item::Manager::IsThereCapacityForItem(item)) return;

    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    const u32 playerId = this->NextRandom(playerCount);
    Item::Player& player = Item::Manager::sInstance->players[playerId];

    //Ahead of where the kart is going, so it can be seen and avoided
    const Vec3& speed = player.GetSpeed();
    const float squared = speed.x * speed.x + speed.z * speed.z;
    if(squared < 100.0f) return; //too slow to tell where it is going
    const float inverse = EGG::Math::FrSqrt(squared);
    const float x = speed.x * inverse;
    const float z = speed.z * inverse;
    const float ahead = NEAREST + static_cast<float>(this->NextRandom(static_cast<u32>(SPREAD)));
    const float side = static_cast<float>(this->NextRandom(static_cast<u32>(2.0f * SIDE))) - SIDE;

    Vec3 position = player.GetPosition();
    position.x += x * ahead - z * side;
    position.y += HEIGHT;
    position.z += z * ahead + x * side;
    Vec3 direction;
    direction.x = x;
    direction.y = 0.0f;
    direction.z = z;
    Item::Manager::sInstance->CreateItemDirect(Items::behaviours[item].objId, position, direction, playerId);
}

static void UpdateItemRain() { itemRain.Update(); }
static RaceFrameHook itemRainFrame(UpdateItemRain);

}//namespace Events
}//namespace Unhinged
