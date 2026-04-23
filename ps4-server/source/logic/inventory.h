#pragma once

#include "../sdk/sdk.h"
#include "spawners.h"

namespace Inventory {

inline void Update(AFortPlayerController* ctrl, int dirty = 0,
                   bool bRemovedItem = false)
{
    ctrl->WorldInventory->bRequiresLocalUpdate = true;
    ctrl->WorldInventory->HandleInventoryLocalUpdate();
    ctrl->WorldInventory->ForceNetUpdate();
    ctrl->HandleWorldInventoryLocalUpdate();

    ctrl->QuickBars->OnRep_PrimaryQuickBar();
    ctrl->QuickBars->OnRep_SecondaryQuickBar();
    ctrl->QuickBars->ForceNetUpdate();
    ctrl->ForceUpdateQuickbar(EFortQuickBars::Primary);
    ctrl->ForceUpdateQuickbar(EFortQuickBars::Secondary);

    if (bRemovedItem)
        ctrl->WorldInventory->Inventory.MarkArrayDirty();

    if (dirty != 0 &&
        ctrl->WorldInventory->Inventory.ReplicatedEntries.Num() >= dirty)
        ctrl->WorldInventory->Inventory.MarkItemDirty(
            ctrl->WorldInventory->Inventory.ReplicatedEntries[dirty]);
}

inline FFortItemEntry GetEntryInSlot(AFortPlayerControllerAthena* ctrl,
                                      int slot, int item = 0,
                                      EFortQuickBars bars = EFortQuickBars::Primary)
{
    FFortItemEntry ret;
    FGuid toFind;

    if (bars == EFortQuickBars::Primary)
        toFind = ctrl->QuickBars->PrimaryQuickBar.Slots[slot].Items[item];
    else
        toFind = ctrl->QuickBars->SecondaryQuickBar.Slots[slot].Items[item];

    auto& instances = ctrl->WorldInventory->Inventory.ItemInstances;
    for (int j = 0; j < instances.Num(); j++) {
        auto* inst = instances[j];
        if (inst && inst->ItemEntry.ItemGuid == toFind)
            return inst->ItemEntry;
    }
    return ret;
}

inline UFortItemDefinition* GetDefinitionInSlot(AFortPlayerControllerAthena* ctrl,
                                                  int slot, int item = 0,
                                                  EFortQuickBars bars = EFortQuickBars::Primary)
{
    return GetEntryInSlot(ctrl, slot, item, bars).ItemDefinition;
}

inline UFortWorldItem* GetInstanceFromGuid(AController* pc, const FGuid& guid) {
    auto& instances = static_cast<AFortPlayerController*>(pc)
                          ->WorldInventory->Inventory.ItemInstances;
    for (int i = 0; i < instances.Num(); i++) {
        auto* inst = instances[i];
        if (inst && inst->ItemEntry.ItemGuid == guid) return inst;
    }
    return nullptr;
}

inline bool IsGuidInInventory(AFortPlayerControllerAthena* ctrl, const FGuid& guid) {
    auto& slots = ctrl->QuickBars->PrimaryQuickBar.Slots;
    for (int i = 0; i < slots.Num(); i++) {
        if (slots[i].Items.Data) {
            for (int j = 0; j < slots[i].Items.Num(); j++)
                if (slots[i].Items[j] == guid) return true;
        }
    }
    return false;
}

inline FFortItemEntry AddItemToSlot(AFortPlayerControllerAthena* ctrl,
                                     UFortWorldItemDefinition* def,
                                     int slot,
                                     EFortQuickBars bars = EFortQuickBars::Primary,
                                     int count = 1,
                                     int* outIdx = nullptr)
{
    FFortItemEntry ret;

    if (def->IsA(UFortWeaponItemDefinition::StaticClass()))
        count = 1;
    if (slot < 0) slot = 1;
    if (bars == EFortQuickBars::Primary && slot >= 6) slot = 5;

    auto* tmp = static_cast<UFortWorldItem*>(
        def->CreateTemporaryItemInstanceBP(count, 1));
    if (!tmp) return ret;

    tmp->SetOwningControllerForTemporaryItem(ctrl);
    tmp->ItemEntry.Count     = count;
    tmp->OwnerInventory      = ctrl->WorldInventory;

    auto& entry = tmp->ItemEntry;
    int idx = ctrl->WorldInventory->Inventory.ReplicatedEntries.Add(entry);
    if (outIdx) *outIdx = idx;

    ctrl->WorldInventory->Inventory.ItemInstances.Add(tmp);
    ctrl->QuickBars->ServerAddItemInternal(entry.ItemGuid, bars, slot);

    Update(ctrl, idx);
    return entry;
}

inline bool RemoveItemFromSlot(AFortPlayerControllerAthena* ctrl,
                                int slot,
                                EFortQuickBars bars = EFortQuickBars::Primary,
                                int amount = -1)
{
    auto& primary   = ctrl->QuickBars->PrimaryQuickBar.Slots;
    auto& secondary = ctrl->QuickBars->SecondaryQuickBar.Slots;
    bool  isPrimary = (bars == EFortQuickBars::Primary);

    if (amount == -1)
        amount = isPrimary ? primary[slot].Items.Num()
                           : secondary[slot].Items.Num();

    bool ok = false;
    for (int i = 0; i < amount; i++) {
        const FGuid& removeGuid = isPrimary
                                ? primary[slot].Items[i]
                                : secondary[slot].Items[i];

        auto& instances = ctrl->WorldInventory->Inventory.ItemInstances;
        for (int j = instances.Num() - 1; j >= 0; j--) {
            if (instances[j] && instances[j]->ItemEntry.ItemGuid == removeGuid) {
                instances.RemoveAt(j);
                ok = true;
            }
        }

        auto& entries = ctrl->WorldInventory->Inventory.ReplicatedEntries;
        for (int x = entries.Num() - 1; x >= 0; x--) {
            if (entries[x].ItemGuid == removeGuid) {
                entries.RemoveAt(x);
                ok = true;
            }
        }

        ctrl->QuickBars->ServerRemoveItemInternal(removeGuid, false, true);
        // zero out the guid slot
        if (isPrimary)  primary[slot].Items[i].Reset();
        else secondary[slot].Items[i].Reset();
    }

    if (ok) {
        ctrl->QuickBars->EmptySlot(bars, slot);
        if (isPrimary) primary[slot].Items.FreeArray();
        else         secondary[slot].Items.FreeArray();
    }

    Update(ctrl, 0, true);
    return ok;
}

inline AFortWeapon* EquipWeaponDefinition(APawn* dPawn,
                                           UFortWeaponItemDefinition* def,
                                           const FGuid& guid,
                                           int ammo = -1,
                                           bool maxAmmo = false)
{
    AFortWeapon* weapon = nullptr;
    auto* pawn   = static_cast<APlayerPawn_Athena_C*>(dPawn);
    auto* ctrl   = static_cast<AFortPlayerControllerAthena*>(pawn->Controller);
    auto* wClass = def->GetWeaponActorClass();

    if (!pawn || !def || !wClass) return nullptr;
    if (!IsGuidInInventory(ctrl, guid)) return nullptr;

    auto* inst = GetInstanceFromGuid(ctrl, guid);

    if (wClass == ATrapTool_C::StaticClass()) {
        weapon = static_cast<AFortWeapon*>(Spawners::SpawnActor(wClass, {}, pawn));
        if (weapon) {
            weapon->bReplicates        = true;
            weapon->bOnlyRelevantToOwner = false;
            static_cast<AFortTrapTool*>(weapon)->ItemDefinition = def;
        }
    } else {
        weapon = pawn->EquipWeaponDefinition(def, guid);
    }

    if (weapon) {
        weapon->WeaponData    = def;
        weapon->ItemEntryGuid = guid;
        if (maxAmmo)
            weapon->AmmoCount = weapon->GetBulletsPerClip();
        else if (ammo != -1 && inst)
            weapon->AmmoCount = inst->ItemEntry.LoadedAmmo;

        if (inst) inst->ItemEntry.LoadedAmmo = weapon->AmmoCount;

        weapon->SetOwner(dPawn);
        weapon->OnRep_ReplicatedWeaponData();
        weapon->OnRep_AmmoCount();
        weapon->ClientGivenTo(pawn);
        pawn->ClientInternalEquipWeapon(weapon);
        pawn->OnRep_CurrentWeapon();
    }
    return weapon;
}

inline void EquipInventoryItem(AFortPlayerControllerAthena* ctrl, FGuid& guid) {
    if (!ctrl || ctrl->IsInAircraft()) return;
    auto& instances = ctrl->WorldInventory->Inventory.ItemInstances;
    for (int i = 0; i < instances.Num(); i++) {
        auto* inst = instances[i];
        if (!inst) continue;
        auto* def = static_cast<UFortWeaponItemDefinition*>(
                        inst->GetItemDefinitionBP());
        if (inst->GetItemGuid() == guid && def) {
            EquipWeaponDefinition(ctrl->Pawn, def, guid);
            break;
        }
    }
}

using PlayerLoadout = UFortWeaponRangedItemDefinition*[6];

inline void EquipLoadout(AFortPlayerControllerAthena* ctrl,
                          UFortWeaponRangedItemDefinition** wids, int count)
{
    FFortItemEntry pickaxeEntry;
    for (int i = 0; i < count; i++) {
        auto* def = wids[i];
        if (!def) continue;
        auto entry = AddItemToSlot(ctrl, def, i);
        EquipWeaponDefinition(ctrl->Pawn, def, entry.ItemGuid, -1, true);
        if (i == 0) pickaxeEntry = entry;
    }
    EquipInventoryItem(ctrl, pickaxeEntry.ItemGuid);
}

template<typename Class>
inline FFortItemEntry FindItemInInventory(AFortPlayerControllerAthena* ctrl,
                                           bool& bFound)
{
    FFortItemEntry ret;
    bFound = false;
    auto& instances = ctrl->WorldInventory->Inventory.ItemInstances;
    for (int i = 0; i < instances.Num(); i++) {
        auto* inst = instances[i];
        if (!inst) continue;
        if (inst->ItemEntry.ItemDefinition &&
            inst->ItemEntry.ItemDefinition->IsA(Class::StaticClass()))
        {
            bFound = true;
            ret    = inst->ItemEntry;
        }
    }
    return ret;
}

inline void Init(AFortPlayerControllerAthena* ctrl) {
    ctrl->QuickBars = Spawners::SpawnActor<AFortQuickBars>(
                          FVector{-280, 400, 3000}, ctrl);
    ctrl->OnRep_QuickBar();

    // Building materials
    auto* wall  = UObject::FindObject<UFortBuildingItemDefinition>("FortBuildingItemDefinition BuildingItemData_Wall.BuildingItemData_Wall");
    auto* floor = UObject::FindObject<UFortBuildingItemDefinition>("FortBuildingItemDefinition BuildingItemData_Floor.BuildingItemData_Floor");
    auto* stair = UObject::FindObject<UFortBuildingItemDefinition>("FortBuildingItemDefinition BuildingItemData_Stair_W.BuildingItemData_Stair_W");
    auto* roof  = UObject::FindObject<UFortBuildingItemDefinition>("FortBuildingItemDefinition BuildingItemData_RoofS.BuildingItemData_RoofS");

    // Traps
    auto* launchPad    = UObject::FindObject<UFortTrapItemDefinition>("FortTrapItemDefinition TID_Floor_Player_Launch_Pad_Athena.TID_Floor_Player_Launch_Pad_Athena");
    auto* electricTrap = UObject::FindObject<UFortTrapItemDefinition>("FortTrapItemDefinition TID_Wall_Electric_Athena_R_T03.TID_Wall_Electric_Athena_R_T03");
    auto* spikeTrap    = UObject::FindObject<UFortTrapItemDefinition>("FortTrapItemDefinition TID_Floor_Spikes_Athena_R_T03.TID_Floor_Spikes_Athena_R_T03");
    auto* campfire     = UObject::FindObject<UFortTrapItemDefinition>("FortTrapItemDefinition TID_Floor_Player_Campfire_Athena.TID_Floor_Player_Campfire_Athena");

    // Resources
    auto* wood  = UObject::FindObject<UFortResourceItemDefinition>("FortResourceItemDefinition WoodItemData.WoodItemData");
    auto* stone = UObject::FindObject<UFortResourceItemDefinition>("FortResourceItemDefinition StoneItemData.StoneItemData");
    auto* metal = UObject::FindObject<UFortResourceItemDefinition>("FortResourceItemDefinition MetalItemData.MetalItemData");

    // Ammo
    auto* ammoShells  = UObject::FindObject<UFortAmmoItemDefinition>("FortAmmoItemDefinition AthenaAmmoDataShells.AthenaAmmoDataShells");
    auto* ammoEnergy  = UObject::FindObject<UFortAmmoItemDefinition>("FortAmmoItemDefinition AthenaAmmoDataEnergyCell.AthenaAmmoDataEnergyCell");
    auto* ammoMedium  = UObject::FindObject<UFortAmmoItemDefinition>("FortAmmoItemDefinition AthenaAmmoDataBulletsMedium.AthenaAmmoDataBulletsMedium");
    auto* ammoLight   = UObject::FindObject<UFortAmmoItemDefinition>("FortAmmoItemDefinition AthenaAmmoDataBulletsLight.AthenaAmmoDataBulletsLight");
    auto* ammoHeavy   = UObject::FindObject<UFortAmmoItemDefinition>("FortAmmoItemDefinition AthenaAmmoDataBulletsHeavy.AthenaAmmoDataBulletsHeavy");
    auto* ammoRockets = UObject::FindObject<UFortAmmoItemDefinition>("FortAmmoItemDefinition AmmoDataRockets.AmmoDataRockets");

    // Add building pieces + traps to secondary bar
    int slot = 0;
    UFortWorldItemDefinition* secItems[] = {
        wall, floor, stair, roof,
        launchPad, electricTrap, spikeTrap, campfire
    };
    for (auto* item : secItems) {
        if (item) AddItemToSlot(ctrl, item, slot++, EFortQuickBars::Secondary, 1);
    }
    // Resources and ammo
    UFortWorldItemDefinition* stackItems[] = {
        wood, stone, metal,
        ammoShells, ammoEnergy, ammoMedium, ammoLight, ammoHeavy, ammoRockets
    };
    for (auto* item : stackItems) {
        if (item) AddItemToSlot(ctrl, item, 0, EFortQuickBars::Secondary, 999);
    }

    // Edit tool in primary slot 0
    static auto* editTool = UObject::FindObject<UFortAmmoItemDefinition>(
                                "FortEditToolItemDefinition EditTool.EditTool");
    if (editTool)
        AddItemToSlot(ctrl, editTool, 0, EFortQuickBars::Primary, 1);

    ctrl->QuickBars->ServerActivateSlotInternal(EFortQuickBars::Primary, 0, 0, false);
}

inline void OnPickup(AFortPlayerControllerAthena* ctrl, void* rawParams) {
    auto* p = static_cast<AFortPlayerPawn_ServerHandlePickup_Params*>(rawParams);
    if (!ctrl || !p || !p->Pickup) return;

    auto* def = p->Pickup->PrimaryPickupItemEntry.ItemDefinition;
    if (!def) return;

    bool isWeapon = def->IsA(UFortWeaponItemDefinition::StaticClass()) &&
                   !def->IsA(UFortDecoItemDefinition::StaticClass());
    auto* worldDef = static_cast<UFortWorldItemDefinition*>(def);

    if (isWeapon) {
        auto& pslots = ctrl->QuickBars->PrimaryQuickBar.Slots;
        for (int i = 1; i < pslots.Num(); i++) {
            if (!pslots[i].Items.Data) {
                if (p->Pickup->IsActorBeingDestroyed() || p->Pickup->bPickedUp) return;

                if (i >= 6) {
                    auto focused = ctrl->QuickBars->PrimaryQuickBar.CurrentFocusedSlot;
                    if (focused == 0) continue;
                    i = focused;
                    FGuid& fGuid = pslots[focused].Items[0];
                    auto& instances = ctrl->WorldInventory->Inventory.ItemInstances;
                    for (int j = 0; j < instances.Num(); j++) {
                        auto* inst = instances[j];
                        if (!inst) continue;
                        if (inst->ItemEntry.ItemGuid == fGuid) {
                            Spawners::SummonPickup(
                                static_cast<APlayerPawn_Athena_C*>(ctrl->Pawn),
                                inst->ItemEntry.ItemDefinition, 1,
                                ctrl->Pawn->K2_GetActorLocation());
                            break;
                        }
                    }
                    RemoveItemFromSlot(ctrl, focused, EFortQuickBars::Primary);
                }

                int idx = 0;
                auto entry = AddItemToSlot(ctrl, worldDef, i, EFortQuickBars::Primary,
                                           p->Pickup->PrimaryPickupItemEntry.Count, &idx);
                auto* inst = GetInstanceFromGuid(ctrl, entry.ItemGuid);

                p->Pickup->PickupLocationData.PickupTarget =
                    static_cast<AFortPawn*>(ctrl->Pawn);
                p->Pickup->PickupLocationData.FlyTime  = 0.4f;
                p->Pickup->PickupLocationData.ItemOwner =
                    static_cast<AFortPawn*>(ctrl->Pawn);
                p->Pickup->OnRep_PickupLocationData();
                p->Pickup->bPickedUp = true;
                p->Pickup->OnRep_bPickedUp();

                if (inst)
                    inst->ItemEntry.LoadedAmmo =
                        p->Pickup->PrimaryPickupItemEntry.LoadedAmmo;

                Update(ctrl);
                break;
            }
        }
    } else {
        auto& sslots = ctrl->QuickBars->SecondaryQuickBar.Slots;
        for (int i = 0; i < sslots.Num(); i++) {
            if (!sslots[i].Items.Data) {
                AddItemToSlot(ctrl, worldDef, i, EFortQuickBars::Secondary,
                              p->Pickup->PrimaryPickupItemEntry.Count);
                p->Pickup->K2_DestroyActor();
                break;
            }
        }
    }
}

inline bool OnDrop(AFortPlayerControllerAthena* ctrl, void* rawParams) {
    auto* p = static_cast<AFortPlayerController_ServerAttemptInventoryDrop_Params*>(rawParams);
    if (!p || !ctrl) return false;

    auto& pslots = ctrl->QuickBars->PrimaryQuickBar.Slots;
    auto& sslots = ctrl->QuickBars->SecondaryQuickBar.Slots;

    for (int i = 1; i < pslots.Num(); i++) {
        if (!pslots[i].Items.Data) continue;
        for (int j = 0; j < pslots[i].Items.Num(); j++) {
            if (pslots[i].Items[j] == p->ItemGuid) {
                auto* inst = GetInstanceFromGuid(ctrl, p->ItemGuid);
                if (!inst) continue;
                auto* def  = inst->ItemEntry.ItemDefinition;
                if (!def) continue;
                bool removed = RemoveItemFromSlot(ctrl, i, EFortQuickBars::Primary, j + 1);
                if (removed) {
                    auto* pk = Spawners::SummonPickup(
                        static_cast<AFortPlayerPawn*>(ctrl->Pawn),
                        def, 1, ctrl->Pawn->K2_GetActorLocation());
                    pk->PrimaryPickupItemEntry.LoadedAmmo = inst->GetLoadedAmmo();
                    if (pslots[0].Items.Data)
                        EquipInventoryItem(ctrl, pslots[0].Items[0]);
                    return true;
                }
            }
        }
    }

    for (int i = 0; i < sslots.Num(); i++) {
        if (!sslots[i].Items.Data) continue;
        for (int j = 0; j < sslots[i].Items.Num(); j++) {
            if (sslots[i].Items[j] == p->ItemGuid) {
                auto* def = GetDefinitionInSlot(ctrl, i, j, EFortQuickBars::Secondary);
                if (!def) continue;
                if (RemoveItemFromSlot(ctrl, i, EFortQuickBars::Secondary, j + 1)) {
                    Spawners::SummonPickup(
                        static_cast<AFortPlayerPawn*>(ctrl->Pawn),
                        def, 1, ctrl->Pawn->K2_GetActorLocation());
                    return true;
                }
            }
        }
    }
    return false;
}

} // namespace Inventory
