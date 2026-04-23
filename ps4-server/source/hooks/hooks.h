#pragma once

#include "../sdk/sdk.h"
#include "native.h"
#include "ufunc_hooks.h"
#include "../logic/game.h"
#include "../gamemodes/base.hpp"
#include "../platform/platform.h"

#include "orbis_hookah.h"

namespace Hooks {

bool LocalPlayerSpawnPlayActor(ULocalPlayer*  Player,
                                const FString& URL,
                                FString&       OutError,
                                UWorld*        World)
{
    if (!Game::bTraveled)
        return Native::LocalPlayer::SpawnPlayActor(Player, URL, OutError, World);
    return true;
}

void TickFlush(UNetDriver* NetDriver, float DeltaSeconds) {
    if (!NetDriver) return;

    if (NetDriver->IsA(UIpNetDriver::StaticClass()) &&
        NetDriver->ClientConnections.Num() > 0 &&
        !NetDriver->ClientConnections[0]->InternalAck)
    {
        if (NetDriver->ReplicationDriver) {
            Native::ReplicationDriver::ServerReplicateActors(
                NetDriver->ReplicationDriver);
        }
    }

    Native::NetDriver::TickFlush(NetDriver, DeltaSeconds);
}

void* NetDebug(UObject*) { return nullptr; }

int64_t CollectGarbage(int64_t) { return 0; }

void WelcomePlayer(UWorld*, UNetConnection* conn) {
    Native::World::WelcomePlayer(Game::GetWorld(), conn);
}

uint64_t GetNetMode(UWorld*) { return NM_ListenServer; }

void World_NotifyControlMessage(UWorld*, UNetConnection* conn,
                                  uint8 msgType, void* bunch) {
    Native::World::NotifyControlMessage(Game::GetWorld(), conn, msgType, bunch);
}

uint8 KickPlayer(AGameSession*, APlayerController*, FText) { return 0; }

void* SeamlessTravelHandlerForWorld(UEngine* eng, UWorld*) {
    return Native::Engine::SeamlessTravelHandlerForWorld(eng, Game::GetWorld());
}

void GetPlayerViewPoint(APlayerController* pc, FVector* outLoc, FRotator* outRot) {
    if (pc && Game::HostBeacon &&
        Game::HostBeacon->NetDriver &&
        Game::HostBeacon->NetDriver->ClientConnections.Num() > 0)
    {
        AActor* target = pc->GetViewTarget();
        if (target) {
            if (outLoc) *outLoc = target->K2_GetActorLocation();
            if (outRot) *outRot = target->K2_GetActorRotation();
            return;
        }
    }
    Native::PlayerController::GetPlayerViewPoint(pc, outLoc, outRot);
}

uint8 Beacon_NotifyAcceptingConnection(AOnlineBeacon*) {
    return Native::World::NotifyAcceptingConnection(Game::GetWorld());
}

void Beacon_NotifyControlMessage(AOnlineBeaconHost*,
                                   UNetConnection* conn,
                                   uint8            msgType,
                                   int64_t*         bunch)
{
    switch (msgType) {
    case 4:
        conn->CurrentNetSpeed = 30000;
        return;

    case 5:
    {
        if (Game::GetWorld()->GameState->HasMatchStarted()) return;

        bunch[7] += (16 * 1024 * 1024);
        FString onlinePlatformName(L"");

        Native::NetConnection::ReceiveFString(bunch, conn->ClientResponse);
        Native::NetConnection::ReceiveFString(bunch, conn->RequestURL);
        Native::NetConnection::ReceiveUniqueIdRepl(bunch, conn->PlayerID);
        Native::NetConnection::ReceiveFString(bunch, onlinePlatformName);

        bunch[7] -= (16 * 1024 * 1024);

        Native::World::WelcomePlayer(Game::GetWorld(), conn);
        return;
    }

    case 15:
        break;
    }

    Native::World::NotifyControlMessage(Game::GetWorld(), conn, msgType, bunch);
}

APlayerController* SpawnPlayActor(UWorld*, UPlayer* NewPlayer,
                                    ENetRole RemoteRole, FURL& URL,
                                    void* UniqueId, FString& Error,
                                    uint8 NetPlayerIndex)
{
    auto* pc = static_cast<AFortPlayerControllerAthena*>(
        Native::World::SpawnPlayActor(Game::GetWorld(), NewPlayer,
                                      RemoteRole, URL, UniqueId, Error,
                                      NetPlayerIndex));
    NewPlayer->PlayerController = pc;
    Game::GetMode()->LoadJoiningPlayer(pc);
    pc->OverriddenBackpackSize = 100;
    return pc;
}

void InitNetworkHooks();

void ProcessEventHook(UObject* Object, UFunction* Function, void* Parameters) {
    if (!Game::bPlayButton) {
        static auto* playBtnFn = UObject::FindObject<UFunction>(
            "BndEvt__BP_PlayButton_K2Node_ComponentBoundEvent_1_"
            "CommonButtonClicked__DelegateSignature");
        if (Function == playBtnFn) {
            Game::bPlayButton = true;
            Platform::Log("[PS4GS] Play button pressed – starting game\n");
            Game::Start();
            InitNetworkHooks();
        }
    }

    if (Game::bTraveled) {
        for (int i = 0; i < UFunctionHooks::toHook.Num(); i++) {
            if (Function == UFunctionHooks::toHook[i]) {
                if (UFunctionHooks::toCall[i](Object, Parameters))
                    return;
                break;
            }
        }
    }

    ProcessEvent(Object, Function, Parameters);
}

void InitNetworkHooks() {
    using namespace Native;

    if (!Hookah::Hook(reinterpret_cast<void*>(World::WelcomePlayer),
                      reinterpret_cast<void*>(WelcomePlayer),
                      reinterpret_cast<void**>(&Native::World::WelcomePlayer)))
        Platform::Log("[PS4GS] Hook WelcomePlayer failed: %s\n", Hookah::GetLastError());

    if (!Hookah::Hook(reinterpret_cast<void*>(Actor::GetNetMode),
                      reinterpret_cast<void*>(GetNetMode),
                      reinterpret_cast<void**>(&Native::Actor::GetNetMode)))
        Platform::Log("[PS4GS] Hook GetNetMode failed: %s\n", Hookah::GetLastError());

    if (!Hookah::Hook(reinterpret_cast<void*>(World::NotifyControlMessage),
                      reinterpret_cast<void*>(World_NotifyControlMessage),
                      reinterpret_cast<void**>(&Native::World::NotifyControlMessage)))
        Platform::Log("[PS4GS] Hook World_NCM failed: %s\n", Hookah::GetLastError());

    if (!Hookah::Hook(reinterpret_cast<void*>(World::SpawnPlayActor),
                      reinterpret_cast<void*>(SpawnPlayActor),
                      reinterpret_cast<void**>(&Native::World::SpawnPlayActor)))
        Platform::Log("[PS4GS] Hook SpawnPlayActor failed: %s\n", Hookah::GetLastError());

    if (!Hookah::Hook(reinterpret_cast<void*>(OnlineBeaconHost::NotifyControlMessage),
                      reinterpret_cast<void*>(Beacon_NotifyControlMessage),
                      reinterpret_cast<void**>(&Native::OnlineBeaconHost::NotifyControlMessage)))
        Platform::Log("[PS4GS] Hook Beacon_NCM failed: %s\n", Hookah::GetLastError());

    if (!Hookah::Hook(reinterpret_cast<void*>(OnlineSession::KickPlayer),
                      reinterpret_cast<void*>(KickPlayer),
                      reinterpret_cast<void**>(&Native::OnlineSession::KickPlayer)))
        Platform::Log("[PS4GS] Hook KickPlayer failed: %s\n", Hookah::GetLastError());

    if (!Hookah::Hook(reinterpret_cast<void*>(GC::CollectGarbage),
                      reinterpret_cast<void*>(CollectGarbage),
                      reinterpret_cast<void**>(&Native::GC::CollectGarbage)))
        Platform::Log("[PS4GS] Hook CollectGarbage failed: %s\n", Hookah::GetLastError());

    Hookah::EnableAllHooks();
    Platform::Log("[PS4GS] Network hooks live\n");
}

inline bool RegisterAll() {
    bool ok = true;

    ok &= Hookah::Hook(
        reinterpret_cast<void*>(Native::NetDriver::TickFlush),
        reinterpret_cast<void*>(TickFlush),
        reinterpret_cast<void**>(&Native::NetDriver::TickFlush));

    ok &= Hookah::Hook(
        reinterpret_cast<void*>(Native::LocalPlayer::SpawnPlayActor),
        reinterpret_cast<void*>(LocalPlayerSpawnPlayActor),
        reinterpret_cast<void**>(&Native::LocalPlayer::SpawnPlayActor));

    {
        uintptr_t addr = Offsets_ScanOrFail("NetDebug",
                                             Offsets::Patterns::NetDebug);
        if (addr) {
            static void* (*s_OrigNetDebug)(void*) = nullptr;
            Hookah::Hook(reinterpret_cast<void*>(addr),
                         reinterpret_cast<void*>(NetDebug),
                         reinterpret_cast<void**>(&s_OrigNetDebug));
        }
    }

    ok &= Hookah::Hook(
        reinterpret_cast<void*>(ProcessEvent),
        reinterpret_cast<void*>(ProcessEventHook),
        reinterpret_cast<void**>(&ProcessEvent));

    ok &= Hookah::Hook(
        reinterpret_cast<void*>(Native::PlayerController::GetPlayerViewPoint),
        reinterpret_cast<void*>(GetPlayerViewPoint),
        reinterpret_cast<void**>(&Native::PlayerController::GetPlayerViewPoint));

    return ok;
}

} // namespace Hooks
