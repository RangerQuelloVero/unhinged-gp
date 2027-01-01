#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/UI/Ctrl/UIControl.hpp>
#include <MarioKartWii/UI/Page/RaceHUD/RaceHUD.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Events/CometRainEvent.hpp>
#include <Unhinged/Events/TornadoEvent.hpp>
#include <Unhinged/Events/BlizzardEvent.hpp>

//Fog event: the road can barely be seen, the HUD disappears and the minimap only shows the local players.
//The game's addresses are PAL, the names are in GameSource/symbols.txt

//Layout of the game's fog objects
struct GameFog {
    u8 unknown_0x0[4];
    u8 color[4];
    float start; //0x8
    float end; //0xc
    float nearz;
    float farz;
    u32 type; //0x18
};
struct GameFogMgr {
    u8 unknown_0x0[0xc];
    GameFog** fogs;
};
struct TrackFog {
    u8 unknown_0x0[0x14];
    u16 enabled;
};
struct FogManager {
    void* vtable;
    GameFogMgr* manager;
    TrackFog** trackFogs; //one per screen
};

extern "C" {
    void FogApply(FogManager* self, u32 screen);
    void GXSetFog(u32 type, const u8* color, float start, float end, float nearz, float farz);
    void LoadFog(u32 index);
    void GetFogIndex();
    void DrawShadows1();
    void DrawShadows2();
    void HUDDrawContinue();
    //Return the class name, used to tell the HUD elements apart
    void MapName();
    void MapObjectName();
    void MapCharacterName();
    extern struct { u32 flags; u32 index; } G3DFogState; //last fog loaded
}

//Read by the assembly hooks
static u8 eventFogOn;
static u8 eventHUDHidden;
static u8 eventShadowsHidden;

namespace Unhinged {
namespace Events {
class FogEvent : public Event {
public:
    FogEvent() : Event(EXTREME) {}
    const char* GetName() const override { return "Nebbia"; }
    const char* GetIconPane() const override { return "chara"; }
};
static FogEvent fogEvent;
extern const UIControl* eventIconControl;
}//namespace Events
}//namespace Unhinged

//Distances from the camera
static const float FOG_FAR_START = 20000.0f;
static const float FOG_FAR_END = 60000.0f;
static const float FOG_START = 0.0f;
static const float FOG_END = 2300.0f; //about a metre more than 2200 (100 units)
static const float RED_START = 2000.0f;
static const float RED_END = 90000.0f;
static const float RED_FAR_END = 2000000.0f;
static const float GREY_START = 1500.0f; //light haze, the sky is all grey
static const float GREY_END = 45000.0f;
static const float SNOW_START = 500.0f; //white all around, the road ahead still readable
static const float SNOW_END = 20000.0f;

static GameFog* currentFog;

