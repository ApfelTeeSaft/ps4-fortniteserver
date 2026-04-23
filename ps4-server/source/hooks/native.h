#pragma once

#include "../sdk/sdk.h"
#include "../offsets/offsets.h"
#include "../platform/platform.h"

uintptr_t Offsets_ScanOrFail(const char* name, const char* pattern,
                              bool bRelative = false, int relOffset = 0);

#define RESOLVE_FN(ns_member, patternName, bRel, relOff) do { uintptr_t _a = Offsets_ScanOrFail(#ns_member, Offsets::Patterns::patternName, (bRel), (relOff)); if (!_a) return false; AddressToFunction(_a, ns_member); } while (0)

namespace Native {

namespace Actor {
    inline int64_t (*GetNetMode)(int64_t* world);
}

namespace PlayerController {
    inline void (*GetPlayerViewPoint)(APlayerController* pc,
                                      FVector*           outLoc,
                                      FRotator*          outRot);
}

namespace LocalPlayer {
    inline bool (*SpawnPlayActor)(ULocalPlayer*  player,
                                  const FString& url,
                                  FString&       outError,
                                  UWorld*        world);
}

namespace GC {
    inline int64_t (*CollectGarbage)(int64_t flags);
}

namespace AbilitySystemComponent {
    inline FGameplayAbilitySpecHandle* (*GiveAbility)(
        UAbilitySystemComponent*    self,
        FGameplayAbilitySpecHandle* outHandle,
        FGameplayAbilitySpec        inSpec);

    inline bool (*InternalTryActivateAbility)(
        UAbilitySystemComponent*    self,
        FGameplayAbilitySpecHandle  handle,
        FPredictionKey              predKey,
        UGameplayAbility**          outInstancedAbility,
        void*                       onEndedDelegate,
        FGameplayEventData*         triggerEventData);

    inline void (*MarkAbilitySpecDirty)(UAbilitySystemComponent* self,
                                        FGameplayAbilitySpec&     spec);
}

namespace NetDriver {
    inline void (*TickFlush)(UNetDriver* driver, float deltaSeconds);

    inline bool (*IsLevelInitializedForActor)(UNetDriver*    driver,
                                               AActor*        actor,
                                               UNetConnection* conn);

