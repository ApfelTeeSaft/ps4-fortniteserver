#pragma once
#include "ue4_core.h"

enum class EFortTeam : uint8 {
    Invalid   = 0,
    Spectator = 1,
    Team1     = 2,
    Team2, Team3, Team4, Team5, Team6, Team7, Team8,
    Team9, Team10, Team11, Team12, Team13, Team14, Team15, Team16,
    // 50v50 teams
    Blue = 2, Orange = 3,
};

enum class EFortQuickBars : uint8 {
    Primary   = 0,
    Secondary = 1,
    Creative  = 2,
};

enum class EFortBuildingType : uint8 {
    Wall  = 0,
    Floor = 1,
    Door  = 2,
    Stair = 3,
    Roof  = 4,
};

enum class EAthenaGamePhase : uint8 {
    None     = 0,
    Setup    = 1,
    Warmup   = 2,
    Aircraft = 3,
    Deploy   = 4,
    Ingame   = 5,
    Endgame  = 6,
};

enum class EFriendlyFireType : uint8 {
    Off = 0,
    On  = 1,
};

enum class EAthenaRespawnLocation : uint8 {
    None = 0,
    Air  = 1,
};

enum class EAthenaRespawnType : uint8 {
    None            = 0,
    InfiniteRespawn = 1,
};

enum class EClassRepNodeMapping : uint8 {
    NotRouted            = 0,
    RelevantAllConnections,
    Spatialize_Static,
    Spatialize_Dynamic,
    Spatialize_Dormancy,
};

enum class EDynamicBuildingPlacementType : uint8 {
    None = 0,
    DestroyAnythingThatCollides,
};

enum class EFortCustomPartType : uint8 {
    Head    = 0,
    Body    = 1,
    Hat     = 2,
    Backpack,
    Charm,
    Face,
    NumTypes,
};

class UFortInventory;

class AFortPlayerStateZone;

class UFortItemDefinition : public UObject {};
class UFortWorldItemDefinition : public UFortItemDefinition {
public:
    UObject* CreateTemporaryItemInstanceBP(int32 count, int32 worldLevel);
};
class UFortWeaponItemDefinition : public UFortWorldItemDefinition {
public:
    UClass* GetWeaponActorClass() { return nullptr; } // virtual
    DECLARE_STATIC_CLASS("Class FortniteGame.FortWeaponItemDefinition")
};
class UFortWeaponRangedItemDefinition : public UFortWeaponItemDefinition {
public:
    FName Name;
    DECLARE_STATIC_CLASS("Class FortniteGame.FortWeaponRangedItemDefinition")
};
class UFortWeaponMeleeItemDefinition : public UFortWeaponItemDefinition {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortWeaponMeleeItemDefinition")
};
class UFortBuildingItemDefinition : public UFortWorldItemDefinition {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortBuildingItemDefinition")
};
class UFortTrapItemDefinition : public UFortWorldItemDefinition {
public:
    UClass* GetBlueprintClass() { return nullptr; } // virtual
    DECLARE_STATIC_CLASS("Class FortniteGame.FortTrapItemDefinition")
};
class UFortDecoItemDefinition : public UFortWorldItemDefinition {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortDecoItemDefinition")
};
class UFortAmmoItemDefinition : public UFortWorldItemDefinition {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortAmmoItemDefinition")
};
class UFortResourceItemDefinition : public UFortWorldItemDefinition {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortResourceItemDefinition")
};
class UFortEditToolItemDefinition : public UFortWeaponItemDefinition {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortEditToolItemDefinition")
};

struct FFortItemEntry {
    UFortItemDefinition* ItemDefinition = nullptr;
    FGuid                ItemGuid;
    int32                Count         = 0;
    int32                LoadedAmmo    = 0;
};

class UFortWorldItem : public UObject {
public:
    FFortItemEntry ItemEntry;
    UFortInventory* OwnerInventory = nullptr;

    void SetOwningControllerForTemporaryItem(AFortPlayerController*);
    UFortItemDefinition* GetItemDefinitionBP();
    FGuid GetItemGuid() const { return ItemEntry.ItemGuid; }
    int32 GetLoadedAmmo() const { return ItemEntry.LoadedAmmo; }
};

