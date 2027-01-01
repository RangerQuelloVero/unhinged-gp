#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <core/egg/Math/Math.hpp>
#include <Unhinged/Events/ItemRainEvent.hpp>
#include <Unhinged/Rules.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Items/Behaviours.hpp>
#include <Unhinged/Items/BubbleShield.hpp>
#include <Unhinged/Dev/DevMode.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>

//Item rain: items keep falling on the road. Some are good to drive into, some are not.
//Offline they fall ahead of the racers. Online each kart is in a slightly different place on each console, so the
//items fall on points of the track's route picked from the race seed and timer alone: the same for everyone.
//What is then removed from the road is not sent to the others, so after a while the consoles can differ
#include <Unhinged/Modes.hpp>

namespace Unhinged {
namespace Events {

static const u32 INTERVAL = 4; //frames between two items
static const u32 ROOM_LEFT = 3; //objects of a kind still free under which the oldest of the rain goes away
static const u32 TRACKED = 128;
static const u32 CLOUD_EVERY = 360; //frames between two thunder clouds: they cannot lie on the road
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
//Those the game cannot leave on the road are handled in Items/DroppedItems.cpp
static const Drop drops[] = {
    { BANANA, 20 },
    { ITEM_NONE, 4 }, //a bubble shield, which is not an object of the game
    { MUSHROOM, 18 },
    { FAKE_ITEM_BOX, 10 },
    { BOBOMB, 8 },
    { STAR, 8 },
    { GREEN_SHELL, 8 },
    { RED_SHELL, 5 },
    { MEGA_MUSHROOM, 6 },
    { GOLDEN_MUSHROOM, 6 },
    { BULLET_BILL, 3 },
    { BLOOPER, 2 },
    { POW_BLOCK, 1 },
    { LIGHTNING, 1 },
};
static const int DROP_COUNT = sizeof(drops) / sizeof(drops[0]);

class ItemRainEvent : public Event {
public:
    ItemRainEvent() : Event(LIGHT), seed(0) {}
    const char* GetName() const override { return "Pioggia oggetti"; }
    void Update();
    const char* GetIconPane() const override { return "crown"; }
protected:
private:
    static bool PickItem(u32 roll, ItemId& item);
    static void DropOnRoute(u32 tick);
    u32 NextRandom(u32 limit) {
        this->seed = this->seed * 1664525 + 1013904223;
        return (this->seed >> 16) % limit;
    }
    u32 seed;
};
static ItemRainEvent itemRain;

bool IsItemRainInRace() { return Mgr::IsInRace(itemRain); }

//The objects the rain has made, oldest first once the list has gone round. The game reuses them, so one is
//still ours only if it has been on the road since we made it
struct Fallen {
    Item::Obj* obj;
    u32 frame;
    ItemObjId objId;
};
static Fallen fallen[TRACKED];
static u32 nextFallen;

static void ForgetFallen() { for(u32 i = 0; i < TRACKED; ++i) static_cast<Item::Obj* volatile&>(fallen[i].obj) = nullptr; }
static RaceLoadHook forgetFallen(ForgetFallen);

//Without this the road fills up with what nobody has touched and the rain stops
static void MakeRoom(ItemObjId objId) {
    Item::ObjHolder& holder = Item::Manager::sInstance->itemObjHolders[objId];
    if(holder.bodyCount + ROOM_LEFT < holder.capacity2) return;
    const u32 now = Raceinfo::sInstance->raceFrames;
    for(u32 i = 0; i < TRACKED; ++i) {
        Fallen& old = fallen[(nextFallen + i) % TRACKED];
        if(old.obj == nullptr || old.objId != objId) continue;
        Item::Obj* obj = old.obj;
        old.obj = nullptr;
        for(u32 j = 0; j < holder.bodyCount; ++j) {
            if(holder.itemObj[j] == obj && obj->duration + 2 >= now - old.frame) {
                obj->DisappearDueToExcess(false);
                return;
            }
        }
    }
}

//ground is the height of the road under it, which only the bubbles need
static void Fall(ItemId item, const Vec3& position, const Vec3& direction, u32 owner, float ground) {
    if(item == ITEM_NONE) {
        Items::DropBubble(position, ground);
        return;
    }
    const ItemObjId objId = Items::behaviours[item].objId;
    MakeRoom(objId);
    if(!Item::Manager::IsThereCapacityForItem(item)) return;
    Item::Manager::sInstance->CreateItemDirect(objId, position, direction, owner);

    const Item::ObjHolder& holder = Item::Manager::sInstance->itemObjHolders[objId];
    for(u32 i = 0; i < holder.bodyCount; ++i) {
        if(holder.itemObj[i]->duration != 0) continue;
        Fallen& entry = fallen[nextFallen++ % TRACKED];
        entry.obj = holder.itemObj[i];
        entry.frame = Raceinfo::sInstance->raceFrames;
        entry.objId = objId;
        break;
    }
}

//False if the filters leave nothing to rain. ITEM_NONE in the list is the bubble shield
static const u32 BUBBLE_ID = 22;
static bool IsRained(const Drop& drop) {
    return Rules::IsItemAllowed(drop.item == ITEM_NONE ? BUBBLE_ID : drop.item);
}

bool ItemRainEvent::PickItem(u32 roll, ItemId& item) {
    u32 total = 0;
    for(int i = 0; i < DROP_COUNT; ++i) if(IsRained(drops[i])) total += drops[i].weight;
    if(total == 0) return false;
    roll %= total;
    for(int i = 0; i < DROP_COUNT; ++i) {
        if(!IsRained(drops[i])) continue;
        item = drops[i].item;
        if(roll < drops[i].weight) break;
        roll -= drops[i].weight;
    }
    return true;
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
    ItemId item;
    if(!PickItem(hash % 100, item)) return;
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

    const u32 owner = Hash(hash + 3) % Racedata::sInstance->racesScenario.playerCount;
#ifdef UGP_ONLINE_TEST
    Dev::Log(Dev::LOG_DROP, tick, item, position);
#endif
    Fall(item, position, direction, owner, point.position.y);
}

//A thunder cloud over a racer picked from the race seed, started by the console that owns them
static void SendCloud(u32 frame) {
    const u32 playerId = Hash(GetRaceSeed() + 0xc10d + frame) % Racedata::sInstance->racesScenario.playerCount;
    Item::Player& player = Item::Manager::sInstance->players[playerId];
    if(player.isRemote || !Rules::IsItemAllowed(THUNDER_CLOUD) || !Item::Manager::IsThereCapacityForItem(THUNDER_CLOUD)) return;
    ++player.inventory.currentItemCount; //the use takes it away again
    player.UseTC();
}

void ItemRainEvent::Update() {
    if(!this->IsActive()) return;
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(raceinfo->raceFrames % CLOUD_EVERY == 0) SendCloud(raceinfo->raceFrames);
    if(raceinfo->raceFrames % INTERVAL != 0) return;

    if(IsOnlineRace(Racedata::sInstance->racesScenario.settings.gamemode)) {
        DropOnRoute(raceinfo->raceFrames / INTERVAL);
        return;
    }

    ItemId item;
    if(!PickItem(this->NextRandom(100), item)) return;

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
    Fall(item, position, direction, playerId, position.y - HEIGHT);
}

static void UpdateItemRain() { itemRain.Update(); }
static RaceFrameHook itemRainFrame(UpdateItemRain);

}//namespace Events
}//namespace Unhinged
