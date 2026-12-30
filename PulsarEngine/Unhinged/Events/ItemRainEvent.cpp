#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <core/egg/Math/Math.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Items/Behaviours.hpp>
#include <Unhinged/Dev/DevMode.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>

//Item rain: items keep falling on the road. Some are good to drive into, some are not.
//Offline they fall ahead of the racers. Online each kart is in a slightly different place on each console, so the
//items fall on points of the track's route picked from the race seed and timer alone: the same for everyone
#include <Unhinged/Modes.hpp>

namespace Unhinged {
namespace Events {

static const u32 INTERVAL = 15; //frames between two items
static const float NEAREST = 2500.0f; //distance ahead of the kart
static const float SPREAD = 3500.0f;
static const float SIDE = 600.0f;
static const float HEIGHT = 900.0f;
static const float ROUTE_SIDE = 30.0f; //online: how far from the middle of the road, for each unit of its width
static const float LONGEST_STEP = 12000.0f; //route points farther apart than this are a cannon or a jump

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
protected:
    //Online the items fall in the same places for everyone, but what is left of them on the road drifts apart
    //from console to console (their removal is not sent): only in online test builds until that is solved
#ifndef UGP_ONLINE_TEST
    bool IsEnabled() const override { return !IsOnlineRace(Racedata::sInstance->racesScenario.settings.gamemode); }
#endif
private:
    static ItemId PickItem(u32 roll);
    static void DropOnRoute(u32 tick);
    u32 NextRandom(u32 limit) {
        this->seed = this->seed * 1664525 + 1013904223;
        return (this->seed >> 16) % limit;
    }
    u32 seed;
};
static ItemRainEvent itemRain;

ItemId ItemRainEvent::PickItem(u32 roll) {
    int i = 0;
    while(i < DROP_COUNT - 1 && roll >= drops[i].weight) roll -= drops[i++].weight;
    return drops[i].item;
}

//Direction of the road from one point of the route to another, false if there is no road between them
static bool Heading(const Vec3& from, const Vec3& to, Vec3& direction) {
    const float x = to.x - from.x;
    const float z = to.z - from.z;
    const float squared = x * x + z * z;
    if(squared < 1.0f || squared > LONGEST_STEP * LONGEST_STEP) return false;
    const float inverse = EGG::Math::FrSqrt(squared);
    direction.x = x * inverse;
    direction.y = 0.0f;
    direction.z = z * inverse;
    return true;
}

//Online drop number "tick" of the race
void ItemRainEvent::DropOnRoute(u32 tick) {
    const KMP::ENPTSection* route = KMP::Manager::sInstance->enptSection;
    const u32 count = route->pointCount;
    if(count < 2) return;

    const u32 hash = Hash(GetRaceSeed() + tick * 0x9e3779b9);
    const ItemId item = PickItem(hash % 100);
    const u32 index = Hash(hash + 1) % count;
    const ENPT& point = *route->holdersArray[index]->raw;
    Vec3 direction;
    if(!Heading(point.position, route->holdersArray[(index + 1) % count]->raw->position, direction)
        && !Heading(route->holdersArray[(index + count - 1) % count]->raw->position, point.position, direction)) return;

    const float side = ROUTE_SIDE * point.width * (static_cast<float>(Hash(hash + 2) & 0xFFFF) / 32768.0f - 1.0f);
    Vec3 position = point.position;
    position.x -= direction.z * side;
    position.y += HEIGHT;
    position.z += direction.x * side;

    if(!Item::Manager::IsThereCapacityForItem(item)) return;
    const u32 owner = Hash(hash + 3) % Racedata::sInstance->racesScenario.playerCount;
#ifdef UGP_ONLINE_TEST
    Dev::Log(Dev::LOG_DROP, tick, item, position);
#endif
    Item::Manager::sInstance->CreateItemDirect(Items::behaviours[item].objId, position, direction, owner);
}

void ItemRainEvent::Update() {
    if(!this->IsActive()) return;
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(raceinfo->raceFrames % INTERVAL != 0) return;

    if(IsOnlineRace(Racedata::sInstance->racesScenario.settings.gamemode)) {
        DropOnRoute(raceinfo->raceFrames / INTERVAL);
        return;
    }

    const ItemId item = PickItem(this->NextRandom(100));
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