struct FFortItemList {
    TArray<FFortItemEntry>   ReplicatedEntries;
    TArray<UFortWorldItem*>  ItemInstances;

    void MarkArrayDirty() {}
    void MarkItemDirty(FFortItemEntry& e) {}
};

class UFortInventory : public UObject {
public:
    FFortItemList Inventory;
    bool bRequiresLocalUpdate = false;

    void HandleInventoryLocalUpdate();
    void ForceNetUpdate();
};

struct FFortQuickBarSlot {
    TArray<FGuid> Items;
};

struct FFortQuickBar {
    TArray<FFortQuickBarSlot> Slots;
    int32                     CurrentFocusedSlot = 0;
};

class AFortQuickBars : public AActor {
public:
    FFortQuickBar PrimaryQuickBar;
    FFortQuickBar SecondaryQuickBar;

    void ServerAddItemInternal(const FGuid& guid, EFortQuickBars bars, int32 slot);
    void ServerRemoveItemInternal(const FGuid& guid, bool bIgnoreIndexError, bool bForceRemove);
    void ServerActivateSlotInternal(EFortQuickBars bars, int32 slot, int32 subSlot, bool bForceEquip);
    void EmptySlot(EFortQuickBars bars, int32 slot);
    void OnRep_PrimaryQuickBar();
    void OnRep_SecondaryQuickBar();
    void ForceNetUpdate();

    DECLARE_STATIC_CLASS("Class FortniteGame.FortQuickBars")
};

class AFortInventory : public AActor {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortInventory")
};

class AFortPlayerTeam : public UObject {
public:
    EFortTeam          Team        = EFortTeam::Invalid;
    TArray<AController*> TeamMembers;
};

struct FPickupLocationData {
    AActor* PickupTarget = nullptr;
    AActor* ItemOwner    = nullptr;
    float   FlyTime      = 0.f;
};

class AFortPickup : public AActor {
public:
    FFortItemEntry    PrimaryPickupItemEntry;
    bool              bPickedUp          = false;
    bool              bTossedFromContainer = false;
    FPickupLocationData PickupLocationData;
    TArray<FFortItemEntry> MultiItemPickupEntries;

    void OnRep_PrimaryPickupItemEntry();
    void OnRep_PickupLocationData();
    void OnRep_bPickedUp();
    void OnRep_TossedFromContainer();
    void TossPickup(FVector loc, APawn* launcher, float throwPower, bool bRandomDir);

    DECLARE_STATIC_CLASS("Class FortniteGame.FortPickup")
};

class ABuildingActor : public AActor {
public:
    EFortBuildingType BuildingType = EFortBuildingType::Wall;
    EFortTeam         Team         = EFortTeam::Invalid;
    bool bIsInitiallyBuilding      = false;
    class UFortAbilitySet* AbilitySet = nullptr;
    EDynamicBuildingPlacementType DynamicBuildingPlacementType = EDynamicBuildingPlacementType::None;

    bool IsA(UClass*) const;
    void InitializeKismetSpawnedBuildingActor(ABuildingActor* actor, AFortPlayerController* pc);
    void SilentDie();
    bool IsStructurallySupported();
    float GetHealthPercent();
    float GetMaxHealth();
    void ForceBuildingHealth(float hp);
    void SetMirrored(bool bMirrored);
    void OnRep_EditingPlayer();
    void RepairBuilding(AFortPlayerController* pc, float repairAmount);
};

class ABuildingSMActor : public ABuildingActor {
public:
    AFortPlayerStateZone* EditingPlayer = nullptr;
    bool bMirrored = false;

    DECLARE_STATIC_CLASS("Class FortniteGame.BuildingSMActor")
};

class ABuildingContainer : public ABuildingActor {
public:
    bool bAlreadySearched = false;
    void OnRep_bAlreadySearched();

    DECLARE_STATIC_CLASS("Class FortniteGame.BuildingContainer")
};

class ABuildingTrap : public ABuildingActor {
public:
    UFortTrapItemDefinition* TrapData    = nullptr;
    ABuildingActor*          AttachedTo  = nullptr;
    void OnRep_AttachedTo();
};

class UFortAbilitySet : public UObject {
public:
    TArray<UClass*> GameplayAbilities;
};

