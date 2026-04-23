#pragma once

#include <stdio.h>
#include "../sdk/sdk.h"
#include "../hooks/native.h"
#include "../platform/platform.h"
#include "util.h"

class AbstractGameModeBase;

using AAthena_PlayerController_C = AFortPlayerControllerAthena;

namespace Game {

inline bool bTraveled    = false;
inline bool bPlayButton  = false;
inline bool bListening   = false;
inline bool bStartedBus  = false;

inline AFortOnlineBeaconHost*     HostBeacon = nullptr;
inline TArray<ABuildingSMActor*>  ExistingBuildings;
inline AbstractGameModeBase*      Mode = nullptr;

inline UFortEngine* GetEngine() {
    static auto* eng = UObject::FindObject<UFortEngine>("FortEngine_");
    return eng;
}

inline UWorld* GetWorld() {
    return GetEngine()->GameViewport->World;
}

inline AAthena_PlayerController_C* GetPlayerController(int32 idx = 0) {
    auto* gi = GetWorld()->OwningGameInstance;
    if (idx >= gi->LocalPlayers.Num()) idx = 0;
    return static_cast<AAthena_PlayerController_C*>(
        gi->LocalPlayers[idx]->PlayerController);
}

inline UGameplayStatics* GetGameplayStatics() {
    return reinterpret_cast<UGameplayStatics*>(UGameplayStatics::StaticClass());
}

inline UKismetSystemLibrary* GetKismetSystem() {
    return reinterpret_cast<UKismetSystemLibrary*>(UKismetSystemLibrary::StaticClass());
}

inline UFortKismetLibrary* GetFortKismet() {
    return reinterpret_cast<UFortKismetLibrary*>(UFortKismetLibrary::StaticClass());
}

inline UKismetStringLibrary* GetKismetString() {
    return reinterpret_cast<UKismetStringLibrary*>(UKismetStringLibrary::StaticClass());
}

inline UKismetMathLibrary* GetMath() {
    return reinterpret_cast<UKismetMathLibrary*>(UKismetMathLibrary::StaticClass());
}

inline AbstractGameModeBase* GetMode() { return Mode; }

inline bool CanBuild(ABuildingSMActor* building) {
    bool ok = true;
    for (int _bi = 0; _bi < ExistingBuildings.Num(); _bi++) {
        auto* existing = ExistingBuildings[_bi];
        if (!existing) continue;
        if (existing->K2_GetActorLocation() == building->K2_GetActorLocation() &&
            existing->BuildingType == building->BuildingType)
        { ok = false; break; }
    }
    if (ok || ExistingBuildings.Num() == 0) {
        ExistingBuildings.Add(building);
        return true;
    }
    return false;
}

inline void RemoveBuilding(ABuildingSMActor* building) {
    for (int i = 0; i < ExistingBuildings.Num(); i++) {
        if (ExistingBuildings[i] == building) {
            ExistingBuildings.RemoveAt(i);
            return;
        }
    }
}

inline bool IsCurrentlyDisconnecting(UNetConnection* conn) {
    if (!conn) return true;
    auto* pc = static_cast<AFortPlayerController*>(conn->PlayerController);
    return !pc || pc->bIsDisconnecting;
}

inline bool KickController(APlayerController* pc, const wchar_t* msg) {
    if (!pc) return false;
    FString fmsg(msg);
    FText text = reinterpret_cast<UKismetTextLibrary*>(
        UKismetTextLibrary::StaticClass())->STATIC_Conv_StringToText(fmsg);
    return !!Native::OnlineSession::KickPlayer(
        GetWorld()->AuthorityGameMode->GameSession, pc, text);
}

inline FTransform GetPlayerStart(AFortPlayerControllerAthena* pc) {
    TArray<AActor*> actors;
    GetGameplayStatics()->STATIC_GetAllActorsOfClass(
        GetWorld(), AFortPlayerStartWarmup::StaticClass(), &actors);

    FTransform tf;
    tf.Scale3D     = FVector{1, 1, 1};
    tf.Rotation    = FQuat{};
    tf.Translation = FVector{1250, 1818, 3284}; // next to Salty

    auto* gs = static_cast<AAthena_GameState_C*>(GetWorld()->GameState);
    if (actors.Num() > 0 &&
        (gs->GamePhase == EAthenaGamePhase::Setup ||
         gs->GamePhase == EAthenaGamePhase::Warmup))
    {
        int idx    = Utils::RandomIntInRange(0, actors.Num() - 1);
        auto* spot = actors[idx];
        while (!spot && idx < actors.Num() - 1)
            spot = actors[++idx];
        if (spot) {
            tf.Translation = spot->K2_GetActorLocation();
            pc->WarmupPlayerStart = static_cast<AFortPlayerStartWarmup*>(spot);
        }
    }

    actors.FreeArray();
    return tf;
}

inline UFortWeaponRangedItemDefinition* FindWID(const char* name) {
    char buf[512];
    snprintf(buf, sizeof(buf), "FortWeaponRangedItemDefinition %s.%s", name, name);
    auto* def = UObject::FindObject<UFortWeaponRangedItemDefinition>(buf);
    if (!def) {
        snprintf(buf, sizeof(buf), "WID_Harvest_%s_Athena_C_T01.WID_Harvest_%s_Athena_C_T01", name, name);
        def = UObject::FindObject<UFortWeaponRangedItemDefinition>(buf);
    }
    if (!def) {
        snprintf(buf, sizeof(buf), "%s.%s", name, name);
        def = UObject::FindObject<UFortWeaponRangedItemDefinition>(buf);
    }
    return def;
}

inline EDeathCause GetDeathCause(const FFortPlayerDeathReport& report) {
    static const struct { const char* tag; EDeathCause cause; } kCauses[] = {
        { "weapon.ranged.shotgun",                EDeathCause::Shotgun },
        { "weapon.ranged.assault",                EDeathCause::Rifle },
        { "Gameplay.Damage.Environment.Falling",  EDeathCause::FallDamage },
        { "weapon.ranged.sniper",                 EDeathCause::Sniper },
        { "Weapon.Ranged.SMG",                    EDeathCause::SMG },
        { "weapon.ranged.heavy.rocket_launcher",  EDeathCause::RocketLauncher },
        { "weapon.ranged.heavy.grenade_launcher", EDeathCause::GrenadeLauncher },
        { "Weapon.ranged.heavy.grenade",          EDeathCause::Grenade },
        { "Weapon.Ranged.Heavy.Minigun",          EDeathCause::Minigun },
        { "Weapon.Ranged.Crossbow",               EDeathCause::Bow },
        { "trap.floor",                           EDeathCause::Trap },
        { "weapon.ranged.pistol",                 EDeathCause::Pistol },
        { "Gameplay.Damage.OutsideSafeZone",      EDeathCause::OutsideSafeZone },
        { "Weapon.Melee.Impact.Pickaxe",          EDeathCause::Melee },
    };
    constexpr int kNCauses = static_cast<int>(sizeof(kCauses) / sizeof(kCauses[0]));

    for (int i = 0; i < report.Tags.GameplayTags.Num(); i++) {
        const char* name = report.Tags.GameplayTags[i].TagName.ToString().ToNarrow();
        for (int j = 0; j < kNCauses; j++) {
            if (strcmp(name, kCauses[j].tag) == 0)
                return kCauses[j].cause;
        }
    }
    return EDeathCause::Unspecified;
}

void Start();
void OnReadyToStartMatch();

} // namespace Game
