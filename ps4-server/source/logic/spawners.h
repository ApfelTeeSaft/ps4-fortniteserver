#pragma once

#include "../sdk/sdk.h"
#include "abilities.h"
#include "util.h"

namespace Game { UWorld* GetWorld(); UGameplayStatics* GetGameplayStatics();
                 UFortKismetLibrary* GetFortKismet(); }

namespace Spawners {

inline AActor* SpawnActor(UClass* cls, const FTransform& tf,
                           AActor* owner = nullptr,
                           ESpawnActorCollisionHandlingMethod flags =
                               ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn)
{
    auto* gs = Game::GetGameplayStatics();
    auto* first = gs->STATIC_BeginDeferredActorSpawnFromClass(
                      Game::GetWorld(), cls, tf, flags, owner);
    if (!first) return nullptr;
    return gs->STATIC_FinishSpawningActor(first, tf);
}

inline AActor* SpawnActor(UClass* cls,
                           const FVector&  loc  = {},
                           const FRotator& rot  = {},
                           AActor*         owner = nullptr,
                           ESpawnActorCollisionHandlingMethod flags =
                               ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn)
{
    FTransform tf;
    tf.Translation = loc;
    tf.Scale3D     = FVector{1, 1, 1};
    tf.Rotation    = Utils::RotToQuat(rot);
    return SpawnActor(cls, tf, owner, flags);
}

template<typename T = AActor>
inline T* SpawnActor(const FVector& loc = {},
                     AActor*        owner = nullptr,
                     const FQuat&   rot   = {},
                     ESpawnActorCollisionHandlingMethod flags =
                         ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn)
{
    FTransform tf;
    tf.Translation = loc;
    tf.Scale3D     = FVector{1, 1, 1};
    tf.Rotation    = rot;
    return static_cast<T*>(SpawnActor(T::StaticClass(), tf, owner, flags));
}

inline ABuildingSMActor* SpawnBuilding(UClass* cls, FVector& loc,
                                        FRotator& rot, APlayerPawn_Athena_C* pawn)
{
    FTransform tf;
    tf.Translation = loc;
    tf.Scale3D     = FVector{1, 1, 1};
    tf.Rotation    = Utils::RotToQuat(rot);
    return Game::GetFortKismet()->STATIC_SpawnBuildingGameplayActor(cls, tf, pawn);
}

inline AFortPickup* SummonPickup(AFortPlayerPawn* pawn,
                                  UFortItemDefinition* def,
                                  int32 count, const FVector& loc)
{
    auto* pickup = SpawnActor<AFortPickup>(loc, pawn);
    pickup->bReplicates                      = true;
    pickup->PrimaryPickupItemEntry.Count      = count;
    pickup->PrimaryPickupItemEntry.ItemDefinition = def;
    pickup->OnRep_PrimaryPickupItemEntry();
    pickup->TossPickup(loc, pawn, 6, true);
    return pickup;
}

inline void SummonPickupFromChest(UFortItemDefinition* def, int32 count,
                                   const FVector& loc)
{
    auto* pickup = SpawnActor<AFortPickup>(loc);
    pickup->bReplicates              = true;
    pickup->bTossedFromContainer     = true;
    pickup->PrimaryPickupItemEntry.Count = count;
    pickup->PrimaryPickupItemEntry.ItemDefinition = def;
    pickup->OnRep_PrimaryPickupItemEntry();
    pickup->OnRep_TossedFromContainer();
}

inline void SpawnPickupFromFloorLoot(UFortItemDefinition* def, int32 count,
                                      const FVector& loc)
{
    auto* pickup = SpawnActor<AFortPickup>(loc);
    pickup->bReplicates              = true;
    pickup->PrimaryPickupItemEntry.Count = count;
    pickup->PrimaryPickupItemEntry.ItemDefinition = def;
    pickup->OnRep_PrimaryPickupItemEntry();
}

inline void SpawnDeco(AFortDecoTool* tool, void* _params) {
    if (!_params) return;
    auto* p = static_cast<AFortDecoTool_ServerSpawnDeco_Params*>(_params);

    FTransform tf;
    tf.Scale3D     = FVector{1, 1, 1};
    tf.Rotation    = Utils::RotToQuat(p->Rotation);
    tf.Translation = p->Location;

    auto* trapDef = static_cast<UFortTrapItemDefinition*>(tool->ItemDefinition);
    if (!trapDef) return;

    auto* trap = static_cast<ABuildingTrap*>(SpawnActor(trapDef->GetBlueprintClass(), tf));
    if (!trap) return;

    trap->TrapData = trapDef;
    auto* pawn     = static_cast<APlayerPawn_Athena_C*>(tool->Owner);
    trap->InitializeKismetSpawnedBuildingActor(trap,
        static_cast<AFortPlayerController*>(pawn->Controller));
    trap->AttachedTo = p->AttachedActor;
    trap->OnRep_AttachedTo();
    auto* ps = static_cast<AFortPlayerStateAthena*>(pawn->Controller->PlayerState);
    trap->Team = ps->TeamIndex;

    if (trap->AbilitySet) {
        auto& abilities = trap->AbilitySet->GameplayAbilities;
        for (int i = 0; i < abilities.Num(); i++) {
            if (abilities[i])
                Abilities::GrantGameplayAbility(pawn, abilities[i]);
        }
    }
}

} // namespace Spawners
