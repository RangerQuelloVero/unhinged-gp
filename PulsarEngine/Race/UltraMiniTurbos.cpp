#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Race/Racedata.hpp>
#include <Race/UltraMiniTurbos.hpp>
#include <Sound/MiscSound.hpp>
#include <PulsarSystem.hpp>
#include <Unhinged/Modes.hpp>



namespace Pulsar {
namespace Race {
static EGG::EffectResource* pulEffects = nullptr;

const char* ExpPlayerEffects::UMTNames[8] ={
    "rk_driftSpark3L_Spark00",
    "rk_driftSpark3L_Spark01",
    "rk_driftSpark3R_Spark00",
    "rk_driftSpark3R_Spark01",
    "rk_purpleTurbo",
    "rk_purpleTurbo",
    "rk_purpleTurbo",
    "rk_purpleTurbo"
};

//Unhinged GP: purple for karts in its races, green as a fourth level during the turbo event, and sparks for the
//levels above the first of bikes. The charge is in Unhinged/Race/DriftCharge.cpp
static bool HasUMTs() { return Unhinged::IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode); }

//Needed so that other players display the correct effect
u8 umtState[24]; //0 = no UMT, 4 or 5 = level of the UMT boost going on

//Green copy of the purple effects, for the fourth level (made by tools/green_sparks.py)
static EGG::EffectResource* greenEffects = nullptr;
static const char* const greenNames[ExpPlayerEffects::UmtEffectsCount] = {
    "rk_driftSpark4L_Spark00", "rk_driftSpark4L_Spark01", "rk_driftSpark4R_Spark00", "rk_driftSpark4R_Spark01",
    "rk_greennTurbo", "rk_greennTurbo", "rk_greennTurbo", "rk_greennTurbo"
};

//Buffs MTStats and updates umtState
int BuffUMT(const Kart::Movement& movement) {
    const u8 idx = movement.GetPlayerIdx();
    u32 mtStat = movement.GetStats().mt;
    if(movement.driftState >= 4) umtState[idx] = movement.driftState;
    if(umtState[idx] == 5) mtStat = 2 * mtStat; //twice as long
    else if(umtState[idx] != 0) mtStat = 3 * mtStat / 2; //50% longer
    return mtStat;
};
kmCall(0x80582fdc, BuffUMT);
kmWrite32(0x80582fe0, 0x7C601B78);
kmWrite32(0x80582fec, 0x4180003C); //changes !=3 to <3 for UMT

//SpeedMultiplier "perk" implementation
//kmWrite32(0x80579344, 0x7F83E378); //change r3 to movement 
bool UpdateSpeedMultiplier(Kart::Boost& boost, bool* boostEnded) {
    const bool isBoosting = boost.Update(boostEnded);
    register Kart::Movement* movement;
    asm(mr movement, r28;);
    const u8 id = movement->GetPlayerIdx();
    const float umtMultiplier = 1.32f; //10% faster
    const float turboMultiplier = 1.36f;
    const float defaultMTMultiplier = 1.2f;

    if(!isBoosting) umtState[id] = 0;
    if(boost.multiplier == defaultMTMultiplier || boost.multiplier == umtMultiplier || boost.multiplier == turboMultiplier) {
        if(umtState[id] == 5) boost.multiplier = turboMultiplier;
        else if(umtState[id] != 0) boost.multiplier = umtMultiplier;
        else boost.multiplier = defaultMTMultiplier;
    }
    return isBoosting;
}
kmCall(0x8057934c, UpdateSpeedMultiplier);

//Expanded player effect, also hijacked to add custom breff/brefts to Effects::Mgr
static void CreatePlayerEffects(Effects::Mgr& mgr) { //adding the resource here as all other breff have been loaded at this point
    if(HasUMTs()) {
        const ArchiveMgr* root = ArchiveMgr::sInstance;
        void* breff = root->GetFile(ARCHIVE_HOLDER_COMMON, System::breff, 0);
        void* breft = root->GetFile(ARCHIVE_HOLDER_COMMON, System::breft, 0);
        EGG::EffectResource* res = new EGG::EffectResource(breff, breft);
        if(mgr.resCount != 9) mgr.resources[mgr.resCount] = res;
        else pulEffects = res;
        void* greenBreff = root->GetFile(ARCHIVE_HOLDER_COMMON, "/Effect/PulsarGreen.breff", 0);
        void* greenBreft = root->GetFile(ARCHIVE_HOLDER_COMMON, "/Effect/PulsarGreen.breft", 0);
        if(greenBreff != nullptr && greenBreft != nullptr) greenEffects = new EGG::EffectResource(greenBreff, greenBreft);
    }
    for(int i = 0; i < Racedata::sInstance->racesScenario.playerCount; ++i) {
        mgr.players[i] = new(ExpPlayerEffects)(Kart::Manager::sInstance->GetKartPlayer(i));
    }
}
kmCall(0x80554624, CreatePlayerEffects);

static void DeleteEffectRes(Effects::Mgr& mgr) {
    delete(pulEffects);
    pulEffects = nullptr;
    delete(greenEffects);
    greenEffects = nullptr;
    mgr.Reset();
}
kmCall(0x8051b198, DeleteEffectRes);


static bool StartsWith(const char* text, const char* start) {
    while(*start != '\0') if(*text++ != *start++) return false;
    return true;
}

//Name of the spark one level above, from a spark of a bike's first level: rk_driftSpark1LB1T_Spark00M
static bool SparkName(char* dest, const char* name, char level) {
    static const char prefix[] = "rk_driftSpark1";
    if(!StartsWith(name, prefix)) return false;
    const char* rest = name + sizeof(prefix) - 1;
    const char side = rest[0] == 'R' ? 'R' : 'L'; //there are only left and right ones above the first level
    while(rest[0] != '_' && rest[0] != '1' && rest[0] != '\0') ++rest;
    const bool isTrick = rest[0] == '1' && level == '2';
    while(rest[0] != '_' && rest[0] != '\0') ++rest;
    if(!StartsWith(rest, "_Spark0")) return false; //chips are left as they are

    char* out = dest;
    for(const char* in = prefix; *in != '\0'; ++in) *out++ = *in;
    out[-1] = level;
    *out++ = side;
    if(isTrick) { *out++ = '1'; *out++ = 'T'; }
    const int length = level == '3' ? 8 : 9; //the purple ones have no M or S variants
    for(int i = 0; i < length && rest[i] != '\0'; ++i) *out++ = rest[i];
    *out = '\0';
    return true;
}

//Loads the custom effects
static void LoadCustomEffects(ExpPlayerEffects& effects) {
    effects.LoadEffects();
    effects.rk_purpleMT = nullptr;
    effects.rk_greenMT = nullptr;
    for(int level = 0; level < 2; ++level) {
        for(int i = 0; i < ExpPlayerEffects::BikeSparkCount; ++i) effects.bikeSparks[level][i] = nullptr;
    }
    for(int i = 0; i < ExpPlayerEffects::BikeSparkCount; ++i) effects.bikeBase[i] = nullptr;
    if(!HasUMTs()) return;

    if(effects.isBike == false) {
        effects.rk_purpleMT = new EGG::Effect * [ExpPlayerEffects::UmtEffectsCount];
        effects.rk_greenMT = new EGG::Effect * [ExpPlayerEffects::UmtEffectsCount];
        for(int i = 0; i < ExpPlayerEffects::UmtEffectsCount; ++i) {
            effects.rk_purpleMT[i] = new(EGG::Effect)(ExpPlayerEffects::UMTNames[i], effects.playerIdPlus2);
            const char* greenName = greenEffects != nullptr ? greenNames[i] : ExpPlayerEffects::UMTNames[i];
            effects.rk_greenMT[i] = new(EGG::Effect)(greenName, effects.playerIdPlus2);
        }
    }
    else {
        static const char levels[2] = { '2', '3' }; //orange, purple
        for(int i = 0; i < ExpPlayerEffects::BikeSparkCount; ++i) {
            EGG::Effect* base = effects.bikeDriftEffects[i];
            char name[0x20];
            if(base == nullptr || !SparkName(name, base->name, '2')) continue;
            effects.bikeBase[i] = base;
            for(int level = 0; level < 2; ++level) {
                SparkName(name, base->name, levels[level]);
                effects.bikeSparks[level][i] = new(EGG::Effect)(name, effects.playerIdPlus2);
            }
        }
    }
};
kmCall(0x8068e9c4, LoadCustomEffects);

//Bikes: the game draws whatever is in its array, so the sparks of the level reached are put there
static void UpdateBikeSparks() {
    Effects::Mgr* mgr = Effects::Mgr::sInstance;
    if(mgr == nullptr || !HasUMTs()) return;
    for(int player = 0; player < Racedata::sInstance->racesScenario.playerCount; ++player) {
        ExpPlayerEffects* effects = static_cast<ExpPlayerEffects*>(mgr->players[player]);
        if(effects == nullptr || !effects->isBike) continue;
        const int state = effects->kartPlayer->pointers.kartMovement->driftState;
        for(int i = 0; i < ExpPlayerEffects::BikeSparkCount; ++i) {
            if(effects->bikeBase[i] == nullptr) continue;
            EGG::Effect* wanted = state >= 3 && state <= 4 ? effects->bikeSparks[state - 3][i] : effects->bikeBase[i];
            EGG::Effect*& shown = effects->bikeDriftEffects[i];
            if(shown != wanted) {
                shown->FollowFade();
                shown = wanted;
            }
        }
    }
}
static RaceFrameHook bikeSparksFrame(UpdateBikeSparks);

//Left and right sparks of karts above the second level: fades the others and draws the ones of the level
static void LoadPurpleSparks(ExpPlayerEffects& effects, EGG::Effect** effectArray, u32 firstEffectIndex, u32 lastEffectIndex,
    u32 first, const Mtx34& playerMat2, const Vec3& wheelPos, bool updateScale) {
    const u32 smtCharge = effects.kartPlayer->pointers.kartMovement->smtCharge;
    const int state = effects.kartPlayer->pointers.kartMovement->driftState;
    if(smtCharge >= 550 && state >= 4 && effects.rk_purpleMT != nullptr) {
        EGG::Effect** shown = state == 5 ? effects.rk_greenMT : effects.rk_purpleMT;
        effects.CreateAndUpdateEffectsByIdx(shown, first, first + 2, playerMat2, wheelPos, updateScale);
        if(state == 5) {
            effects.FollowFadeEffectsByIdx(effects.rk_purpleMT, first, first + 2, playerMat2, wheelPos, updateScale);
        }
        effects.FollowFadeEffectsByIdx(effectArray, firstEffectIndex, lastEffectIndex, playerMat2, wheelPos, updateScale);
    }
    else effects.CreateAndUpdateEffectsByIdx(effectArray, firstEffectIndex, lastEffectIndex, playerMat2, wheelPos, updateScale);
}
void LoadLeftPurpleSparkEffects(ExpPlayerEffects& effects, EGG::Effect** effectArray, u32 firstEffectIndex, u32 lastEffectIndex, const Mtx34& playerMat2, const Vec3& wheelPos, bool updateScale) {
    LoadPurpleSparks(effects, effectArray, firstEffectIndex, lastEffectIndex, 0, playerMat2, wheelPos, updateScale);
};
kmCall(0x80698a94, LoadLeftPurpleSparkEffects);

void LoadRightPurpleSparkEffects(ExpPlayerEffects& effects, EGG::Effect** effectArray, u32 firstEffectIndex, u32 lastEffectIndex, const Mtx34& playerMat2, const Vec3& wheelPos, bool updateScale) {
    LoadPurpleSparks(effects, effectArray, firstEffectIndex, lastEffectIndex, 2, playerMat2, wheelPos, updateScale);
};
kmCall(0x80698af0, LoadRightPurpleSparkEffects);

//Fade the sparks
void FadeLeftPurpleSparkEffects(ExpPlayerEffects& effects, EGG::Effect** effectArray, u32 firstEffectIndex, u32 lastEffectIndex, const Mtx34& playerMat2, const Vec3& wheelPos, bool updateScale) {
    if(effects.rk_purpleMT != nullptr) {
        effects.FollowFadeEffectsByIdx(effects.rk_purpleMT, 0, 2, playerMat2, wheelPos, updateScale);
        effects.FollowFadeEffectsByIdx(effects.rk_greenMT, 0, 2, playerMat2, wheelPos, updateScale);
    }
    effects.FollowFadeEffectsByIdx(effectArray, firstEffectIndex, lastEffectIndex, playerMat2, wheelPos, updateScale);
};
kmCall(0x80698dac, FadeLeftPurpleSparkEffects);
kmCall(0x80698228, FadeLeftPurpleSparkEffects);
kmCall(0x80698664, FadeLeftPurpleSparkEffects);
kmCall(0x80698ab4, FadeLeftPurpleSparkEffects);

void FadeRightPurpleSparkEffects(ExpPlayerEffects& effects, EGG::Effect** effectArray, u32 firstEffectIndex, u32 lastEffectIndex, const Mtx34& playerMat2, const Vec3& wheelPos, bool updateScale) {
    if(effects.rk_purpleMT != nullptr) {
        effects.FollowFadeEffectsByIdx(effects.rk_purpleMT, 2, 4, playerMat2, wheelPos, updateScale);
        effects.FollowFadeEffectsByIdx(effects.rk_greenMT, 2, 4, playerMat2, wheelPos, updateScale);
    }
    effects.FollowFadeEffectsByIdx(effectArray, firstEffectIndex, lastEffectIndex, playerMat2, wheelPos, updateScale);
};
kmCall(0x80698248, FadeRightPurpleSparkEffects);
kmCall(0x80698684, FadeRightPurpleSparkEffects);
kmCall(0x80698b10, FadeRightPurpleSparkEffects);
kmCall(0x80698dcc, FadeRightPurpleSparkEffects);

int PatchDriftStateCheck(const Kart::Player& kartPlayerPlayer) {
    u32 driftState = kartPlayerPlayer.GetDriftState();
    if(driftState > 3) driftState = 3;
    return driftState;
};
kmCall(0x8069807c, PatchDriftStateCheck);
//The same for the checks of the sparks of bikes (the first one is in 200cc.cpp)
kmCall(0x80698fa8, PatchDriftStateCheck);
kmCall(0x80698fbc, PatchDriftStateCheck);

//Purple boosts
//kmWrite32(0x806a3d00, 0x7FA4EB78);
//kmWrite32(0x806a3d04, 0x7FC5F378);
void PatchBoostOnUMTSpeedBoost(EGG::Effect* boostEffect) { //have to mod loop index by 4 to get the actual index
    register u8 loopIndex;
    asm(mr loopIndex, r29;);
    register ExpPlayerEffects* effects;
    asm(mr effects, r30;);

    Kart::Movement* movement = effects->kartPlayer->pointers.kartMovement;
    if(!effects->isBike && umtState[effects->playerId]) {
        EGG::Effect** flames = umtState[effects->playerId] == 5 ? effects->rk_greenMT : effects->rk_purpleMT;
        boostEffect = flames[rk_purpleBoost + loopIndex % 4];
    }
    boostEffect->Create();
};
kmCall(0x806a3d08, PatchBoostOnUMTSpeedBoost);

kmWrite32(0x8069bfa0, 0x60000000);
//kmWrite32(0x8069bfdc, 0x7FA5EB78);
//kmWrite32(0x8069bfe4, 0x7FC6F378);
void PatchBoostMatrix(EGG::Effect* boostEffect, const Mtx34& boostMat) {
    if(boostEffect->effectHandle.GetPtr()) {
        boostEffect->SetMtx(boostMat);
        boostEffect->Update();
    }
    register u8 loopIndex;
    asm(mr loopIndex, r29;);
    register ExpPlayerEffects* effects;
    asm(mr effects, r30;);
    if(!effects->isBike && HasUMTs()) {
        EGG::Effect** colors[2] = { effects->rk_purpleMT, effects->rk_greenMT };
        for(int i = 0; i < 2; ++i) {
            boostEffect = colors[i][rk_purpleBoost + loopIndex % 4];
            if(boostEffect->effectHandle.GetPtr()) {
                boostEffect->SetMtx(boostMat);
                boostEffect->Update();
            }
        }
    }
}
kmCall(0x8069bff0, PatchBoostMatrix);
kmWrite32(0x8069c004, 0x60000000);


//kmWrite32(0x8069c098, 0x7FC4F378);
//kmWrite32(0x8069c09c, 0x7FE5FB78);
void PatchFadeBoost(EGG::Effect* boostEffect) {
    boostEffect->FollowFade();
    register u8 loopIndex;
    asm(mr loopIndex, r30;);
    register ExpPlayerEffects* effects;
    asm(mr effects, r31;);
    if(!effects->isBike && HasUMTs()) {
        effects->rk_purpleMT[rk_purpleBoost + loopIndex % 4]->FollowFade();
        effects->rk_greenMT[rk_purpleBoost + loopIndex % 4]->FollowFade();
    }
}
kmCall(0x8069c0a4, PatchFadeBoost);

//Currently uses blue shell sounds for lack of a better one
kmWrite32(0x807095b8, 0x40A00028); //changes beq to bge for UMT
static void PatchUMTSound(Audio::KartActor& sound, u32 soundId, Audio::Handle& handle) {
    if(sound.driftState >= 4) {
        const char* seqName = "purpleMT.brseq";
        const char* labelName = "b";
        snd::SoundStartable::StartResult ret = Sound::PlayExtBRSEQ(sound, handle, seqName, labelName, true);
        if(ret == snd::SoundStartable::START_SUCCESS) return;
    }
    sound.KartActor::HoldSound(soundId, &handle);

};
kmCall(0x807095f8, PatchUMTSound);
}//namespace Race
}//namespace Pulsar