class AFortDecoTool : public AActor {
public:
    UFortItemDefinition* ItemDefinition = nullptr;
};

class AFortPlayerState : public APlayerState {
public:
    EFortTeam         TeamIndex  = EFortTeam::Invalid;
    AFortPlayerTeam*  PlayerTeam = nullptr;
    uint32            SquadId    = 0;
    bool              bHasFinishedLoading  = false;
    bool              bHasStartedPlaying   = false;

    void OnRep_SquadId();
    void OnRep_PlayerTeam();
    void OnRep_bHasStartedPlaying();
    void OnRep_MapIndicatorPos();
};

class UCustomCharacterPart;

class AFortPlayerStateAthena : public AFortPlayerState {
public:
    FDeathInfo DeathInfo;
    UCustomCharacterPart* CharacterParts[static_cast<int>(EFortCustomPartType::NumTypes)] = {};
    class UFortHeroType*   HeroType         = nullptr;
    int32                  KillScore        = 0;
    int32                  TeamKillScore    = 0;

    UObject* GetCurrentPawn();
    void OnRep_DeathInfo();
    void OnRep_CharacterParts();
    void OnRep_HeroType();
    void OnRep_Kills();
    void ClientReportKill(AFortPlayerState* deadPlayer);
};

class AFortPlayerStateZone : public AFortPlayerStateAthena {};

class AFortPlayerController : public APlayerController {
public:
    UFortInventory* WorldInventory = nullptr;
    AFortQuickBars* QuickBars      = nullptr;
    bool            bIsDisconnecting          = false;
    bool            bHasClientFinishedLoading = false;
    bool            bHasServerFinishedLoading = false;
    bool            bHasInitiallySpawned      = false;

    void HandleWorldInventoryLocalUpdate();
    void OnRep_QuickBar();
    void ForceUpdateQuickbar(EFortQuickBars bars);
    void ActivateSlot(EFortQuickBars bars, int32 slot, int32 subSlot, bool bForceEquip);
    FString GetGameAccountId();
    void ServerKickPlayer(FString accountId, FText reason);
    void OnRep_bHasServerFinishedLoading();

    bool IsInAircraft() const;
};

class AFortPlayerControllerPvP : public AFortPlayerController {
public:
    void ClientReceiveKillNotification(AFortPlayerState* killer, AFortPlayerState* dead);
};

class AFortPlayerControllerAthena : public AFortPlayerControllerPvP {
public:
    int32 OverriddenBackpackSize = 5;
    class AFortPlayerStartWarmup* WarmupPlayerStart = nullptr;

    void ClientOnPawnRevived(AFortPlayerControllerAthena* instigator);
    void RespawnPlayerAfterDeath();
    void ClientNotifyWon();
    bool ClientGameEnded(AActor* endGameFocus, bool bIsWinner);
    bool bClientNotifiedOfWin = false;
    void PlayWinEffects();

    void ServerAttemptAircraftJump(FRotator clientRotation);
    void ClientMessage(AFortPlayerControllerAthena* pc, const wchar_t* msg);

    DECLARE_STATIC_CLASS("Class FortniteGame.FortPlayerControllerAthena")
};

struct FRepAnimMontageInfo {
    UAnimMontage* AnimMontage  = nullptr;
    float         PlayRate     = 1.f;
    float         Position     = 0.f;
    float         BlendTime    = 0.f;
    bool          IsStopped    = false;
    uint8         ForcePlayBit = 0;
    uint8         NextSectionID = 0;
};

struct FRepCharPartAnimMontageInfo {
    UAnimMontage* PawnMontage = nullptr;
};

class AFortPawn : public ACharacter {
public:
    UAbilitySystemComponent* AbilitySystemComponent = nullptr;
    class UFortHealthSet* HealthSet = nullptr;

    void SetHealth(float hp);
    void SetMaxHealth(float hp);
    void SetMaxShield(float hp);
    float GetHealth() const;

    void ReviveFromDBNO(AController* instigator);
    void OnRep_IsDBNO();
};

class AFortPlayerPawn : public AFortPawn {
public:
    void OnRep_ReplicatedWeaponData();
};

class AFortWeapon : public AActor {
public:
    UFortWeaponItemDefinition* WeaponData     = nullptr;
    FGuid                       ItemEntryGuid;
    int32                       AmmoCount     = 0;
    bool                        bReplicates   = false;

