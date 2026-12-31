#include <kamek.hpp>
#include <MarioKartWii/3D/Model/ModelDirector.hpp>
#include <MarioKartWii/3D/Model/ShadowModelDirector.hpp>
#include <MarioKartWii/Driver/DriverController.hpp>
#include <MarioKartWii/Effect/PlayerEffects.hpp>
#include <MarioKartWii/Item/Obj/ItemObj.hpp>
#include <MarioKartWii/Kart/KartCollision.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Objects/KartObject.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRace2DMap.hpp>
#include <MarioKartWii/UI/Ctrl/CtrlRace/CtrlRaceBalloon.hpp>
#include <Unhinged/Items/Boo.hpp>

//What a player turned into a ghost by the Boo looks like, and what goes through it. Who plays on this screen
//sees their kart half transparent, like a time trial ghost; for everyone else it is not there at all.
//The way to draw a kart as a ghost and the places where collisions are skipped come from mkw-item-expansion
//as of its commit 120b134, Copyright (c) 2022-2023 mkwcat, MIT licence: see MKW-ITEM-EXPANSION-LICENSE

extern "C" void CtrlRace2DMapCharacter_calcSelf(CtrlRace2DMapCharacter* character);
extern "C" void CtrlRaceNameBalloon_BaseDraw(CtrlRaceNameBalloon* balloon, u32 curZIdx);

