#pragma once

#include "../logic/game.h"
#include "../logic/teams.h"
#include "../logic/inventory.h"
#include "../logic/abilities.h"
#include "../logic/spawners.h"

class IGameModeBase {
public:
    virtual void OnPlayerJoined(AFortPlayerControllerAthena*) = 0;
    virtual void OnPlayerKilled(AFortPlayerControllerAthena*) = 0;
    virtual ~IGameModeBase() = default;
};

class AbstractGameModeBase : protected IGameModeBase {
public:
    AbstractGameModeBase(const char* playlistName,
                          bool bRespawn   = false,
                          int  maxTeamSz  = 1,
                          bool bRegen     = false,
                          bool bRejoin    = false)
        : bRespawnEnabled(bRespawn)
        , bRegenEnabled(bRegen)
        , bRejoinEnabled(bRejoin)
        , maxHealth(100)
        , maxShield(100)
    {
        BasePlaylist = UObject::FindObject<UFortPlaylistAthena>(playlistName);
        if (BasePlaylist)
            BasePlaylist->bNoDBNO = (maxTeamSz > 1);

        if (bRespawn && BasePlaylist) {
            BasePlaylist->FriendlyFireType = EFriendlyFireType::On;
            BasePlaylist->RespawnLocation  = EAthenaRespawnLocation::Air;
            BasePlaylist->RespawnType      = EAthenaRespawnType::InfiniteRespawn;
        }

        auto* gs = static_cast<AAthena_GameState_C*>(Game::GetWorld()->GameState);
        if (BasePlaylist) {
            gs->CurrentPlaylistId   = BasePlaylist->PlaylistId;
            gs->CurrentPlaylistData = BasePlaylist;
            gs->OnRep_CurrentPlaylistId();
            gs->OnRep_CurrentPlaylistData();
        }

        Teams = new PlayerTeams(maxTeamSz);
    }

    ~AbstractGameModeBase() override {
        Game::GetWorld()->AuthorityGameMode->ResetLevel();
        delete Teams;
    }

    bool isRespawnEnabled() const { return bRespawnEnabled; }

    void LoadJoiningPlayer(AFortPlayerControllerAthena* ctrl) {
        if (Game::bStartedBus && !bRejoinEnabled) {
            Game::KickController(ctrl,
                L"The match has already started, please try again later.");
            return;
        }

        Platform::Log("[PS4GS][GameMode] Initializing joining player: %s\n",
                      ctrl->PlayerState->GetPlayerName().ToNarrow());

        FTransform start = Game::GetPlayerStart(ctrl);
        auto* pawn = static_cast<APlayerPawn_Athena_C*>(
            Spawners::SpawnActor(APlayerPawn_Athena_C::StaticClass(),
                                  start, ctrl));
        if (!pawn) {
            Platform::Log("[PS4GS][ERROR] Failed to spawn pawn for joining player\n");
            return;
        }

        pawn->Owner  = ctrl;
        pawn->OnRep_Owner();
        pawn->NetCullDistanceSquared = 0.f;

        ctrl->Pawn            = pawn;
        ctrl->AcknowledgedPawn = pawn;
        ctrl->OnRep_Pawn();
        ctrl->Possess(pawn);

        pawn->HealthSet->Health.Minimum       = 0.f;
        pawn->HealthSet->CurrentShield.Minimum = 0.f;
        pawn->SetMaxHealth(static_cast<float>(maxHealth));
        pawn->SetMaxShield(static_cast<float>(maxShield));
        pawn->bCanBeDamaged = Game::bStartedBus;

        ctrl->bIsDisconnecting            = false;
        ctrl->bHasClientFinishedLoading   = true;
        ctrl->bHasServerFinishedLoading   = true;
        ctrl->bHasInitiallySpawned        = true;
        ctrl->OnRep_bHasServerFinishedLoading();

        auto* ps = static_cast<AFortPlayerStateAthena*>(ctrl->PlayerState);
        ps->bHasFinishedLoading  = true;
        ps->bHasStartedPlaying   = true;
        ps->OnRep_bHasStartedPlaying();

        auto* gi = static_cast<UFortGameInstance*>(Game::GetWorld()->OwningGameInstance);
        if (gi && gi->RegisteredPlayers.Num() > 0) {
            auto* info = gi->RegisteredPlayers[0];
            if (info && info->AthenaMenuHeroDef) {
                ps->HeroType = info->AthenaMenuHeroDef->GetHeroTypeBP();
                ps->OnRep_HeroType();

                static auto* head = UObject::FindObject<UCustomCharacterPart>(
                    "CustomCharacterPart F_Med_Head1.F_Med_Head1");
                static auto* body = UObject::FindObject<UCustomCharacterPart>(
                    "CustomCharacterPart F_Med_Soldier_01.F_Med_Soldier_01");

                ps->CharacterParts[static_cast<int>(EFortCustomPartType::Head)] = head;
                ps->CharacterParts[static_cast<int>(EFortCustomPartType::Body)] = body;
                ps->OnRep_CharacterParts();
            }
        }

        Inventory::Init(ctrl);
        {
            auto wids = GetPlaylistLoadout();
            Inventory::EquipLoadout(ctrl, wids.data,
                                    static_cast<int>(wids.count));
        }
        Abilities::ApplyAbilities(pawn);

        auto* drone = Spawners::SpawnActor<ABP_VictoryDrone_C>(
                          ctrl->K2_GetActorLocation());
        if (drone) {
            drone->InitDrone();
            drone->TriggerPlayerSpawnEffects();
        }

        OnPlayerJoined(ctrl);
    }