    int32 GetBulletsPerClip() const;
    void  OnRep_ReplicatedWeaponData();
    void  OnRep_AmmoCount();
    void  ClientGivenTo(APawn* pawn);
};

class AFortWeap_EditingTool : public AFortWeapon {
public:
    ABuildingActor* EditActor  = nullptr;
    bool            bEditConfirmed = false;

    void OnRep_EditActor();
};

class ATrapTool_C : public AFortWeapon {
public:
    DECLARE_STATIC_CLASS("BlueprintGeneratedClass TrapTool.TrapTool_C")
};

class AFortTrapTool : public AFortWeapon {
public:
    UFortItemDefinition* ItemDefinition = nullptr;
};

class UFortHealthSet : public UObject {
public:
    struct FGameplayAttributeData {
        float BaseValue    = 0.f;
        float CurrentValue = 0.f;
        float Minimum      = 0.f;
    };

    FGameplayAttributeData Health;
    FGameplayAttributeData CurrentShield;
};

class UFortAnimInstance : public UAnimInstance {
public:
    // Fields from UFortAnimInstance start at 0x0380 (after UAnimInstance base).
    // PawnVelocity(12) + MinSpeed2DThreshold(4) + PawnSpeed2D(4) + PawnVelocityZ(4)
    // + PawnMovementDirectionAzimuth(4) + PawnMovementDirectionElevation(4)
    // + PawnDeltaRotation(12) + PawnLastRotation(12) = 0x38 bytes before bIsJumping
    uint8 _pad_fortanim[0x38];
    bool bIsJumping = false;
    bool bIsFalling = false;

    DECLARE_STATIC_CLASS("Class FortniteGame.FortAnimInstance")
};

class APlayerPawn_Athena_C : public AFortPlayerPawn {
public:
    FRepAnimMontageInfo         RepAnimMontageInfo;
    FRepAnimMontageInfo         ReplayRepAnimMontageInfo;
    FRepCharPartAnimMontageInfo RepCharPartAnimMontageInfo;
    AFortWeapon*                CurrentWeapon            = nullptr;
    uint8                       CharacterBodyType        = 0;
    uint8                       CharacterGender          = 0;
    bool                        bCanBeDamaged            = true;

    UClass* HealthRegenDelayGameplayEffect = nullptr;
    UClass* HealthRegenGameplayEffect      = nullptr;
    UClass* ShieldRegenDelayGameplayEffect = nullptr;
    UClass* ShieldRegenGameplayEffect      = nullptr;

    AFortWeapon* EquipWeaponDefinition(UFortWeaponItemDefinition* def, const FGuid& guid);
    void ClientInternalEquipWeapon(AFortWeapon* weapon);
    void OnRep_CurrentWeapon();
    void OnRep_CharPartAnimMontageInfo();
    void OnRep_ReplicatedAnimMontage();
    void OnRep_RepAnimMontageStartSection();
    void OnRep_ReplayRepAnimMontageInfo();

    DECLARE_STATIC_CLASS("BlueprintGeneratedClass PlayerPawn_Athena.PlayerPawn_Athena_C")
};

class UFortPlaylistAthena : public UObject {
public:
    int32                PlaylistId    = 0;
    bool                 bNoDBNO       = false;
    EFriendlyFireType    FriendlyFireType   = EFriendlyFireType::Off;
    EAthenaRespawnLocation RespawnLocation  = EAthenaRespawnLocation::None;
    EAthenaRespawnType   RespawnType        = EAthenaRespawnType::None;
};

class AFortAthenaAircraft : public AActor {
public:
    void PlayEffectsForPlayerJumped();
};

class AAthena_GameState_C : public AGameState {
public:
    bool              bGameModeWillSkipAircraft = false;
    float             AircraftStartTime         = 0.f;
    float             WarmupCountdownEndTime    = 0.f;
    EAthenaGamePhase  GamePhase                 = EAthenaGamePhase::None;
    bool              bReplicatedHasBegunPlay   = false;
    int32             PlayersLeft               = 0;
    FString           WinningPlayerName;
    UFortPlaylistAthena* CurrentPlaylistData    = nullptr;
    int32             CurrentPlaylistId         = 0;
    TArray<AFortAthenaAircraft*> Aircrafts;

