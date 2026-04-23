#pragma once

#include "../sdk/sdk.h"
#include "native.h"
#include "../logic/game.h"
#include "../gamemodes/base.hpp"
#include "../logic/spawners.h"
#include "../logic/abilities.h"
#include "../logic/inventory.h"

#define MAXPLAYERS 100

typedef bool (*UFuncHook)(UObject*, void*);

#define DEFINE_PEHOOK(ufunctionName, func)                           \
    toHook.Add(UObject::FindObject<UFunction>(ufunctionName));       \
    toCall.Add((UFuncHook)[](UObject* Object, void* Parameters) -> bool func);

namespace UFunctionHooks {

inline TArray<UFunction*> toHook;
inline TArray<UFuncHook>  toCall;

inline void Initialize() {


    DEFINE_PEHOOK("Function GameplayAbilities.AbilitySystemComponent.ServerTryActivateAbility", {
        auto* asc    = static_cast<UAbilitySystemComponent*>(Object);
        auto* params = static_cast<UAbilitySystemComponent_ServerTryActivateAbility_Params*>(Parameters);
        Abilities::TryActivateAbility(asc, params->AbilityToActivate,
                                      params->InputPressed, &params->PredictionKey, nullptr);
        return false;
    })

    DEFINE_PEHOOK("Function GameplayAbilities.AbilitySystemComponent.ServerTryActivateAbilityWithEventData", {
        auto* asc    = static_cast<UAbilitySystemComponent*>(Object);
        auto* params = static_cast<UAbilitySystemComponent_ServerTryActivateAbilityWithEventData_Params*>(Parameters);
        Abilities::TryActivateAbility(asc, params->AbilityToActivate,
                                      params->InputPressed, &params->PredictionKey,
                                      &params->TriggerEventData);
        return false;
    })

    DEFINE_PEHOOK("Function GameplayAbilities.AbilitySystemComponent.ServerAbilityRPCBatch", {
        auto* asc    = static_cast<UAbilitySystemComponent*>(Object);
        auto* params = static_cast<UAbilitySystemComponent_ServerAbilityRPCBatch_Params*>(Parameters);
        Abilities::TryActivateAbility(asc, params->BatchInfo.AbilitySpecHandle,
                                      params->BatchInfo.InputPressed,
                                      &params->BatchInfo.PredictionKey, nullptr);
        return false;
    })


    DEFINE_PEHOOK("Function FortniteGame.FortPlayerPawn.ServerHandlePickup", {
        auto* pc = static_cast<AFortPlayerControllerAthena*>(
                       static_cast<APawn*>(Object)->Controller);
        Inventory::OnPickup(pc, Parameters);
        return false;
    })


    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerCreateBuildingActor", {
        auto* pc     = static_cast<AFortPlayerControllerAthena*>(Object);
        auto* params = static_cast<AFortPlayerController_ServerCreateBuildingActor_Params*>(Parameters);
        auto* buildClass = params->BuildingClassData.BuildingClass;

        if (pc && params && buildClass) {
            auto* ba = static_cast<ABuildingSMActor*>(
                Spawners::SpawnActor(buildClass, params->BuildLoc, params->BuildRot, pc,
                                     ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn));
            if (ba && Game::CanBuild(ba)) {
                ba->DynamicBuildingPlacementType = EDynamicBuildingPlacementType::DestroyAnythingThatCollides;
                ba->SetMirrored(params->bMirrored);
                ba->InitializeKismetSpawnedBuildingActor(ba, pc);
                auto* ps = static_cast<AFortPlayerStateAthena*>(pc->PlayerState);
                ba->Team = ps->TeamIndex;
            } else if (ba) {
                ba->SetActorScale3D({});
                ba->SilentDie();
            }
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerBeginEditingBuildingActor", {
        auto* params = static_cast<AFortPlayerController_ServerBeginEditingBuildingActor_Params*>(Parameters);
        auto* ctrl   = static_cast<AFortPlayerControllerAthena*>(Object);
        auto* pawn   = static_cast<APlayerPawn_Athena_C*>(ctrl->Pawn);

        bool bFound = false;
        auto editEntry = Inventory::FindItemInInventory<UFortEditToolItemDefinition>(ctrl, bFound);

        if (ctrl && pawn && params->BuildingActorToEdit && bFound) {
            auto* editTool = static_cast<AFortWeap_EditingTool*>(
                Inventory::EquipWeaponDefinition(pawn,
                    static_cast<UFortWeaponItemDefinition*>(editEntry.ItemDefinition),
                    editEntry.ItemGuid));
            if (editTool) {
                editTool->EditActor = params->BuildingActorToEdit;
                editTool->OnRep_EditActor();
                params->BuildingActorToEdit->EditingPlayer =
                    static_cast<AFortPlayerStateZone*>(pawn->PlayerState);
                params->BuildingActorToEdit->OnRep_EditingPlayer();
            }
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerEditBuildingActor", {
        auto* params = static_cast<AFortPlayerController_ServerEditBuildingActor_Params*>(Parameters);
        auto* pc     = static_cast<AFortPlayerControllerAthena*>(Object);

        if (pc && params && params->BuildingActorToEdit && params->NewBuildingClass) {
            auto* ba       = params->BuildingActorToEdit;
            auto  loc      = ba->K2_GetActorLocation();
            auto  rot      = ba->K2_GetActorRotation();
            auto  fwd      = ba->GetActorForwardVector();
            auto  right    = ba->GetActorRightVector();
            int   yaw      = (int(rot.Yaw) + 360) % 360;
            yaw = (yaw / 10) * 10;

            if (ba->BuildingType != EFortBuildingType::Wall) {
                switch (params->RotationIterations) {
                case 1: loc = loc + fwd * 256.f + right * 256.f; break;
                case 2: loc = loc + right * 512.f;                break;
                case 3: loc = loc + fwd * -256.f + right * 256.f; break;
                }
            }
            rot.Yaw = static_cast<float>(yaw + 90 * params->RotationIterations);

            float hp = ba->GetHealthPercent();
            ba->SilentDie();

            if (auto* newBa = static_cast<ABuildingSMActor*>(
                    Spawners::SpawnActor(params->NewBuildingClass, loc, rot, pc)))
            {
                if (!ba->bIsInitiallyBuilding)
                    newBa->ForceBuildingHealth(newBa->GetMaxHealth() * hp);
                newBa->SetMirrored(params->bMirrored);
                newBa->InitializeKismetSpawnedBuildingActor(newBa, pc);
                auto* ps = static_cast<AFortPlayerStateAthena*>(pc->PlayerState);
                newBa->Team = ps->TeamIndex;
                if (!newBa->IsStructurallySupported())
                    newBa->K2_DestroyActor();
            }
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerEndEditingBuildingActor", {
        auto* params = static_cast<AFortPlayerController_ServerEndEditingBuildingActor_Params*>(Parameters);
        auto* pc     = static_cast<AFortPlayerControllerAthena*>(Object);

        if (!pc->IsInAircraft() && params->BuildingActorToStopEditing) {
            params->BuildingActorToStopEditing->EditingPlayer = nullptr;
            params->BuildingActorToStopEditing->OnRep_EditingPlayer();
            auto* editTool = static_cast<AFortWeap_EditingTool*>(
                static_cast<APlayerPawn_Athena_C*>(pc->Pawn)->CurrentWeapon);
            if (editTool) {
                editTool->bEditConfirmed = true;
                editTool->EditActor      = nullptr;
                editTool->OnRep_EditActor();
            }
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerRepairBuildingActor", {
        auto* params = static_cast<AFortPlayerController_ServerRepairBuildingActor_Params*>(Parameters);
        auto* ctrl   = static_cast<AFortPlayerControllerAthena*>(Object);
        if (ctrl && params->BuildingActorToRepair)
            params->BuildingActorToRepair->RepairBuilding(ctrl, 50.f);
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.BuildingActor.OnDeathServer", {
        auto* actor = static_cast<ABuildingActor*>(Object);
        if (actor && actor->IsA(ABuildingSMActor::StaticClass())) {
            Game::RemoveBuilding(static_cast<ABuildingSMActor*>(actor));
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortDecoTool.ServerSpawnDeco", {
        Spawners::SpawnDeco(static_cast<AFortDecoTool*>(Object), Parameters);
        return false;
    })


    DEFINE_PEHOOK("Function FortniteGame.FortPlayerControllerAthena.ServerAttemptAircraftJump", {
        auto* params    = static_cast<AFortPlayerControllerAthena_ServerAttemptAircraftJump_Params*>(Parameters);
        auto* pc        = static_cast<AFortPlayerControllerAthena*>(Object);
        auto* gameState = static_cast<AAthena_GameState_C*>(
                              Game::GetWorld()->AuthorityGameMode->GameState);

        if (pc && params && !pc->Pawn && pc->IsInAircraft()) {
            auto* aircraft = gameState->Aircrafts.Num() > 0
                           ? static_cast<AFortAthenaAircraft*>(gameState->Aircrafts[0])
                           : nullptr;
            if (aircraft) {
                Game::GetMode()->InitPawn(pc, aircraft->K2_GetActorLocation());
                pc->ClientSetRotation(params->ClientRotation, false);
                gameState->Aircrafts[0]->PlayEffectsForPlayerJumped();
                pc->ActivateSlot(EFortQuickBars::Primary, 0, 0, true);

                bool bFound = false;
                auto pickaxeEntry = Inventory::FindItemInInventory<UFortWeaponMeleeItemDefinition>(pc, bFound);
                if (bFound)
                    Inventory::EquipInventoryItem(pc, pickaxeEntry.ItemGuid);
            }
        }
        return false;
    })


    DEFINE_PEHOOK("Function FortniteGame.FortPlayerPawn.ServerReviveFromDBNO", {
        auto* params    = static_cast<AFortPlayerPawn_ServerReviveFromDBNO_Params*>(Parameters);
        auto* dbnoPawn  = static_cast<APlayerPawn_Athena_C*>(Object);
        auto* dbnoPC    = static_cast<AFortPlayerControllerAthena*>(dbnoPawn->Controller);
        auto* instigPC  = static_cast<AFortPlayerControllerAthena*>(params->EventInstigator);

        if (instigPC && dbnoPawn && dbnoPC) {
            dbnoPawn->bIsDBNO = false;
            dbnoPawn->OnRep_IsDBNO();
            dbnoPC->ClientOnPawnRevived(instigPC);
            dbnoPawn->SetHealth(30.f);
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerAttemptInteract", {
        auto* params = static_cast<AFortPlayerController_ServerAttemptInteract_Params*>(Parameters);
        auto* pc     = static_cast<AFortPlayerControllerAthena*>(Object);

        if (params->ReceivingActor) {
            if (params->ReceivingActor->IsA(APlayerPawn_Athena_C::StaticClass())) {
                auto* dbno   = static_cast<APlayerPawn_Athena_C*>(params->ReceivingActor);
                auto* dbnoPC = static_cast<AFortPlayerControllerAthena*>(dbno->Controller);
                if (dbno && dbnoPC)
                    dbno->ReviveFromDBNO(pc);
            }
            if (params->ReceivingActor->IsA(ABuildingContainer::StaticClass())) {
                auto* container = static_cast<ABuildingContainer*>(params->ReceivingActor);
                container->bAlreadySearched = true;
                container->OnRep_bAlreadySearched();
            }
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerControllerZone.ClientOnPawnDied", {
        auto* params       = static_cast<AFortPlayerControllerZone_ClientOnPawnDied_Params*>(Parameters);
        auto* deadPC       = static_cast<AFortPlayerControllerAthena*>(Object);
        auto* deadPS       = static_cast<AFortPlayerStateAthena*>(deadPC->PlayerState);
        auto* gameState    = static_cast<AAthena_GameState_C*>(Game::GetWorld()->GameState);
        auto* gameMode     = static_cast<AFortGameModeAthena*>(gameState->AuthorityGameMode);
        int32 prevLeft     = gameState->PlayersLeft;

        if (params && deadPC) {
            auto* killerPS = static_cast<AFortPlayerStateAthena*>(params->DeathReport.KillerPlayerState);

            Spawners::SpawnActor<ABP_VictoryDrone_C>(deadPC->Pawn->K2_GetActorLocation())
                ->PlaySpawnOutAnim();

            FDeathInfo di;
            di.bDBNO         = false;
            di.DeathLocation = deadPC->Pawn->K2_GetActorLocation();
            di.Distance      = params->DeathReport.KillerPawn
                             ? params->DeathReport.KillerPawn->GetDistanceTo(deadPC->Pawn)
                             : 0.f;
            di.DeathCause      = Game::GetDeathCause(params->DeathReport);
            di.FinisherOrDowner = killerPS ? killerPS : deadPS;

            deadPS->DeathInfo = di;
            deadPS->OnRep_DeathInfo();

            if (killerPS) {
                if (auto* ctrl = static_cast<AFortPlayerControllerPvP*>(
                        params->DeathReport.KillerPawn->Controller))
                    ctrl->ClientReceiveKillNotification(killerPS, deadPS);

                killerPS->KillScore++;
                killerPS->TeamKillScore++;
                killerPS->ClientReportKill(deadPS);
                killerPS->OnRep_Kills();
            }

            deadPC->ForceNetUpdate();

            Game::GetMode()->OnPlayerKilled(deadPC);

            if (!Game::GetMode()->isRespawnEnabled() ||
                IsBadReadPtr(deadPC->NetConnection, 8))
            {
                gameState->PlayersLeft--;
                gameState->OnRep_PlayersLeft();
                gameState->PlayerArray.RemoveSingle(deadPC->NetPlayerIndex);
            }

            if (!Game::GetMode()->isRespawnEnabled() && killerPS) {
                if (killerPS) {
                    if (auto* killerPawn = static_cast<APlayerPawn_Athena_C*>(
                            killerPS->GetCurrentPawn()))
                    {
                        (void)killerPawn;
                    }
                }
            }

            if (prevLeft != 1 && gameState->PlayersLeft == 1 && Game::bStartedBus) {
                TArray<AFortPlayerPawn*> pawns;
                Game::GetFortKismet()->STATIC_GetAllFortPlayerPawns(Game::GetWorld(), &pawns);
                if (pawns.Num() > 0) {
                    auto* winner = pawns[0];
                    auto* ctrl   = static_cast<AFortPlayerControllerAthena*>(winner->Controller);
                    if (ctrl && !ctrl->bClientNotifiedOfWin) {
                        gameState->WinningPlayerName = ctrl->PlayerState->GetPlayerName();
                        gameState->OnRep_WinningPlayerName();
                        ctrl->PlayWinEffects();
                        ctrl->ClientNotifyWon();
                        ctrl->ClientGameEnded(winner, true);
                        gameMode->ReadyToEndMatch();
                        gameMode->EndMatch();
                    }
                }
                pawns.FreeArray();
            }
        } else {
            Platform::Log("[PS4GS][ERROR] ClientOnPawnDied params null\n");
        }
        return false;
    })


    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerPlayEmoteItem", {
        if (!Object->IsA(AFortPlayerControllerAthena::StaticClass()))
            return false;

        auto* pc     = static_cast<AFortPlayerControllerAthena*>(Object);
        auto* pawn   = static_cast<APlayerPawn_Athena_C*>(pc->Pawn);
        auto* params = static_cast<AFortPlayerController_ServerPlayEmoteItem_Params*>(Parameters);
        auto* anim   = static_cast<UFortAnimInstance*>(pawn->Mesh->GetAnimInstance());

        if (pc && !pc->IsInAircraft() && pawn && params->EmoteAsset && anim &&
            !anim->bIsJumping && !anim->bIsFalling)
        {
            if (params->EmoteAsset->IsA(UAthenaDanceItemDefinition::StaticClass())) {
                auto* emote   = static_cast<UAthenaDanceItemDefinition*>(params->EmoteAsset);
                auto* montage = emote->GetAnimationHardReference(pawn->CharacterBodyType,
                                                                  pawn->CharacterGender);
                if (montage) {
                    auto& repInfo   = pawn->RepAnimMontageInfo;
                    auto& replayInfo= pawn->ReplayRepAnimMontageInfo;
                    auto& partInfo  = pawn->RepCharPartAnimMontageInfo;
                    auto& localInfo = pawn->AbilitySystemComponent->LocalAnimMontageInfo;
                    auto* ability   = pawn->AbilitySystemComponent
                                         ->AllReplicatedInstancedAbilities.Num() > 0
                                     ? pawn->AbilitySystemComponent
                                           ->AllReplicatedInstancedAbilities[0]
                                     : nullptr;

                    float dur = anim->Montage_Play(montage, 1.f,
                                    static_cast<uint8>(EMontagePlayReturnType::Duration),
                                    0.f, true);
                    if (dur > 0.f) {
                        replayInfo.AnimMontage = montage;
                        localInfo.AnimMontage  = montage;
                        if (ability) localInfo.AnimatingAbility = ability;
                        localInfo.PlayBit = 1;

                        repInfo.AnimMontage   = montage;
                        repInfo.ForcePlayBit  = 1;
                        partInfo.PawnMontage  = montage;

                        if (ability) ability->CurrentMontage = montage;

                        bool stopped = anim->Montage_GetIsStopped(montage);
                        if (!stopped) {
                            repInfo.PlayRate  = anim->Montage_GetPlayRate(montage);
                            repInfo.Position  = anim->Montage_GetPosition(montage);
                            repInfo.BlendTime = anim->Montage_GetBlendTime(montage);
                        }
                        repInfo.IsStopped    = stopped;
                        repInfo.NextSectionID = 0;

                        pawn->OnRep_ReplicatedMovement();
                        pawn->OnRep_CharPartAnimMontageInfo();
                        pawn->OnRep_ReplicatedAnimMontage();
                        pawn->OnRep_RepAnimMontageStartSection();
                        pawn->OnRep_ReplayRepAnimMontageInfo();
                        pawn->ForceNetUpdate();
                    }
                }
            }
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerAttemptInventoryDrop", {
        auto* pc = static_cast<AFortPlayerControllerAthena*>(Object);
        if (pc && !pc->IsInAircraft())
            Inventory::OnDrop(pc, Parameters);
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerExecuteInventoryItem", {
        Inventory::EquipInventoryItem(static_cast<AFortPlayerControllerAthena*>(Object),
                                      *static_cast<FGuid*>(Parameters));
        return false;
    })

    DEFINE_PEHOOK("Function Engine.GameMode.ReadyToStartMatch", {
        if (!Game::bListening) {
            Game::OnReadyToStartMatch();
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortGameModeAthena.OnAircraftExitedDropZone", {
        if (Game::GetWorld() && Game::GetWorld()->NetDriver &&
            Game::GetWorld()->NetDriver->ClientConnections.Num() > 0)
        {
            auto& conns = Game::HostBeacon->NetDriver->ClientConnections;
            for (int i = 0; i < conns.Num(); i++) {
                auto* ctrl = static_cast<AFortPlayerControllerAthena*>(
                                 conns[i]->PlayerController);
                if (!ctrl || !ctrl->IsA(AFortPlayerControllerAthena::StaticClass()))
                    continue;
                if (static_cast<AFortPlayerState*>(ctrl->PlayerState)->bIsSpectator)
                    continue;
                if (ctrl->IsInAircraft())
                    ctrl->ServerAttemptAircraftJump(FRotator{});
            }
        }
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerPawn.ServerChoosePart", {
        return true; // suppress
    })

    DEFINE_PEHOOK("Function Engine.CheatManager.CheatScript", {
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerCheatAll", {
        return true; // suppress
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerReturnToMainMenu", {
        auto* pc = static_cast<AFortPlayerController*>(Object);
        pc->bIsDisconnecting = true;
        pc->ClientTravel(L"Frontend", ETravelType::TRAVEL_Absolute, false, FGuid{});
        return false;
    })

    DEFINE_PEHOOK("Function FortniteGame.FortPlayerController.ServerLoadingScreenDropped", {
        auto* pawn = static_cast<APlayerPawn_Athena_C*>(
                         static_cast<AFortPlayerController*>(Object)->Pawn);
        if (pawn && pawn->AbilitySystemComponent)
            Abilities::ApplyAbilities(pawn);
        return false;
    })

    DEFINE_PEHOOK("Function BP_VictoryDrone.BP_VictoryDrone_C.OnSpawnOutAnimEnded", {
        if (Object->IsA(ABP_VictoryDrone_C::StaticClass()))
            static_cast<ABP_VictoryDrone_C*>(Object)->K2_DestroyActor();
        return false;
    })

    DEFINE_PEHOOK("Function Engine.GameMode.Logout", {
        auto* pc = static_cast<AFortPlayerController*>(Object);
        if (pc) pc->bIsDisconnecting = true;
        return false;
    })

    Platform::Log("[PS4GS] Hooked %d UFunction(s)\n", (int)toHook.Num());
}

} // namespace UFunctionHooks

#undef DEFINE_PEHOOK