    void OnPlayerJoined(AFortPlayerControllerAthena*) override {}

    void OnPlayerKilled(AFortPlayerControllerAthena* ctrl) override {
        if (!ctrl || !bRespawnEnabled ||
            Game::IsCurrentlyDisconnecting(ctrl->NetConnection)) return;

        Platform::Log("[PS4GS][GameMode] Respawning %s\n",
                      ctrl->PlayerState->GetPlayerName().ToNarrow());

        FVector rpos = ctrl->Pawn
                     ? ctrl->Pawn->K2_GetActorLocation() + FVector{0, 0, 3000}
                     : FVector{10000, 10000, 10000};

        LoadKilledPlayer(ctrl, rpos);
        ctrl->RespawnPlayerAfterDeath();

        if (ctrl->Pawn->K2_TeleportTo(rpos, FRotator{})) {
            static_cast<ACharacter*>(ctrl->Pawn)->CharacterMovement->SetMovementMode(
                EMovementMode::MOVE_Custom, 4);
        } else {
            Platform::Log("[PS4GS][ERROR] Failed to teleport %s\n",
                          ctrl->PlayerState->GetPlayerName().ToNarrow());
        }
    }

    void InitPawn(AFortPlayerControllerAthena* ctrl,
                  const FVector& loc       = FVector{1250, 1818, 3284},
                  const FQuat&   rotation  = FQuat{},
                  bool           resetParts = false)
    {
        if (ctrl->Pawn) ctrl->Pawn->K2_DestroyActor();

        FTransform tf;
        tf.Translation = loc;
        tf.Scale3D     = FVector{1, 1, 1};
        tf.Rotation    = rotation;

        auto* pawn = static_cast<APlayerPawn_Athena_C*>(
            Spawners::SpawnActor(APlayerPawn_Athena_C::StaticClass(), tf, ctrl));

        ctrl->Pawn            = pawn;
        ctrl->AcknowledgedPawn = pawn;
        pawn->Owner           = ctrl;
        pawn->OnRep_Owner();
        ctrl->OnRep_Pawn();
        ctrl->Possess(pawn);

        pawn->SetMaxHealth(static_cast<float>(maxHealth));
        pawn->SetMaxShield(static_cast<float>(maxShield));

        if (!bRegenEnabled && pawn->AbilitySystemComponent) {
            auto* asc = pawn->AbilitySystemComponent;
            asc->RemoveActiveGameplayEffectBySourceEffect(
                pawn->HealthRegenDelayGameplayEffect,  asc, 1);
            asc->RemoveActiveGameplayEffectBySourceEffect(
                pawn->HealthRegenGameplayEffect,       asc, 1);
            asc->RemoveActiveGameplayEffectBySourceEffect(
                pawn->ShieldRegenDelayGameplayEffect,  asc, 1);
            asc->RemoveActiveGameplayEffectBySourceEffect(
                pawn->ShieldRegenGameplayEffect,       asc, 1);
            pawn->HealthRegenDelayGameplayEffect  = nullptr;
            pawn->HealthRegenGameplayEffect       = nullptr;
            pawn->ShieldRegenDelayGameplayEffect  = nullptr;
            pawn->ShieldRegenGameplayEffect       = nullptr;
        }

        pawn->HealthSet->Health.Minimum       = 0.f;
        pawn->HealthSet->CurrentShield.Minimum = 0.f;
        pawn->bReplicateMovement              = true;
        pawn->OnRep_ReplicateMovement();

        if (resetParts) {
            auto* gi = static_cast<UFortGameInstance*>(
                Game::GetWorld()->OwningGameInstance);
            if (gi && gi->RegisteredPlayers.Num() > 0) {
                auto* info = gi->RegisteredPlayers[0];
                auto* ps   = static_cast<AFortPlayerStateAthena*>(ctrl->PlayerState);
                if (info && info->AthenaMenuHeroDef) {
                    ps->HeroType = info->AthenaMenuHeroDef->GetHeroTypeBP();
                    ps->OnRep_HeroType();
                    static auto* head = UObject::FindObject<UCustomCharacterPart>(
                        "CustomCharacterPart F_Med_Head1.F_Med_Head1");
                    static auto* body = UObject::FindObject<UCustomCharacterPart>(
                        "CustomCharacterPart F_Med_Soldier_01.F_Med_Soldier_01");
                    ps->CharacterParts[static_cast<int>(EFortCustomPartType::Head)] = head;
                    ps->CharacterParts[static_cast<int>(EFortCustomPartType::Body)] = body;
                }
            }
        }

        Inventory::Update(ctrl);
        Abilities::ApplyAbilities(pawn);
    }

protected:
    PlayerTeams* Teams = nullptr;

