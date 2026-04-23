#pragma once

#include "../hooks/native.h"
#include "../platform/platform.h"

namespace Abilities {

inline FGameplayAbilitySpec* FindAbilitySpecFromHandle(
    UAbilitySystemComponent*   asc,
    FGameplayAbilitySpecHandle handle)
{
    auto& items = asc->ActivatableAbilities.Items;
    for (int i = 0; i < items.Num(); i++) {
        if (items[i].Handle.Handle == handle.Handle)
            return &items[i];
    }
    return nullptr;
}

inline void TryActivateAbility(UAbilitySystemComponent*    asc,
                                FGameplayAbilitySpecHandle  handle,
                                bool                        inputPressed,
                                FPredictionKey*             predKey,
                                FGameplayEventData*         triggerData)
{
    auto* spec = FindAbilitySpecFromHandle(asc, handle);
    if (!spec) {
        Platform::Log("[PS4GS][WARN] TryActivateAbility: invalid handle – "
                      "sending ClientActivateAbilityFailed\n");
        asc->ClientActivateAbilityFailed(handle, predKey->Current);
        return;
    }

    UGameplayAbility* instanced = nullptr;
    spec->InputPressed = true;

    if (Native::AbilitySystemComponent::InternalTryActivateAbility(
            asc, handle, *predKey, &instanced, nullptr, triggerData))
    {
    } else {
        Platform::Log("[PS4GS][WARN] InternalTryActivateAbility failed\n");
        asc->ClientActivateAbilityFailed(handle, predKey->Current);
        spec->InputPressed = false;
        return;
    }

    Native::AbilitySystemComponent::MarkAbilitySpecDirty(asc, *spec);
}

inline void GrantGameplayAbility(APlayerPawn_Athena_C* pawn, UClass* abilityClass) {
    auto* asc = pawn->AbilitySystemComponent;
    if (!asc || !abilityClass) return;

    FGameplayAbilitySpec spec;
    spec.Handle.Handle = rand();
    spec.Ability       = static_cast<UGameplayAbility*>(
                             abilityClass->CreateDefaultObject());
    spec.Level         = 1;

    auto& items = asc->ActivatableAbilities.Items;
    for (int i = 0; i < items.Num(); i++) {
        if (items[i].Ability == spec.Ability) return;
    }

    Native::AbilitySystemComponent::GiveAbility(asc, &spec.Handle, spec);
}

inline void ApplyAbilities(APawn* basePawn) {
    auto* pawn = static_cast<APlayerPawn_Athena_C*>(basePawn);

    static UClass* SprintAbility   = UObject::FindClass("Class FortniteGame.FortGameplayAbility_Sprint");
    static UClass* ReloadAbility   = UObject::FindClass("Class FortniteGame.FortGameplayAbility_Reload");
    static UClass* RangedAbility   = UObject::FindClass("Class FortniteGame.FortGameplayAbility_RangedWeapon");
    static UClass* JumpAbility     = UObject::FindClass("Class FortniteGame.FortGameplayAbility_Jump");
    static UClass* DeathAbility    = UObject::FindClass("BlueprintGeneratedClass GA_DefaultPlayer_Death.GA_DefaultPlayer_Death_C");
    static UClass* InteractUse     = UObject::FindClass("BlueprintGeneratedClass GA_DefaultPlayer_InteractUse.GA_DefaultPlayer_InteractUse_C");
    static UClass* InteractSearch  = UObject::FindClass("BlueprintGeneratedClass GA_DefaultPlayer_InteractSearch.GA_DefaultPlayer_InteractSearch_C");
    static UClass* EmoteAbility    = UObject::FindClass("BlueprintGeneratedClass GAB_Emote_Generic.GAB_Emote_Generic_C");
    static UClass* TrapAbility     = UObject::FindClass("BlueprintGeneratedClass GA_TrapBuildGeneric.GA_TrapBuildGeneric_C");
    static UClass* DanceGrenade    = UObject::FindClass("BlueprintGeneratedClass GA_DanceGrenade_Stun.GA_DanceGrenade_Stun_C");

    GrantGameplayAbility(pawn, SprintAbility);
    GrantGameplayAbility(pawn, ReloadAbility);
    GrantGameplayAbility(pawn, RangedAbility);
    GrantGameplayAbility(pawn, JumpAbility);
    GrantGameplayAbility(pawn, DeathAbility);
    GrantGameplayAbility(pawn, InteractUse);
    GrantGameplayAbility(pawn, InteractSearch);
    GrantGameplayAbility(pawn, EmoteAbility);
    GrantGameplayAbility(pawn, TrapAbility);
    GrantGameplayAbility(pawn, DanceGrenade);
}

} // namespace Abilities
