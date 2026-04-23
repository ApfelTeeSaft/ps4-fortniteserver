#pragma once
#include "basic_types.h"

class UClass;
class UFunction;
class UWorld;
class UGameInstance;
class UNetDriver;
class UNetConnection;
class AGameMode;
class AGameState;
class APlayerController;
class APlayerState;
class APlayerPawn_Athena_C;
class AFortPlayerController;
class AFortPlayerControllerAthena;
class UAnimMontage;
class AController;
class UCheatManager;
class UPlayer;
class ULocalPlayer;
class UConsole;

struct FUObjectItem {
    UObject* Object;
    int32           Flags;
    int32           ClusterRootIndex;
    int32           SerialNumber;
};

struct FChunkedFixedUObjectArray {
    FUObjectItem**  Objects;
    FUObjectItem*   PreAllocatedObjects;
    int32           MaxElements;
    int32           NumElements;
    int32           MaxChunks;
    int32           NumChunks;

    int32 Num() const { return NumElements; }

    UObject* GetByIndex(int32 i) const {
        if (i < 0 || i >= NumElements) return nullptr;
        constexpr int32 kChunkSize = 64 * 1024;
        int32 chunk  = i / kChunkSize;
        int32 within = i % kChunkSize;
        return Objects[chunk][within].Object;
    }
};

class UObject {
public:
    void**   Vtable          = nullptr;
    int32    ObjectFlags     = 0;
    int32    InternalIndex   = 0;
    UClass*  ClassPrivate    = nullptr;
    FName    NamePrivate;
    UObject* OuterPrivate    = nullptr;

    static FChunkedFixedUObjectArray* GObjects;

    bool IsA(UClass* cls) const;

    FString GetName() const;
    FString GetFullName() const;

    template<typename T>
    static T* FindObject(const char* name, int32 skip = 0) {
        if (!GObjects) return nullptr;
        int32 found = 0;
        for (int32 i = 0; i < GObjects->Num(); i++) {
            auto* obj = GObjects->GetByIndex(i);
            if (!obj) continue;
            FString full = obj->GetFullName();
            if (strstr(full.ToNarrow(), name)) {
                if (found++ == skip)
                    return static_cast<T*>(obj);
            }
        }
        return nullptr;
    }

    static UClass* FindClass(const char* name) {
        if (!GObjects) return nullptr;
        for (int32 i = 0; i < GObjects->Num(); i++) {
            auto* obj = GObjects->GetByIndex(i);
            if (!obj) continue;
            FString full = obj->GetFullName();
            if (strcmp(full.ToNarrow(), name) == 0)
                return reinterpret_cast<UClass*>(obj);
        }
        return nullptr;
    }
};

inline FChunkedFixedUObjectArray* UObject::GObjects = nullptr;

inline UObject* FWeakObjectPtr::Get() const {
    if (!UObject::GObjects || ObjectIndex < 0) return nullptr;
    auto* item = UObject::GObjects->GetByIndex(ObjectIndex);
    return item ? static_cast<UObject*>(item) : nullptr;
}

#define DECLARE_STATIC_CLASS(ue4name) \
    static UClass* StaticClass() { \
        static UClass* _s = nullptr; \
        if (!_s) _s = UObject::FindClass(ue4name); \
        return _s; \
    }

class UClass : public UObject {
public:
    UObject* CreateDefaultObject();
};

class UFunction : public UObject {
public:
    uint8   _pad_ufunc[0x90]; // skip to FunctionFlags
    uint32  FunctionFlags;
};

class UScriptStruct : public UObject {};

class UGameplayAbility : public UObject {
public:
    UAnimMontage* CurrentMontage = nullptr;
};

class UAnimMontage : public UObject {};

class UActorComponent : public UObject {
public:
    uint8 _pad[0x60];
};

class USceneComponent : public UActorComponent {};

class UAnimInstance : public UObject {
public:
    uint8 _pad_animinst[0x380 - 0x28];

    float Montage_Play(UAnimMontage*, float, uint8, float, bool) { return 0.f; }
    bool  Montage_GetIsStopped(UAnimMontage*) { return true; }
    float Montage_GetPlayRate(UAnimMontage*)  { return 1.f; }
    float Montage_GetPosition(UAnimMontage*)  { return 0.f; }
    float Montage_GetBlendTime(UAnimMontage*) { return 0.f; }
};

class USkeletalMeshComponent : public USceneComponent {
public:
    UAnimInstance* GetAnimInstance() {
        return nullptr;
    }
};

enum class EMontagePlayReturnType : uint8 { MontageLength = 0, Duration = 1 };

class UCharacterMovementComponent : public UActorComponent {
public:
    void SetMovementMode(EMovementMode mode, uint8 custom = 0);
};

class AActor : public UObject {
public:
    uint8 _pad_actor[0x100];

    bool  bReplicates            = false;
    bool  bOnlyRelevantToOwner   = false;
    bool  bReplicateMovement     = false;
    float NetCullDistanceSquared = 0.f;
    AActor* Owner                = nullptr;