    void OnRep_GamePhase(EAthenaGamePhase prev);
    void OnRep_ReplicatedHasBegunPlay();
    void OnRep_PlayersLeft();
    void OnRep_WinningPlayerName();
    void OnRep_CurrentPlaylistId();
    void OnRep_CurrentPlaylistData();
};

class AFortGameModeAthena : public AGameMode {
public:
    bool bDisableGCOnServerDuringMatch = false;
    bool bAllowSpectateAfterDeath      = false;
    bool bEnableReplicationGraph       = false;
};

class AFortPlayerStartWarmup : public AActor {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortPlayerStartWarmup")
};

class AOnlineBeacon : public AActor {
public:
    UNetDriver* NetDriver = nullptr;
};

class AOnlineBeaconHost : public AOnlineBeacon {
public:
    int32 ListenPort = 7776;
    FName NetDriverName;
};

class AFortOnlineBeaconHost : public AOnlineBeaconHost {
public:
    DECLARE_STATIC_CLASS("Class FortniteGame.FortOnlineBeaconHost")
};

class UFortEngine : public UEngine {
public:
    // UEngine::Vtable[0x40] = ProcessEvent (TODO: verify for PS4)
};

class UGameplayStatics : public UObject {
public:
    AActor* STATIC_BeginDeferredActorSpawnFromClass(
        UWorld*, UClass*, const FTransform&,
        ESpawnActorCollisionHandlingMethod, AActor* owner);
    AActor* STATIC_FinishSpawningActor(AActor*, const FTransform&);
    UObject* STATIC_SpawnObject(UClass*, UObject* outer);
    void STATIC_GetAllActorsOfClass(UWorld*, UClass*, TArray<AActor*>*);

    DECLARE_STATIC_CLASS("Class Engine.GameplayStatics")
};

class UKismetSystemLibrary : public UObject {
public:
    void STATIC_ExecuteConsoleCommand(UWorld*, const wchar_t* cmd, APlayerController* pc);

    DECLARE_STATIC_CLASS("Class Engine.KismetSystemLibrary")
};

class UFortKismetLibrary : public UObject {
public:
    ABuildingSMActor* STATIC_SpawnBuildingGameplayActor(UClass*, const FTransform&, APlayerPawn_Athena_C*);
    void STATIC_GetAllFortPlayerPawns(UWorld*, TArray<AFortPlayerPawn*>*);

    DECLARE_STATIC_CLASS("Class FortniteGame.FortKismetLibrary")
};

class UKismetStringLibrary : public UObject {
public:
    FName STATIC_Conv_StringToName(const wchar_t* str);

    DECLARE_STATIC_CLASS("Class Engine.KismetStringLibrary")
};

class UKismetMathLibrary : public UObject {
public:
    float STATIC_DegreesToRadians(float deg);

    DECLARE_STATIC_CLASS("Class Engine.KismetMathLibrary")
};

class UKismetTextLibrary : public UObject {
public:
    FText STATIC_Conv_StringToText(FString str);

    DECLARE_STATIC_CLASS("Class Engine.KismetTextLibrary")
};

class UFortHeroType : public UObject {};

class UFortHeroLoadout : public UObject {
public:
    UFortHeroType* GetHeroTypeBP();
};

class UFortRegisteredPlayerInfo : public UObject {
public:
    UFortHeroLoadout* AthenaMenuHeroDef = nullptr;
};

class UFortGameInstance : public UGameInstance {
public:
    TArray<UFortRegisteredPlayerInfo*> RegisteredPlayers;
};

class UCustomCharacterPart : public UObject {};

class UAthenaDanceItemDefinition : public UObject {
public:
    FName Name;
    UAnimMontage* GetAnimationHardReference(uint8 bodyType, uint8 gender);

    DECLARE_STATIC_CLASS("Class FortniteGame.AthenaDanceItemDefinition")
};

class ABP_VictoryDrone_C : public AActor {
public:
    DECLARE_STATIC_CLASS("BlueprintGeneratedClass BP_VictoryDrone.BP_VictoryDrone_C")
    void InitDrone();
    void TriggerPlayerSpawnEffects();
    void PlaySpawnOutAnim();
};