    struct LoadoutView {
        UFortWeaponRangedItemDefinition** data;
        int count;
    };

    virtual LoadoutView GetPlaylistLoadout() {
        static UFortWeaponRangedItemDefinition* kDefaultLoadout[6] = {};
        static bool loaded = false;
        if (!loaded) {
            loaded = true;
            kDefaultLoadout[0] = Game::FindWID("WID_Harvest_Pickaxe_Athena_C_T01");
            kDefaultLoadout[1] = Game::FindWID("WID_Shotgun_Standard_Athena_UC_Ore_T03");
            kDefaultLoadout[2] = Game::FindWID("WID_Shotgun_Standard_Athena_UC_Ore_T03");
            kDefaultLoadout[3] = Game::FindWID("WID_Assault_AutoHigh_Athena_SR_Ore_T03");
            kDefaultLoadout[4] = Game::FindWID("WID_Sniper_BoltAction_Scope_Athena_R_Ore_T03");
            kDefaultLoadout[5] = Game::FindWID("Athena_Shields");
        }
        return { kDefaultLoadout, 6 };
    }

private:
    void LoadKilledPlayer(AFortPlayerControllerAthena* ctrl,
                          const FVector& spawnLoc = FVector{500, 500, 500})
    {
        if (!bRespawnEnabled) return;

        if (ctrl->Pawn) ctrl->Pawn->K2_DestroyActor();
        InitPawn(ctrl, spawnLoc);
        ctrl->ActivateSlot(EFortQuickBars::Primary, 0, 0, true);

        bool bFound = false;
        auto entry = Inventory::FindItemInInventory<UFortWeaponMeleeItemDefinition>(
                         ctrl, bFound);
        if (bFound)
            Inventory::EquipInventoryItem(ctrl, entry.ItemGuid);

        Platform::Log("[PS4GS][GameMode] Re-initializing killed player: %s\n",
                      ctrl->PlayerState->GetPlayerName().ToNarrow());
    }

    int  maxHealth;
    int  maxShield;
    bool bRespawnEnabled;
    bool bRegenEnabled;
    bool bRejoinEnabled;
    UFortPlaylistAthena* BasePlaylist = nullptr;
};