//Called once per screen, before the race is drawn
static void ApplyEventFog(FogManager* self, u32 screen) {
    const float strength = Unhinged::Events::fogEvent.GetStrength();
    const float sky = Unhinged::Events::GetRedSkyStrength(); //comet rain, never together with the fog
    const float storm = Unhinged::Events::GetTornadoStrength(); //never together with the other two
    const float snow = Unhinged::Events::GetBlizzardStrength(); //never together with the other three
    eventFogOn = strength > 0.0f || sky > 0.0f || storm > 0.0f || snow > 0.0f;
    eventHUDHidden = Unhinged::Events::fogEvent.IsActive();
    eventShadowsHidden = strength > 0.5f; //shadows have no fog either

    if(!eventFogOn) {
        FogApply(self, screen);
        return;
    }

    //Force the fog on, so the game also fills in the distances of the camera
    TrackFog* trackFog = self->trackFogs[screen];
    const u16 wasEnabled = trackFog->enabled;
    trackFog->enabled = 1;
    FogApply(self, screen);
    trackFog->enabled = wasEnabled;

    if(snow > 0.0f && strength <= 0.0f) {
        const float left = (1.0f - snow) * (1.0f - snow) * (1.0f - snow);
        GameFog* white = self->manager->fogs[0];
        currentFog = white;
        white->type = 2; //linear
        white->start = SNOW_START + (FOG_FAR_START - SNOW_START) * left;
        white->end = SNOW_END + (RED_FAR_END - SNOW_END) * left;
        white->color[0] = 0xD4;
        white->color[1] = 0xDE;
        white->color[2] = 0xEA;
        white->color[3] = 0xFF;
        return;
    }

    //Most of the change happens far away, so slow down as the fog gets closer
    const bool grey = strength <= 0.0f && sky <= 0.0f;
    const bool red = strength <= 0.0f && !grey;
    const float inverse = 1.0f - (grey ? storm : red ? sky : strength);
    const float distance = inverse * inverse * inverse;

    GameFog* fog = self->manager->fogs[0];
    currentFog = fog;
    fog->type = 2; //linear
    if(grey) {
        fog->start = GREY_START + (FOG_FAR_START - GREY_START) * distance;
        fog->end = GREY_END + (RED_FAR_END - GREY_END) * distance;
        fog->color[0] = 0x78;
        fog->color[1] = 0x7E;
        fog->color[2] = 0x86;
    }
    else if(red) {
        //Thin and very long: the sky turns red while the road nearby keeps its colours
        fog->start = RED_START + (FOG_FAR_START - RED_START) * distance;
        fog->end = RED_END + (RED_FAR_END - RED_END) * distance;
        fog->color[0] = 0xC0;
        fog->color[1] = 0x20;
        fog->color[2] = 0x10;
    }
    else {
        fog->start = FOG_START + (FOG_FAR_START - FOG_START) * distance;
        fog->end = FOG_END + (FOG_FAR_END - FOG_END) * distance;
        fog->color[0] = 0xC8;
        fog->color[1] = 0xCC;
        fog->color[2] = 0xD2;
    }
    fog->color[3] = 0xFF;
}
kmCall(0x805B1D04, ApplyEventFog);

//The game draws particles without fog, so they would be visible from far away.
//Those that add their colour to the background have to fade to black instead, or they would glow
extern "C" void SetParticleFog(u32 additive) {
    u8 black[4] = {0, 0, 0, 0};
    const GameFog* fog = currentFog;
    GXSetFog(fog->type, additive ? black : fog->color, fog->start, fog->end, fog->nearz, fog->farz);
}

//For what the mod draws itself, which would otherwise show from any distance
namespace Unhinged {
namespace Events {
void SetDrawingFog() {
    if(eventFogOn) SetParticleFog(0);
}
}//namespace Events
}//namespace Unhinged

//Same, for the materials of the models (item boxes...). Arguments come from nw4r::g3d::detail::LoadMaterial
extern "C" void SetMaterialFog(u8** material, u8** replacement) {
    //Display list with the blending settings
    const u8* pixel = replacement != nullptr ? replacement[4] : static_cast<u8*>(nullptr);
    if(pixel == nullptr) {
        const u32 offset = *reinterpret_cast<u32*>(*material + 0x3C);
        if(offset != 0) pixel = *material + offset;
    }

    //Blending enabled with destination factor GX_BL_ONE
    if(pixel != nullptr && (pixel[19] & 1) && (pixel[19] >> 5) == 1) {
        SetParticleFog(1);
        G3DFogState.index = 0xFFFFFFFE; //forces the next material to load its own fog
        return;
    }
    LoadFog(0);
}

static bool IsLocalPlayer(u32 playerId) {
    const RacedataSettings& settings = Racedata::sInstance->racesScenario.settings;
    for(int i = 0; i < 4; ++i) if(settings.hudPlayerIds[i] == playerId) return true;
    return false;
}