namespace Unhinged {
namespace Items {

static const u32 AS_A_GHOST = 1; //draw options of the see-through karts
static const u32 NO_OBJECTS = 0x2000000; //bit of Kart::Status::bitfield2
static const int MAX_PLAYERS = 24;

enum Look { LOOK_NORMAL, LOOK_SEE_THROUGH, LOOK_GONE };

static u8 looks[MAX_PLAYERS];
static u32 kartOptions[MAX_PLAYERS]; //draw options before the change
static u32 driverOptions[MAX_PLAYERS];
static bool hidOnMap[MAX_PLAYERS];
static u32 partOptions; //given to SetPart

//volatile: see BubbleShield.cpp
static void ResetLooks() {
    for(int i = 0; i < MAX_PLAYERS; ++i) {
        static_cast<volatile u8&>(looks[i]) = LOOK_NORMAL;
        static_cast<volatile bool&>(hidOnMap[i]) = false;
    }
}
static RaceLoadHook resetLooks(ResetLooks);

static bool IsGhost(u8 playerId) { return GhostFramesLeft(playerId) > 0; }

bool IsGhostHidden(u8 playerId) {
    return playerId < MAX_PLAYERS && looks[playerId] == LOOK_GONE;
}

//Replaces the game's choice of drawing the driver
static void SetKartModelDraw(Kart::ModelsVisibility& visibility, ModelDirector& model) {
    model.EnableDraw(visibility.areModelsVisible && !IsGhostHidden(visibility.GetPlayerIdx()));
}
kmWritePointer(0x808b5030, SetKartModelDraw);

//Replaces the same choice for the parts of the kart (body, wheels...), which the game makes on its own
static void UpdatePartDraw(Kart::Part& part) {
    if(!part.isModelLoaded) return;
    const bool draw = part.GetModelsVisibility().areModelsVisible && !IsGhostHidden(part.GetPlayerIdx());
    part.model->EnableDraw(draw);
    if(part.secondModel != nullptr) part.secondModel->EnableDraw(draw);
}
kmBranch(0x80592e5c, UpdatePartDraw);

static void SetPart(Kart::Part& part) {
    if(part.isModelLoaded) part.UpdateModelDrawPriority(partOptions);
}

static void SetOptions(Kart::Pointers& pointers, u32 kart, u32 driver) {
    partOptions = kart;
    pointers.kartBody->CallFuncOnAllParts(SetPart);
    DriverController& controller = *pointers.driverController;
    for(u32 i = 0; i < controller.mdlDirectorsCount && i < 6; ++i) {
        if(controller.mdlDirectors[i] != nullptr) controller.mdlDirectors[i]->UpdateDrawPriority(driver);
    }
}

static void UpdateLooks() {
    const Kart::Manager* manager = Kart::Manager::sInstance;
    if(manager == nullptr) return;
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    for(u32 id = 0; id < scenario.playerCount && id < MAX_PLAYERS; ++id) {
        Kart::Pointers& pointers = manager->players[id]->pointers;
        u8 look = LOOK_NORMAL;
        if(IsGhost(id)) look = scenario.players[id].playerType == PLAYER_REAL_LOCAL ? LOOK_SEE_THROUGH : LOOK_GONE;

        const u8 old = looks[id];
        if(look != old) {
            looks[id] = look;
            if(look == LOOK_SEE_THROUGH) {
                kartOptions[id] = pointers.kartBody->model->scnObjDrawOptionsIdx;
                driverOptions[id] = pointers.driverController->mdlDirectors[0]->scnObjDrawOptionsIdx;
                SetOptions(pointers, AS_A_GHOST, AS_A_GHOST);
            }
            else if(old == LOOK_SEE_THROUGH) SetOptions(pointers, kartOptions[id], driverOptions[id]);
            pointers.kartModelsVisibility->UpdateModelsVisibility();
        }
        //The game turns the shadow back on by itself
        if(pointers.kartShadow != nullptr && (look != LOOK_NORMAL || old != LOOK_NORMAL)) {
            pointers.kartShadow->EnableDraw(look == LOOK_NORMAL);
        }
    }
}
static RaceFrameHook updateLooks(UpdateLooks);

//The game draws see-through karts only when there are ghosts to race against: here in every race but battles
asmFunc DrawGhostPass() {
    ASM(
    nofralloc;
    lwz r3, 0x30 (r3);
    lwz r0, 0xB70 (r5);
    cmpwi r0, 0xB;
    beqlr;
    cmpwi r0, 0xC;
    beqlr;
    ori r4, r4, 0x1;
    blr;
    )
}
kmCall(0x805b15d8, DrawGhostPass);

//Neither name over the kart nor icon on the map for who cannot be seen
static void DrawNameBalloon(CtrlRaceNameBalloon* balloon, u32 curZIdx) {
    if(balloon->nameSlotId < MAX_PLAYERS && IsGhostHidden(balloon->nameSlotId)) return;
    CtrlRaceNameBalloon_BaseDraw(balloon, curZIdx);
}
kmWritePointer(0x808d3e6c, DrawNameBalloon);

static void UpdateMapIcon(CtrlRace2DMapCharacter* character) {
    CtrlRace2DMapCharacter_calcSelf(character);
    const u8 id = character->playerId;
    if(id >= MAX_PLAYERS) return;
    if(IsGhostHidden(id)) {
        character->isHidden = true;
        hidOnMap[id] = true;
    }
    else if(hidOnMap[id]) {
        character->isHidden = false;
        hidOnMap[id] = false;
    }
}
kmWritePointer(0x808d38b8, UpdateMapIcon);

static void UpdateSmoke(Effects::Player* effects) {
    if(IsGhost(effects->kartPlayer->GetPlayerIdx())) effects->KillEffects(true);
    else effects->UpdateGasSmokeEffects();
}
kmCall(0x80695c18, UpdateSmoke);

//Karts go through each other: the other hook of this call is in OnlineTT.cpp
bool IsEitherGhost(u8 first, u8 second) { return IsGhost(first) || IsGhost(second); }

//Items on the road or flying: seen from the kart and from the item
static void CheckItems(Kart::Collision& collision) {
    if(!IsGhost(collision.GetPlayerIdx())) collision.CheckItemCollision();
}
kmCall(0x80596e08, CheckItems);

static bool CheckItemAgainstKart(Item::Obj& obj, Kart::Player* kart, u32 r5) {
    if(IsGhost(kart->GetPlayerIdx())) return false;
    return obj.CheckKartCollision(kart, r5);
}
kmCall(0x80799cf8, CheckItemAgainstKart);
kmCall(0x80795464, CheckItemAgainstKart);

//The objects of the track (Goombas, cows and so on)
static void CheckObjects(Kart::Collision& collision) {
    const u8 id = collision.GetPlayerIdx();
    if(!IsGhost(id)) {
        collision.CheckObjectCollision();
        return;
    }
    Kart::Player& player = *Kart::Manager::sInstance->players[id];
    u32& status = player.pointers.kartStatus->bitfield2;
    const u32 saved = status;
    status |= NO_OBJECTS;
    collision.CheckObjectCollision();
    status = saved;
    player.pointers.kartObject->Update(player.GetMtx(), player.GetSpeed());
}
kmCall(0x80596dfc, CheckObjects);

static void ApplyPow(Kart::Movement& movement) {
    if(!IsGhost(movement.GetPlayerIdx())) movement.calcPow();
}
kmCall(0x805795d8, ApplyPow);

}//namespace Items
}//namespace Unhinged
