#include <kamek.hpp>
#include <core/egg/Math/Math.hpp>
#include <core/nw4r/g3d/res/ResFile.hpp>
#include <core/egg/mem/ExpHeap.hpp>
#include <core/rvl/OS/OSCache.hpp>
#include <MarioKartWii/3D/Model/ModelDirector.hpp>
#include <MarioKartWii/Archive/ArchiveMgr.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Kart/KartDamage.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Input/ControllerHolder.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <MarioKartWii/Scene/GameScene.hpp>
#include <Unhinged/Items/Behaviours.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <Unhinged/Items/RoadShell.hpp>
#include <Unhinged/Modes.hpp>

#pragma pack() //RACEDATA.hpp leaves the packing at 1 byte: a real console crashes on the shells' floats if not aligned

//Road shells: they neither fly straight nor chase anybody, they run along the route of the CPUs, forwards or, thrown
//with the stick held back, the other way round, knock over who
//is in the way and leave items behind. One leaves bananas, the other mushrooms. They are not objects of the game:
//each is a copy of the model of the green shell, in its own colour, moved by this code.
//Online every console moves its own copy, but all of them from the position and the point of the route that the
//console of the user sends in its RH1 packet: from there on nothing depends on what a console sees, so the items
//fall in the same places everywhere

namespace Unhinged {
namespace Items {

enum Kind { BANANA_SHELL, MUSHROOM_SHELL, KIND_COUNT };

struct KindInfo {
    ItemId leaves;
    u8 drops; //how many
    u16 delay; //frames before the first
    u16 interval; //frames between two
    u8 spread; //of 100: how far from the middle of the road they can fall
    u8 red, green, blue; //of 100: what the green of the shell turns into
};
static const KindInfo KINDS[KIND_COUNT] = {
    //the bananas start far ahead, not to trip who threw the shell; the mushrooms sooner and close together,
    //so that they are for who threw it before anybody else
    { BANANA, 12, 90, 18, 100, 100, 85, 15 },
    { MUSHROOM, 6, 36, 14, 40, 100, 25, 60 },
};

static const int PER_KIND = 3; //on the road at once, a fourth is not thrown
static const float SPEED = 110.0f; //per frame, a little faster than a kart
static const u32 LIFETIME = 10 * 60;
static const float HIT_RADIUS = 170.0f;
static const float SCALE = 1.3f;
static const float LIFT = 40.0f;
static const float DROP_HEIGHT = 120.0f;
static const float STICK_BACK = -0.4f;
static const u8 FLICK_DOWN = 2; //d-pad or flick of the controller, as for a banana
static const u32 IN_A_BULLET = 0x8000000; //bit of Kart::Status::bitfield2
static const int MAX_PLAYERS = 24;

struct Shell {
    Vec3 position;
    Vec3 heading;
    ModelDirector* model;
    u32 age;
    u32 hit; //a bit for each player already knocked over
    u32 seed; //of where its items fall, the same on every console
    u16 target; //point of the route it is going to
    u8 owner;
    u8 dropped;
    bool isOut;
    bool backwards;
};
static Shell shells[KIND_COUNT][PER_KIND];
static Pulsar::Network::PulShellThrow sent[2]; //the last throw of each local player
static u8 seen[MAX_PLAYERS]; //serial of the last throw received from each player

static u16 RaceTag() { return static_cast<u16>(Hash(GetRaceSeed()) >> 16); }

//Which of the two slots of its console a player has
static int SlotOf(u8 playerId) {
    const u8* aids = RKNet::Controller::sInstance->aidsBelongingToPlayerIds;
    int slot = 0;
    for(u8 id = 0; id < playerId; ++id) {
        if(aids[id] == aids[playerId]) ++slot;
    }
    return slot;
}

void WriteShellThrows(Pulsar::Network::PulShellThrow* dest) {
    dest[0] = sent[0];
    dest[1] = sent[1];
}

//A copy of the game's green shell with another colour, nullptr if it cannot be had
static void* Paint(const KindInfo& kind, EGG::ExpHeap* heap) {
    u32 size = 0;
    const u8* file = static_cast<const u8*>(
        ArchiveMgr::sInstance->GetFile(ARCHIVE_HOLDER_COMMON, "koura_green.brres", &size));
    if(file == nullptr || size < 0x40 || size > 0x10000 || heap->getTotalFreeSize() < 512 * 1024) return nullptr;
    u8* copy = new(heap, 0x20) u8[size];
    for(u32 i = 0; i < size; ++i) copy[i] = file[i];

    //The textures in RGB5A3 (format 5): the others are the shine, which has no colour
    for(u32 at = 0; at + 0x40 < size; at += 0x20) {
        const u32* head = reinterpret_cast<const u32*>(copy + at);
        if(head[0] != 0x54455830 || head[8] != 5) continue; //"TEX0"
        const u32 end = at + head[1] <= size ? at + head[1] : size;
        for(u32 i = at + head[4]; i + 1 < end; i += 2) {
            u16& pixel = *reinterpret_cast<u16*>(copy + i);
            const bool opaque = (pixel & 0x8000) != 0;
            const int bits = opaque ? 5 : 4;
            const u32 max = (1 << bits) - 1;
            const u32 r = (pixel >> (2 * bits)) & max;
            const u32 g = (pixel >> bits) & max;
            const u32 b = pixel & max;
            if(g <= r || g <= b) continue;
            pixel = (pixel & (opaque ? 0x8000 : 0x7000)) | ((g * kind.red / 100) << (2 * bits))
                | ((g * kind.green / 100) << bits) | (g * kind.blue / 100);
        }
    }
    OS::DCStoreRange(copy, size);
    return copy;
}

//The game frees everything with the race's heap
static void LoadShells() {
    for(int i = 0; i < 2; ++i) static_cast<volatile u8&>(sent[i].serial) = 0;
    for(int i = 0; i < MAX_PLAYERS; ++i) static_cast<volatile u8&>(seen[i]) = 0;
    for(int kind = 0; kind < KIND_COUNT; ++kind) {
        for(int i = 0; i < PER_KIND; ++i) {
            static_cast<ModelDirector* volatile&>(shells[kind][i].model) = nullptr;
            static_cast<volatile bool&>(shells[kind][i].isOut) = false;
        }
    }
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return;
    const GameScene* scene = GameScene::GetCurrent();
    if(scene == nullptr || scene->structsMem2 == nullptr) return;
    for(int kind = 0; kind < KIND_COUNT; ++kind) {
        void* data = Paint(KINDS[kind], scene->structsMem2);
        if(data == nullptr) continue;
        nw4r::g3d::ResFile brres;
        brres.data = static_cast<nw4r::g3d::ResFileData*>(data);
        ModelDirector::BindBRRESImpl(brres, "koura_green.brres", *static_cast<const nw4r::g3d::ResFile*>(nullptr), 0);
        for(int i = 0; i < PER_KIND; ++i) {
            ModelDirector* model = new ModelDirector(0, 0);
            model->LoadNoAnm("koura_green", brres, nullptr);
            model->ToggleVisible(false);
            shells[kind][i].model = model;
        }
    }
}
static RaceLoadHook loadShells(LoadShells);

static u32 NextPoint(const KMP::ENPTSection& route, u32 index) {
    const u32 count = route.pointCount;
    if(route.holdersArray[index]->nextCount != 0) {
        const u32 next = route.holdersArray[index]->nextLinks[0];
        if(next < count) return next;
    }
    return (index + 1) % count;
}

static u32 PreviousPoint(const KMP::ENPTSection& route, u32 index) {
    const u32 count = route.pointCount;
    if(route.holdersArray[index]->prevCount != 0) {
        const u32 previous = route.holdersArray[index]->prevLinks[0];
        if(previous < count) return previous;
    }
    return (index + count - 1) % count;
}

static u32 FollowingPoint(const KMP::ENPTSection& route, u32 index, bool backwards) {
    return backwards ? PreviousPoint(route, index) : NextPoint(route, index);
}

//Holding back while using it, with the stick, the d-pad or the controller
static bool IsThrownBack(u8 playerId) {
    if(Kart::Manager::sInstance->players[playerId]->pointers.kartStatus->stickY < STICK_BACK) return true;
    const Input::RealControllerHolder* holder = Raceinfo::sInstance->players[playerId]->realControllerHolder;
    return holder != nullptr && holder->inputStates[0].motionControlFlick == FLICK_DOWN;
}

//Puts a shell on the road. The same arguments give the same run on every console
static bool Start(Kind kind, u8 owner, const Vec3& position, u16 target, u8 serial, bool backwards) {
    Shell* shell = nullptr;
    for(int i = 0; i < PER_KIND && shell == nullptr; ++i) {
        if(!shells[kind][i].isOut && shells[kind][i].model != nullptr) shell = &shells[kind][i];
    }
    if(shell == nullptr) return false;

    shell->position = position;
    shell->heading.x = 0.0f;
    shell->heading.y = 0.0f;
    shell->heading.z = 1.0f;
    shell->target = target;
    shell->owner = owner;
    shell->age = 0;
    shell->hit = 1 << owner;
    shell->seed = Hash((owner << 16) | (kind << 8) | serial) + GetRaceSeed();
    shell->dropped = 0;
    shell->isOut = true;
    shell->backwards = backwards;
    shell->model->ToggleVisible(true);
    return true;
}

//By a user of this console: starts from the kart, towards the first point of the route ahead of it
static void Throw(Kind kind, u8 owner) {
    const KMP::ENPTSection* route = KMP::Manager::sInstance->enptSection;
    if(route == nullptr || route->pointCount < 2) return;

    const Kart::Player& kart = *Kart::Manager::sInstance->players[owner];
    const Mtx34& mtx = kart.GetMtx();
    const Vec3 start = Item::Manager::sInstance->players[owner].GetPosition();
    u32 nearest = 0;
    float best = 0.0f;
    for(u32 i = 0; i < route->pointCount; ++i) {
        const Vec3& point = route->holdersArray[i]->raw->position;
        const float x = point.x - start.x;
        const float y = point.y - start.y;
        const float z = point.z - start.z;
        const float distance = x * x + y * y + z * z;
        if(i == 0 || distance < best) {
            nearest = i;
            best = distance;
        }
    }
    const Vec3& closest = route->holdersArray[nearest]->raw->position;
    const bool backwards = Raceinfo::sInstance->players[owner]->realControllerHolder != nullptr && IsThrownBack(owner);
    const bool isBehind = (closest.x - start.x) * mtx.mtx[0][2] + (closest.z - start.z) * mtx.mtx[2][2] < 0.0f;
    if(isBehind != backwards) nearest = FollowingPoint(*route, nearest, backwards); //on the wrong side of the kart

    const bool online = IsOnlineRace(Racedata::sInstance->racesScenario.settings.gamemode);
    const int slot = online ? SlotOf(owner) : 0;
    if(slot >= 2) return;
    u8 serial = sent[slot].serial + 1;
    if(serial == 0) serial = 1;
    if(!Start(kind, owner, start, nearest, serial, backwards) || !online) return;

    Pulsar::Network::PulShellThrow& message = sent[slot];
    message.race = RaceTag();
    message.kind = kind;
    message.target = nearest;
    message.backwards = backwards;
    message.x = start.x;
    message.y = start.y;
    message.z = start.z;
    message.serial = serial;
}

//The shells thrown on the other consoles
static void Receive(const KMP::ENPTSection& route) {
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    if(!IsOnlineRace(scenario.settings.gamemode)) return;
    const RKNet::Controller* controller = RKNet::Controller::sInstance;
    for(u8 id = 0; id < scenario.playerCount && id < 12; ++id) {
        if(!Item::Manager::sInstance->players[id].isRemote) continue;
        const u8 aid = controller->aidsBelongingToPlayerIds[id];
        const int slot = SlotOf(id);
        if(aid >= 12 || slot >= 2) continue;
        const RKNet::PacketHolder<Pulsar::Network::PulRH1>* holder =
            controller->GetReceivedPacketHolder<Pulsar::Network::PulRH1>(aid);
        if(holder->packetSize != sizeof(Pulsar::Network::PulRH1)) continue;
        const Pulsar::Network::PulShellThrow& message = holder->packet->shells[slot];
        if(message.serial == 0 || message.serial == seen[id] || message.race != RaceTag()
            || message.kind >= KIND_COUNT || message.target >= route.pointCount) continue;
        seen[id] = message.serial;
        Vec3 position;
        position.x = message.x;
        position.y = message.y;
        position.z = message.z;
        Start(static_cast<Kind>(message.kind), id, position, message.target, message.serial, message.backwards != 0);
    }
}

static void Move(Shell& shell, const KMP::ENPTSection& route) {
    float step = SPEED;
    for(int i = 0; i < 4 && step > 0.0f; ++i) { //it can pass more than one point in a frame
        const Vec3& point = route.holdersArray[shell.target]->raw->position;
        const float x = point.x - shell.position.x;
        const float y = point.y - shell.position.y;
        const float z = point.z - shell.position.z;
        const float squared = x * x + y * y + z * z;
        if(squared <= step * step) {
            shell.position = point;
            shell.target = FollowingPoint(route, shell.target, shell.backwards);
            if(squared > 1.0f) step -= 1.0f / EGG::Math::FrSqrt(squared);
            continue;
        }
        const float inverse = EGG::Math::FrSqrt(squared);
        shell.heading.x = x * inverse;
        shell.heading.y = 0.0f;
        shell.heading.z = z * inverse;
        shell.position.x += x * inverse * step;
        shell.position.y += y * inverse * step;
        shell.position.z += z * inverse * step;
        step = 0.0f;
    }
}

static void Hit(Shell& shell) {
    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    for(u32 id = 0; id < playerCount && id < MAX_PLAYERS; ++id) {
        if((shell.hit & (1 << id)) != 0) continue;
        const Item::Player& player = Item::Manager::sInstance->players[id];
        if(player.isRemote) continue; //its own console decides
        const Vec3& kart = Item::Manager::sInstance->players[id].GetPosition();
        const float x = kart.x - shell.position.x;
        const float y = kart.y - shell.position.y;
        const float z = kart.z - shell.position.z;
        if(x * x + y * y + z * z > HIT_RADIUS * HIT_RADIUS) continue;
        shell.hit |= 1 << id;
        const Kart::Pointers& pointers = Kart::Manager::sInstance->players[id]->pointers;
        if(pointers.kartMovement->starTimer > 0 || pointers.kartMovement->megaTimer > 0
            || (pointers.kartStatus->bitfield2 & IN_A_BULLET) != 0) continue;
        DamageType applied;
        //through the vtable, so the bubble shield and the Boo still protect
        pointers.kartDamage->SetDamage(KNOCKBACK_SHELL_FIB, 0, false, &applied, shell.owner, 0);
    }
}

static void Leave(Shell& shell, const KindInfo& kind, const KMP::ENPTSection& route) {
    if(shell.dropped >= kind.drops || shell.age < kind.delay || (shell.age - kind.delay) % kind.interval != 0) return;
    const u32 drop = shell.dropped++;
    if(!Item::Manager::IsThereCapacityForItem(kind.leaves)) return;
    //the width of the route says how far the CPUs can stray, kept within what is road nearly everywhere
    float half = route.holdersArray[shell.target]->raw->width * 50.0f;
    if(half < 200.0f) half = 200.0f;
    else if(half > 650.0f) half = 650.0f;
    const u32 random = Hash(shell.seed + drop * 0x9e3779b9);
    const float aside = half * kind.spread / 100.0f * (static_cast<int>(random & 0xFF) - 128) / 128.0f;
    const float ahead = (static_cast<int>((random >> 8) & 0xFF) - 128) * 3.0f;
    Vec3 position = shell.position;
    position.x += shell.heading.x * ahead - shell.heading.z * aside;
    position.z += shell.heading.z * ahead + shell.heading.x * aside;
    position.y += DROP_HEIGHT;
    Item::Manager::sInstance->CreateItemDirect(behaviours[kind.leaves].objId, position, shell.heading, shell.owner);
}

static void Draw(Shell& shell) {
    const float angle = shell.age * 0.4f; //spins as it goes
    const float sin = EGG::Math::Sin(angle);
    const float cos = EGG::Math::Cos(angle);
    Mtx34 mtx;
    mtx.mtx[0][0] = cos;  mtx.mtx[0][1] = 0.0f; mtx.mtx[0][2] = sin;  mtx.mtx[0][3] = shell.position.x;
    mtx.mtx[1][0] = 0.0f; mtx.mtx[1][1] = 1.0f; mtx.mtx[1][2] = 0.0f; mtx.mtx[1][3] = shell.position.y + LIFT;
    mtx.mtx[2][0] = -sin; mtx.mtx[2][1] = 0.0f; mtx.mtx[2][2] = cos;  mtx.mtx[2][3] = shell.position.z;
    for(int i = 0; i < 2; ++i) {
        if(shell.model->scnMdlEx[i] != nullptr && shell.model->scnMdlEx[i]->scnObj != nullptr) {
            shell.model->scnMdlEx[i]->scnObj->SetMtx(nw4r::g3d::ScnObj::MTX_LOCAL, &mtx);
        }
    }
    shell.model->SetScale(SCALE);
}

static void UpdateShells() {
    if(Item::Manager::sInstance == nullptr || Kart::Manager::sInstance == nullptr) return;
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return;
    const KMP::ENPTSection* route = KMP::Manager::sInstance->enptSection;
    if(route == nullptr || route->pointCount < 2) return;
    Receive(*route);
    for(int kind = 0; kind < KIND_COUNT; ++kind) {
        for(int i = 0; i < PER_KIND; ++i) {
            Shell& shell = shells[kind][i];
            if(!shell.isOut) continue;
            if(++shell.age > LIFETIME) {
                shell.isOut = false;
                shell.model->ToggleVisible(false);
                continue;
            }
            Move(shell, *KMP::Manager::sInstance->enptSection);
            Hit(shell);
            Leave(shell, KINDS[kind], *KMP::Manager::sInstance->enptSection);
            Draw(shell);
        }
    }
}
static RaceFrameHook updateShells(UpdateShells);

class RoadShell : public NewItem {
public:
    RoadShell(u8 id, const char* iconPane, Category category, bool notFirst, Kind kind) :
        NewItem(id, iconPane, category, 2, notFirst), kind(kind) {}

    void OnUse(Item::Player& player) const override {
        player.inventory.RemoveItems(1);
        //the shell of another console starts when its packet says from where
        if(player.isRemote) return;
        if(player.id < MAX_PLAYERS && Kart::Manager::sInstance != nullptr) Throw(this->kind, player.id);
    }
private:
    const Kind kind;
};
//the first icon takes the place of the third feather's, the second is added by tools/make_pack.py
static RoadShell bananaShell(24, "feather_3", CAT_LIGHT_ATTACK, false, BANANA_SHELL);
static RoadShell mushroomShell(25, "shell_mush", CAT_LIGHT_SPEED, true, MUSHROOM_SHELL);

}//namespace Items
}//namespace Unhinged
