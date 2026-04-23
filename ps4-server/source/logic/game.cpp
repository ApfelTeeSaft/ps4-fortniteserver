#include "game.h"
#include "../gamemodes/gamemodes.hpp"
#include "../hooks/native.h"
#include "../offsets/offsets.h"

namespace Game {

void Start() {
    GetPlayerController()->SwitchLevel(
        L"Athena_Terrain?game=/Game/Athena/Athena_GameMode.Athena_GameMode_C");
    bTraveled = true;
}

void OnReadyToStartMatch() {
    if (bListening) return;

    Platform::Log("[PS4GS] OnReadyToStartMatch - initializing server\n");

    auto* world    = GetWorld();
    auto* gameState = static_cast<AAthena_GameState_C*>(world->GameState);
    auto* gameMode  = static_cast<AFortGameModeAthena*>(world->AuthorityGameMode);

    gameState->bGameModeWillSkipAircraft  = true;
    gameState->AircraftStartTime          = 9999.9f;
    gameState->WarmupCountdownEndTime     = 99999.9f;
    gameState->GamePhase                  = EAthenaGamePhase::Warmup;
    gameState->OnRep_GamePhase(EAthenaGamePhase::None);

    gameMode->bDisableGCOnServerDuringMatch = true;
    gameMode->bAllowSpectateAfterDeath      = true;
    gameMode->bEnableReplicationGraph       = true;

    FName inProgress = GetKismetString()->STATIC_Conv_StringToName(L"InProgress");
    gameMode->MatchState = inProgress;
    gameMode->K2_OnSetMatchState(inProgress);

    Mode = new CurrentGameMode();

    gameMode->MinRespawnDelay = 5.f;
    gameMode->StartPlay();

    gameState->bReplicatedHasBegunPlay = true;
    gameState->OnRep_ReplicatedHasBegunPlay();
    gameMode->StartMatch();

    HostBeacon = Spawners::SpawnActor<AFortOnlineBeaconHost>();
    HostBeacon->ListenPort = 7776;

    if (!Native::OnlineBeaconHost::InitHost(HostBeacon)) {
        Platform::Log("[PS4GS][FATAL] Failed to initialize beacon host\n");
        return;
    }

    HostBeacon->NetDriverName              = FName(282);
    HostBeacon->NetDriver->NetDriverName   = FName(282);
    HostBeacon->NetDriver->World           = world;

    FString error;
    FURL listenURL;
    listenURL.Port = 7777;
    Native::NetDriver::InitListen(HostBeacon->NetDriver, world,
                                   listenURL, true, error);

    Native::ReplicationDriver::ServerReplicateActors =
        reinterpret_cast<decltype(Native::ReplicationDriver::ServerReplicateActors)>(
            HostBeacon->NetDriver->ReplicationDriver->Vtable[
                Offsets::VTable::ServerReplicateActors]);

    auto& policies = *reinterpret_cast<TMap<FObjectKey, EClassRepNodeMapping>*>(
        reinterpret_cast<uintptr_t>(HostBeacon->NetDriver->ReplicationDriver)
        + Offsets::Members::ClassRepNodePolicies);

    for (auto&& Pair : policies) {
        auto  key   = Pair.Key().ResolveObjectPtr();
        auto& value = Pair.Value();
        if (key == AFortInventory::StaticClass())
            value = EClassRepNodeMapping::RelevantAllConnections;
        if (key == AFortQuickBars::StaticClass())
            value = EClassRepNodeMapping::RelevantAllConnections;
    }

    world->NetDriver                          = HostBeacon->NetDriver;
    world->LevelCollections[0].NetDriver      = HostBeacon->NetDriver;
    world->LevelCollections[1].NetDriver      = HostBeacon->NetDriver;

    world->AuthorityGameMode->GameSession->MaxPlayers = 100;

    Native::OnlineBeacon::PauseBeaconRequests(HostBeacon, false);
    bListening = true;

    Platform::Log("[PS4GS] Listening for connections on port %d\n",
                  HostBeacon->ListenPort);
}

} // namespace Game