    inline bool (*InitListen)(UObject*  driver,
                               void*     notify,
                               FURL&     localURL,
                               bool      bReuseAddr,
                               FString&  error);
}

namespace ReplicationDriver {
    inline void (*ServerReplicateActors)(UReplicationDriver* driver);
}

namespace NetConnection {
    inline void (*ReceiveFString)(void* bunch, FString& str);
    inline void (*ReceiveUniqueIdRepl)(void* bunch, FUniqueNetIdRepl& id);
    inline FString (*LowLevelGetRemoteAddress)(UNetConnection* conn, bool appendPort);
}

namespace OnlineSession {
    inline uint8 (*KickPlayer)(AGameSession* session,
                                APlayerController* pc,
                                FText reason);
}

namespace OnlineBeacon {
    inline void (*PauseBeaconRequests)(AOnlineBeacon* beacon, bool bPause);
    inline uint8 (*NotifyAcceptingConnection)(AOnlineBeacon* beacon);
}

namespace OnlineBeaconHost {
    inline bool (*InitHost)(AOnlineBeaconHost* beacon);
    inline void (*NotifyControlMessage)(AOnlineBeaconHost* host,
                                        UNetConnection*    conn,
                                        uint8              msgType,
                                        void*              bunch);
}

namespace World {
    inline void (*RemoveNetworkActor)(UWorld* world, AActor* actor);
    inline void (*WelcomePlayer)(UWorld* world, UNetConnection* conn);
    inline void (*NotifyControlMessage)(UWorld*        world,
                                        UNetConnection* conn,
                                        uint8          msgType,
                                        void*          bunch);
    inline APlayerController* (*SpawnPlayActor)(UWorld*        world,
                                                 UPlayer*       player,
                                                 ENetRole       remoteRole,
                                                 FURL&          url,
                                                 void*          uniqueId,
                                                 FString&       error,
                                                 uint8          netPlayerIndex);
    inline uint8 (*NotifyAcceptingConnection)(UWorld* world);
}

namespace Engine {
    inline void* (*SeamlessTravelHandlerForWorld)(UEngine* engine, UWorld* world);
}

namespace GameViewportClient {
    inline void (*PostRender)(UGameViewportClient* self, UCanvas* canvas);
}

inline UFortEngine* GetEngine() {
    static auto eng = UObject::FindObject<UFortEngine>("FortEngine_");
    return eng;
}


inline bool InitializeAll() {
    Imagebase = Platform::GetImageBase();
    Platform::Log("[PS4GS] Image base: 0x%llx  size: 0x%zx\n",
                  (unsigned long long)Imagebase, Platform::GetImageSize());

    // GObjects (RIP-relative lea at offset 3)
    {
        uintptr_t a = Offsets_ScanOrFail("GObjects",
                                          Offsets::Patterns::GObjects,
                                          true, 3);
        if (!a) return false;
        UObject::GObjects = reinterpret_cast<FChunkedFixedUObjectArray*>(a);
    }

    // FMemory allocators
    RESOLVE_FN(FMemory_Free,    Free,    false, 0);
    RESOLVE_FN(FMemory_Realloc, Realloc, false, 0);
    RESOLVE_FN(FMemory_Malloc,  Malloc,  false, 0);

    // FName -> string
    RESOLVE_FN(FNameToString, FNameToString, false, 0);

    // Network
    RESOLVE_FN(NetDriver::TickFlush,           TickFlush,           false, 0);
    RESOLVE_FN(NetDriver::InitListen,          InitListen,          false, 0);
    RESOLVE_FN(World::WelcomePlayer,           WelcomePlayer,       false, 0);
    RESOLVE_FN(World::SpawnPlayActor,          SpawnPlayActor,      false, 0);
    RESOLVE_FN(World::NotifyControlMessage,    World_NotifyControlMessage, false, 0);
    RESOLVE_FN(LocalPlayer::SpawnPlayActor,    LocalPlayerSpawnPlayActor, false, 0);

    // Net connection helpers
    RESOLVE_FN(NetConnection::ReceiveFString,     ReceiveFString,     false, 0);
    RESOLVE_FN(NetConnection::ReceiveUniqueIdRepl,ReceiveUniqueIdRepl,false, 0);

    // Beacon
    RESOLVE_FN(OnlineBeaconHost::InitHost,              InitHost,                   false, 0);
    RESOLVE_FN(OnlineBeaconHost::NotifyControlMessage,  Beacon_NotifyControlMessage,false, 0);
    RESOLVE_FN(OnlineBeacon::PauseBeaconRequests,       PauseBeaconRequests,        false, 0);

    // Misc
    RESOLVE_FN(OnlineSession::KickPlayer,              KickPlayer,          false, 0);
    RESOLVE_FN(Actor::GetNetMode,                      GetNetMode,          false, 0);
    RESOLVE_FN(GameViewportClient::PostRender,         PostRender,          false, 0);
    RESOLVE_FN(PlayerController::GetPlayerViewPoint,   GetPlayerViewPoint,  false, 0);

    // Abilities
    RESOLVE_FN(AbilitySystemComponent::GiveAbility,               GiveAbility,               false, 0);
    RESOLVE_FN(AbilitySystemComponent::InternalTryActivateAbility,InternalTryActivateAbility, false, 0);
    RESOLVE_FN(AbilitySystemComponent::MarkAbilitySpecDirty,      MarkAbilitySpecDirty,       false, 0);

    // GC (encoded as a relative call: E8 ... -> resolve with bRelative=true, offset=1)
    RESOLVE_FN(GC::CollectGarbage, CollectGarbage, true, 1);

    // ProcessEvent comes from the vtable of the UFortEngine object.
    auto* eng = GetEngine();
    if (!eng) {
        Platform::Log("[PS4GS][FATAL] Failed to find UFortEngine\n");
        return false;
    }
    // Windows vtable index 0x40; verify this for PS4.
    ProcessEvent = reinterpret_cast<decltype(ProcessEvent)>(
        eng->Vtable[Offsets::VTable::ProcessEvent]);

    Platform::Log("[PS4GS] Native::InitializeAll() complete\n");
    return true;
}

} // namespace Native

#undef RESOLVE_FN