//Only used while the HUD is hidden
extern "C" u32 IsControlVisible(const UIControl* control) {
    if(control == Unhinged::Events::eventIconControl) return true;
    //Other pages (pause, results...) are left alone
    if(control->parentGroup == nullptr || control->parentGroup->parentPage != Pages::RaceHUD::sInstance) return true;

    const void* getClassName = (*reinterpret_cast<const void* const* const*>(control))[11];
    if(getClassName == reinterpret_cast<const void*>(&MapName)) return true;
    if(getClassName == reinterpret_cast<const void*>(&MapObjectName)) return true;
    if(getClassName == reinterpret_cast<const void*>(&MapCharacterName)) {
        return IsLocalPlayer(reinterpret_cast<const u8*>(control)[0x1B4]); //player of the minimap icon
    }
    return false;
}

//Makes every material use the fog, even those that normally ignore it (like the sky)
static asmFunc EventFogIndex() {
        nofralloc;
        lis r12, eventFogOn@ha;
        lbz r12, eventFogOn@l(r12);
        cmpwi r12, 0;
        beq+ original;
        li r3, 0;
        blr;
    original:
        b GetFogIndex;
}
kmCall(0x80064B9C, EventFogIndex);

//r28 = material, r30 = replacement data
static asmFunc EventMaterialFog() {
        nofralloc;
        lis r12, eventFogOn@ha;
        lbz r12, eventFogOn@l(r12);
        cmpwi r12, 0;
        beq+ original;
        mr r3, r28;
        mr r4, r30;
        b SetMaterialFog;
    original:
        b LoadFog;
}
kmCall(0x80064BA0, EventMaterialFog);

static asmFunc EventShadows1() {
        nofralloc;
        lis r12, eventShadowsHidden@ha;
        lbz r12, eventShadowsHidden@l(r12);
        cmpwi r12, 0;
        bnelr-;
        b DrawShadows1;
}
kmBranch(0x805B3A74, EventShadows1);

static asmFunc EventShadows2() {
        nofralloc;
        lis r12, eventShadowsHidden@ha;
        lbz r12, eventShadowsHidden@l(r12);
        cmpwi r12, 0;
        bnelr-;
        b DrawShadows2;
}
kmBranch(0x805B3A80, EventShadows2);

//Hides the lens flare (r0 is in use)
static asmFunc EventLensFlare() {
        nofralloc;
        lbz r22, 0x18(r3); //original instruction
        lis r12, eventFogOn@ha;
        lbz r12, eventFogOn@l(r12);
        cmpwi r12, 0;
        beqlr+;
        li r22, 0;
        blr;
}
kmCall(0x8054F444, EventLensFlare);

//Replaces the fog of a particle emitter (r30 = its draw settings)
static asmFunc EventParticleFog() {
        nofralloc;
        lis r12, eventFogOn@ha;
        lbz r12, eventFogOn@l(r12);
        cmpwi r12, 0;
        beq+ original;
        lbz r3, 0x5E(r30); //destination blend factor, 1 = GX_BL_ONE
        subfic r3, r3, 1;
        cntlzw r3, r3;
        srwi r3, r3, 5;
        b SetParticleFog;
    original:
        b GXSetFog;
}
kmCall(0x8003C748, EventParticleFog);
kmCall(0x8003C770, EventParticleFog);

//Skips the HUD elements that have to be hidden
static asmFunc EventHUDDraw() {
        nofralloc;
        lis r12, eventHUDHidden@ha;
        lbz r12, eventHUDHidden@l(r12);
        cmpwi r12, 0;
        beq+ original;

        stwu r1, -0x10(r1);
        mflr r0;
        stw r0, 0x14(r1);
        stw r3, 0x8(r1);
        stw r4, 0xC(r1);
        bl IsControlVisible;
        mr r12, r3;
        lwz r4, 0xC(r1);
        lwz r3, 0x8(r1);
        lwz r0, 0x14(r1);
        mtlr r0;
        addi r1, r1, 0x10;
        cmpwi r12, 0;
        beqlr;

    original:
        stwu r1, -0x10(r1); //original instruction
        b HUDDrawContinue;
}
kmBranch(0x8063DB84, EventHUDDraw);