    FVector K2_GetActorLocation();
    FRotator K2_GetActorRotation();
    FVector  GetActorForwardVector();
    FVector  GetActorRightVector();
    void     SetActorScale3D(FVector scale);
    bool     IsActorBeingDestroyed();
    bool     K2_DestroyActor();
    bool     K2_TeleportTo(const FVector& dest, const FRotator& rot);
    void     ForceNetUpdate();
    void     SetOwner(AActor* owner);
    float    GetDistanceTo(AActor* other);
    void     OnRep_Owner();
    void     OnRep_ReplicateMovement();
    void     OnRep_ReplicatedMovement();
};

class APawn : public AActor {
public:
    APlayerState* PlayerState = nullptr;
    AController*  Controller  = nullptr;

    bool bIsDBNO = false;

    void OnRep_IsDBNO();
};

class ACharacter : public APawn {
public:
    USkeletalMeshComponent* Mesh                = nullptr;
    UCharacterMovementComponent* CharacterMovement = nullptr;
};

class AController : public AActor {
public:
    APlayerState* PlayerState = nullptr;
    APawn*        Pawn        = nullptr;
};

class APlayerController : public AController {
public:
    APawn*         AcknowledgedPawn    = nullptr;
    UCheatManager* CheatManager        = nullptr;
    UNetConnection* NetConnection      = nullptr;
    uint8          NetPlayerIndex      = 0;
    UNetConnection* PendingSwapConnection = nullptr;
    UPlayer*       Player              = nullptr;

    void Possess(APawn* pawn);
    void ClientTravel(const wchar_t* url, ETravelType type, bool bSeamless, FGuid guid);
    void ClientSetRotation(FRotator rot, bool bResetCamera);
    void OnRep_Pawn();
    AActor* GetViewTarget();
    void SwitchLevel(const wchar_t* url);

    bool IsInAircraft() const { return false; }
};

class UPlayer : public UObject {
public:
    APlayerController* PlayerController = nullptr;
};

class UCheatManager : public UObject {};

class APlayerState : public AActor {
public:
    bool bIsSpectator = false;
    FString GetPlayerName() const;
};

class AGameState : public AActor {
public:
    AGameMode* AuthorityGameMode = nullptr;
    TArray<APlayerState*> PlayerArray;

    bool HasMatchStarted() const;
};

class AGameMode : public AActor {
public:
    AGameState*  GameState   = nullptr;
    class AGameSession* GameSession = nullptr;
    FName        MatchState;
    float        MinRespawnDelay = 0.f;

    void StartMatch();
    void EndMatch();
    void ReadyToEndMatch();
    void StartPlay();
    void ResetLevel();
    void K2_OnSetMatchState(FName state);
    void K2_OnSwapPlayerControllers(APlayerController* old_pc, APlayerController* new_pc);
};

class AGameSession : public AActor {
public:
    int32 MaxPlayers = 16;
};

class UWorld : public UObject {
public:
    uint8           _pad_world[0xB0];
    AGameMode*      AuthorityGameMode  = nullptr;
    AGameState*     GameState          = nullptr;
    UNetDriver*     NetDriver          = nullptr;
    UGameInstance*  OwningGameInstance = nullptr;

    struct FLevelCollection {
        UNetDriver* NetDriver = nullptr;
        uint8       _pad[0x50];
    };

    TArray<FLevelCollection> LevelCollections;
};

class UGameInstance : public UObject {
public:
    TArray<ULocalPlayer*> LocalPlayers;
};

class ULocalPlayer : public UPlayer {
public:
};

class UCanvas : public UObject {};

class UGameViewportClient : public UObject {
public:
    UWorld*   World          = nullptr;
    UConsole* ViewportConsole = nullptr;
};

class UConsole : public UObject {};

class UEngine : public UObject {
public:
    uint8 _pad_engine[0x460];
    UGameViewportClient* GameViewport = nullptr;
};

class UNetConnection : public UObject {
public:
    uint8           _pad_nc[0x100];
    APlayerController* PlayerController = nullptr;
    int32           CurrentNetSpeed     = 10000;
    bool            InternalAck         = false;
    uint8           ClientLoginState    = 0;
    FString         ClientResponse;
    FString         RequestURL;
    FUniqueNetIdRepl PlayerID;
};

class UNetDriver : public UObject {
public:
    uint8 _pad_nd[0xA0];
    TArray<UNetConnection*> ClientConnections;
    UNetConnection*         ServerConnection = nullptr;
    FName                   NetDriverName;
    UWorld*                 World            = nullptr;
    class UReplicationDriver* ReplicationDriver = nullptr;
};

class UIpNetDriver : public UNetDriver {
public:
    DECLARE_STATIC_CLASS("Class OnlineSubsystemUtils.IpNetDriver")
};

class UReplicationDriver : public UObject {
public:
    void** Vtable = nullptr; // vtable at offset 0
};

class UAbilitySystemComponent : public UActorComponent {
public:
    uint8 _pad_asc[0x200];

    FActivatableAbilitySet ActivatableAbilities;

    struct FAbilityLocalAnimMontageInfo {
        UAnimMontage*     AnimMontage         = nullptr;
        UGameplayAbility* AnimatingAbility    = nullptr;
        uint8             PlayBit             = 0;
    } LocalAnimMontageInfo;

    TArray<UGameplayAbility*> AllReplicatedInstancedAbilities;

    void ClientActivateAbilityFailed(FGameplayAbilitySpecHandle handle, int16 predKey);
    void RemoveActiveGameplayEffectBySourceEffect(UClass* effect, UAbilitySystemComponent* src, int32 stacksToRemove);
};