struct AFortPlayerControllerZone_ClientOnPawnDied_Params {
    FFortPlayerDeathReport DeathReport;
};

struct UAbilitySystemComponent_ServerTryActivateAbility_Params {
    FGameplayAbilitySpecHandle AbilityToActivate;
    bool                       InputPressed;
    FPredictionKey             PredictionKey;
};

struct UAbilitySystemComponent_ServerTryActivateAbilityWithEventData_Params {
    FGameplayAbilitySpecHandle AbilityToActivate;
    bool                       InputPressed;
    FPredictionKey             PredictionKey;
    FGameplayEventData         TriggerEventData;
};

struct FServerAbilityRPCBatch {
    FGameplayAbilitySpecHandle AbilitySpecHandle;
    FPredictionKey             PredictionKey;
    FGameplayEventData         TriggerEventData;
    bool                       InputPressed;
    bool                       Started;
};

struct UAbilitySystemComponent_ServerAbilityRPCBatch_Params {
    FServerAbilityRPCBatch BatchInfo;
};

struct AFortPlayerPawn_ServerHandlePickup_Params {
    AFortPickup* Pickup;
    float        InFlyTime;
    FVector      InStartDirection;
};

struct AFortPlayerController_ServerCheat_Params {
    FString Msg;
};

struct AFortPlayerController_ServerCreateBuildingActor_Params {
    struct FBuildingClassData {
        UClass* BuildingClass = nullptr;
    } BuildingClassData;
    FVector BuildLoc;
    FRotator BuildRot;
    bool bMirrored;
};

struct AFortPlayerController_ServerBeginEditingBuildingActor_Params {
    ABuildingSMActor* BuildingActorToEdit;
};

struct AFortDecoTool_ServerSpawnDeco_Params {
    FVector Location;
    FRotator Rotation;
    ABuildingActor* AttachedActor;
};

struct AFortPlayerController_ServerEditBuildingActor_Params {
    ABuildingSMActor* BuildingActorToEdit;
    UClass* NewBuildingClass;
    int32 RotationIterations;
    bool bMirrored;
};

struct AFortPlayerController_ServerEndEditingBuildingActor_Params {
    ABuildingSMActor* BuildingActorToStopEditing;
};

struct AFortPlayerController_ServerRepairBuildingActor_Params {
    ABuildingSMActor* BuildingActorToRepair;
};

struct AFortPlayerControllerAthena_ServerAttemptAircraftJump_Params {
    FRotator ClientRotation;
};

struct AFortPlayerPawn_ServerReviveFromDBNO_Params {
    AController* EventInstigator;
};

struct AFortPlayerController_ServerAttemptInteract_Params {
    AActor* ReceivingActor;
    AActor* InteractComponent;
};

struct AFortPlayerController_ServerPlayEmoteItem_Params {
    UAthenaDanceItemDefinition* EmoteAsset;
};

struct AFortPlayerController_ServerAttemptInventoryDrop_Params {
    FGuid  ItemGuid;
    int32  Count;
};

struct AFortPlayerController_ServerExecuteInventoryItem_Params {
    FGuid ItemGuid;
};

inline const char* ClassRepNodeMappingToString(EClassRepNodeMapping val) {
    switch (val) {
        case EClassRepNodeMapping::NotRouted:             return "NotRouted";
        case EClassRepNodeMapping::RelevantAllConnections:return "RelevantAllConnections";
        case EClassRepNodeMapping::Spatialize_Static:     return "Spatialize_Static";
        case EClassRepNodeMapping::Spatialize_Dynamic:    return "Spatialize_Dynamic";
        case EClassRepNodeMapping::Spatialize_Dormancy:   return "Spatialize_Dormancy";
        default:                                          return "Unknown";
    }
}

enum EClientLoginState : uint8 {
    Invalid     = 0,
    LoggingIn   = 1,
    Welcomed    = 2,
    ReceivedJoin = 3,
    CleanedUp   = 4,
};

struct FObjectKey {
    int32 ObjectIndex        = -1;
    int32 ObjectSerialNumber = 0;

    UObject* ResolveObjectPtr() const {
        FWeakObjectPtr w;
        w.ObjectIndex        = ObjectIndex;
        w.ObjectSerialNumber = ObjectSerialNumber;
        return w.Get();
    }
};
