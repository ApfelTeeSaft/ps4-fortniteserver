#pragma once
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <stdlib.h>
#include <math.h>
#include "../platform/platform.h"

inline void* (*FMemory_Malloc)(size_t count, uint32 alignment);
inline void* (*FMemory_Realloc)(void* original, size_t count, uint32 alignment);
inline void  (*FMemory_Free)(void* original);

template<typename T>
class TArray {
public:
    T*     Data  = nullptr;
    int32  Count = 0;
    int32  Max   = 0;

    int32 Num() const { return Count; }

    T& operator[](int32 i) { return Data[i]; }
    const T& operator[](int32 i) const { return Data[i]; }

    int32 Add(const T& item) {
        if (Count >= Max) {
            int32 newMax = Max ? Max * 2 : 4;
            Data = static_cast<T*>(FMemory_Realloc(Data, newMax * sizeof(T), alignof(T)));
            Max  = newMax;
        }
        Data[Count++] = item;
        return Count - 1;
    }

    void RemoveAt(int32 i) {
        if (i < 0 || i >= Count) return;
        memmove(&Data[i], &Data[i + 1], (Count - i - 1) * sizeof(T));
        Count--;
    }

    bool RemoveSingle(int32 i) {
        RemoveAt(i);
        return true;
    }

    void FreeArray() {
        if (Data && FMemory_Free) FMemory_Free(Data);
        Data  = nullptr;
        Count = 0;
        Max   = 0;
    }

    void MarkArrayDirty() {}
    void MarkItemDirty(const T&) {}
};

class FString {
public:
    TArray<wchar_t> Data;

    FString() = default;

    FString(const wchar_t* str) {
        if (!str) return;
        int32 len = static_cast<int32>(wcslen(str)) + 1;
        Data.Data  = static_cast<wchar_t*>(FMemory_Malloc(len * sizeof(wchar_t), 2));
        Data.Count = len;
        Data.Max   = len;
        wmemcpy(Data.Data, str, len);
    }

    const wchar_t* c_str() const { return Data.Data; }

    bool IsEmpty() const { return !Data.Data || Data.Count <= 1; }

    const char* ToNarrow() const {
        if (IsEmpty()) return "";
        static char buf[1024];
        wcstombs(buf, Data.Data, sizeof(buf) - 1);
        buf[sizeof(buf) - 1] = '\0';
        return buf;
    }
};

inline void (*FNameToString)(const void* name, FString& out);

struct FName {
    int32 ComparisonIndex = 0;
    int32 Number          = 0;

    FName() = default;
    explicit FName(int32 idx) : ComparisonIndex(idx) {}

    FString ToString() const {
        FString result;
        if (FNameToString) FNameToString(this, result);
        return result;
    }
};

struct FText {
    uint8 _pad[0x18] = {};
};

struct FGuid {
    uint32 A = 0, B = 0, C = 0, D = 0;

    bool operator==(const FGuid& o) const {
        return A == o.A && B == o.B && C == o.C && D == o.D;
    }
    bool operator!=(const FGuid& o) const { return !(*this == o); }

    void Reset() { A = B = C = D = 0; }
    bool IsValid() const { return (A | B | C | D) != 0; }
};

struct FVector {
    float X = 0.f, Y = 0.f, Z = 0.f;

    FVector() = default;
    FVector(float x, float y, float z) : X(x), Y(y), Z(z) {}

    bool operator==(const FVector& o) const {
        return X == o.X && Y == o.Y && Z == o.Z;
    }

    FVector operator+(const FVector& o) const { return {X+o.X, Y+o.Y, Z+o.Z}; }
    FVector operator-(const FVector& o) const { return {X-o.X, Y-o.Y, Z-o.Z}; }
    FVector operator*(float s)          const { return {X*s,   Y*s,   Z*s};   }
};

struct FRotator {
    float Pitch = 0.f, Yaw = 0.f, Roll = 0.f;

    FRotator() = default;
    FRotator(float p, float y, float r) : Pitch(p), Yaw(y), Roll(r) {}
};

struct FQuat {
    float X = 0.f, Y = 0.f, Z = 0.f, W = 1.f;

    FQuat() = default;
    FQuat(float x, float y, float z, float w) : X(x), Y(y), Z(z), W(w) {}
};

struct FTransform {
    FQuat   Rotation    {};
    FVector Translation {};
    FVector Scale3D     { 1.f, 1.f, 1.f };
};

struct FURL {
    FString Protocol;
    FString Host;
    int32   Port   = 7777;
    int32   Valid  = 1;
    FString Map;
    FString Portal;
    TArray<FString> Op;
};

class UObject;

struct FWeakObjectPtr {
    int32 ObjectIndex        = -1;
    int32 ObjectSerialNumber = 0;

    UObject* Get() const;
};

struct FGameplayTag {
    FName TagName;
};

struct FGameplayTagContainer {
    TArray<FGameplayTag> GameplayTags;
};

struct FGameplayAbilitySpecHandle {
    int32 Handle = -1;
};

struct FPredictionKey {
    int16 Current   = 0;
    int16 Base      = 0;
    int16 PredictedAcknowledged = 0;
    bool  bIsServerInitiated    = false;
    bool  bIsStale              = false;
};

class UGameplayAbility;

struct FGameplayAbilitySpec {
    int32                    _pad0 = -1;
    int32                    _pad1 = -1;
    int32                    _pad2 = -1;
    FGameplayAbilitySpecHandle Handle;
    UGameplayAbility*        Ability       = nullptr;
    int32                    Level         = 1;
    int32                    InputID       = -1;
    void*                    SourceObject  = nullptr;
    uint8                    ActiveCount   = 0;
    bool                     InputPressed  = false;
    bool                     _bRemoveAfterActivation = false;
    bool                     _bPendingRemove = false;
};

struct FGameplayAbilityActivationInfo {
    uint8 ActivationMode = 0;
    bool  bCanBeEndedByOtherInstance = false;
};

struct FGameplayEventData {
    FGameplayTagContainer InstigatorTags;
    FGameplayTagContainer TargetTags;
};

struct FActivatableAbilitySet {
    TArray<FGameplayAbilitySpec> Items;
};

template<typename T>
struct TSoftObjectPtr {
    uint8 _data[0x28] = {};
};

// Replaces _BitScanReverse (Windows-only intrinsic).
inline uint32 CountLeadingZeros(uint32 v) {
    if (v == 0) return 32u;
    return static_cast<uint32>(__builtin_clz(static_cast<unsigned int>(v)));
}

constexpr int32 NumBitsPerDWORD       = 32;
constexpr int32 NumBitsPerDWORDLogTwo =  5;

template<int32 N>
class TInlineAllocator {
    template<int32 Sz, int32 Al> struct alignas(Al) TAlignedBytes { uint8 Pad[Sz]; };
    template<typename T> struct TCompatBytes : TAlignedBytes<sizeof(T), alignof(T)> {};
public:
    template<typename T>
    class ForElementType {
        friend class TBitArray;
    public:
        TCompatBytes<T> InlineData[N];
        T*              SecondaryData = nullptr;

        FORCEINLINE int32 NumInlineBits() const { return (int32)sizeof(T) * N * 8; }
        FORCEINLINE T&       operator[](int32 i)       { return *reinterpret_cast<T*>(&InlineData[i]); }
        FORCEINLINE const T& operator[](int32 i) const { return *reinterpret_cast<const T*>(&InlineData[i]); }
        FORCEINLINE T&       GetSecondaryElement(int32 i)       { return SecondaryData[i]; }
        FORCEINLINE const T& GetSecondaryElement(int32 i) const { return SecondaryData[i]; }
    };
};

class TBitArray {
    template<typename> friend class TSparseArray;

    // Returns pointer to the packed DWORD array (inline if small, heap if large).
    // Inline data sits at offset 0 of TBitArray (first field of Data), so
    // reinterpret_cast<uint32*>(this) is valid when NumBits < NumInlineBits.
    FORCEINLINE const uint32* Words() const {
        return (NumBits < Data.NumInlineBits())
            ? reinterpret_cast<const uint32*>(this)
            : Data.SecondaryData;
    }

public:
    class FSetBitIterator {
    public:
        FORCEINLINE FSetBitIterator(const TBitArray& Arr, int32 Start)
            : Array(const_cast<TBitArray&>(Arr))
            , DWORDIndex(Start >> NumBitsPerDWORDLogTwo)
            , Mask(1u << (Start & (NumBitsPerDWORD - 1)))
            , UnvisitedMask((~0u) << (Start & (NumBitsPerDWORD - 1)))
            , CurrentBit(Start)
            , BaseBit(Start & ~(NumBitsPerDWORD - 1))
        { if (Start != Arr.NumBits) FindNextSetBit(); }

        // End-sentinel constructor.
        FORCEINLINE explicit FSetBitIterator(const TBitArray& Arr)
            : Array(const_cast<TBitArray&>(Arr))
            , DWORDIndex(Arr.NumBits >> NumBitsPerDWORDLogTwo)
            , Mask(0), UnvisitedMask(0)
            , CurrentBit(Arr.NumBits), BaseBit(Arr.NumBits) {}

        FORCEINLINE FSetBitIterator& operator++() { UnvisitedMask &= ~Mask; FindNextSetBit(); return *this; }
        FORCEINLINE bool operator==(const FSetBitIterator& O) const { return CurrentBit == O.CurrentBit; }
        FORCEINLINE bool operator!=(const FSetBitIterator& O) const { return CurrentBit <  O.CurrentBit; }
        FORCEINLINE explicit operator bool() const { return CurrentBit < Array.NumBits; }
        FORCEINLINE int32 GetIndex() const { return CurrentBit; }

    private:
        TBitArray& Array;
        int32  DWORDIndex;
        uint32 Mask;
        uint32 UnvisitedMask;
        int32  CurrentBit;
        int32  BaseBit;

        void FindNextSetBit() {
            const uint32* W = Array.Words();
            if (!W) return;
            const int32 Total    = Array.NumBits;
            const int32 LastWord = (Total - 1) / NumBitsPerDWORD;
            if (Total <= DWORDIndex) return;

            uint32 Rem = W[DWORDIndex] & UnvisitedMask;
            while (!Rem) {
                ++DWORDIndex; BaseBit += NumBitsPerDWORD;
                if (DWORDIndex > LastWord) { CurrentBit = Total; return; }
                Rem = W[DWORDIndex]; UnvisitedMask = ~0u;
            }
            const uint32 Peel = Rem & (Rem - 1);
            Mask        = Peel ^ Rem;
            CurrentBit  = BaseBit + NumBitsPerDWORD - 1 - CountLeadingZeros(Mask);
            if (CurrentBit > Total) CurrentBit = Total;
        }
    };

    FORCEINLINE FSetBitIterator begin() const { return FSetBitIterator(*this, 0); }
    FORCEINLINE FSetBitIterator end()   const { return FSetBitIterator(*this); }
    FORCEINLINE int32 Num() const { return NumBits; }

private:
    TInlineAllocator<4>::ForElementType<uint32> Data;
    int32 NumBits = 0;
    int32 MaxBits = 0;
};

template<typename T>
union TSparseArrayElementOrListLink {
    T     ElementData;
    struct { int32 PrevFreeIndex; int32 NextFreeIndex; };
};

template<typename ArrayType>
class TSparseArray {
    template<typename> friend class TSet;
    using FSparseElem = TSparseArrayElementOrListLink<ArrayType>;
public:
    class FIterator {
    public:
        FORCEINLINE FIterator(TSparseArray& Arr, TBitArray::FSetBitIterator It)
            : SparseArray(Arr), BitIt(It) {}
        FORCEINLINE FIterator& operator++() { ++BitIt; return *this; }
        FORCEINLINE ArrayType& operator*() { return SparseArray.Data[BitIt.GetIndex()].ElementData; }
        FORCEINLINE bool operator==(const FIterator& O) const { return BitIt == O.BitIt; }
        FORCEINLINE bool operator!=(const FIterator& O) const { return BitIt != O.BitIt; }
    private:
        TSparseArray& SparseArray;
        TBitArray::FSetBitIterator BitIt;
    };

    FORCEINLINE FIterator begin() { return FIterator(*this, TBitArray::FSetBitIterator(AllocationFlags, 0)); }
    FORCEINLINE FIterator end()   { return FIterator(*this, TBitArray::FSetBitIterator(AllocationFlags)); }
    FORCEINLINE int32 Num() const { return Data.Num() - NumFreeIndices; }

private:
    TArray<FSparseElem> Data;
    TBitArray           AllocationFlags;
    int32               FirstFreeIndex = -1;
    int32               NumFreeIndices  =  0;
};

template<typename T>
class TSetElement {
public:
    T             Value;
    mutable int32 HashNextId;
    mutable int32 HashIndex;
};

template<typename K, typename V>
class TPair {
public:
    K First;
    V Second;
    FORCEINLINE K&       Key()         { return First; }
    FORCEINLINE const K& Key()   const { return First; }
    FORCEINLINE V&       Value()       { return Second; }
    FORCEINLINE const V& Value() const { return Second; }
};

template<typename SetType>
class TSet {
    using Elem = TSetElement<SetType>;
public:
    class FIterator {
    public:
        FORCEINLINE FIterator(TSet& S, typename TSparseArray<Elem>::FIterator It)
            : Set(S), SparseIt(It) {}
        FORCEINLINE FIterator& operator++() { ++SparseIt; return *this; }
        FORCEINLINE SetType& operator*()    { return (*SparseIt).Value; }
        FORCEINLINE bool operator==(const FIterator& O) const { return SparseIt == O.SparseIt; }
        FORCEINLINE bool operator!=(const FIterator& O) const { return SparseIt != O.SparseIt; }
    private:
        TSet& Set;
        typename TSparseArray<Elem>::FIterator SparseIt;
    };

    FORCEINLINE FIterator begin() { return FIterator(*this, Elements.begin()); }
    FORCEINLINE FIterator end()   { return FIterator(*this, Elements.end()); }
    FORCEINLINE int32 Num() const { return Elements.Num(); }

private:
    TSparseArray<Elem>                   Elements;
    TInlineAllocator<1>::ForElementType<int32> Hash;
    int32                                HashSize = 0;
};

template<typename K, typename V>
class TMap {
    using Pair = TPair<K, V>;
public:
    class FIterator {
    public:
        FORCEINLINE FIterator(TMap& M, typename TSet<Pair>::FIterator It)
            : Map(M), SetIt(It) {}
        FORCEINLINE FIterator& operator++() { ++SetIt; return *this; }
        FORCEINLINE Pair&      operator*()  { return *SetIt; }
        FORCEINLINE bool operator==(const FIterator& O) const { return SetIt == O.SetIt; }
        FORCEINLINE bool operator!=(const FIterator& O) const { return SetIt != O.SetIt; }
    private:
        TMap& Map;
        typename TSet<Pair>::FIterator SetIt;
    };

    FORCEINLINE FIterator begin() { return FIterator(*this, Pairs.begin()); }
    FORCEINLINE FIterator end()   { return FIterator(*this, Pairs.end()); }
    FORCEINLINE int32 Num() const { return Pairs.Num(); }

private:
    TSet<Pair> Pairs;
};

struct FUniqueNetIdRepl {
    uint8 _pad[0x20] = {};
};

class AActor;
class APawn;
class APlayerState;

struct FFortPlayerDeathReport {
    FGameplayTagContainer Tags;
    APlayerState*         KillerPlayerState = nullptr;
    APawn*                KillerPawn        = nullptr;
};

enum class EDeathCause : uint8 {
    Unspecified = 0, Pistol, Shotgun, Rifle, SMG, Sniper, Melee,
    GrenadeLauncher, RocketLauncher, Grenade, Minigun, Bow, Trap,
    FallDamage, OutsideSafeZone
};

class AFortPlayerState;

struct FDeathInfo {
    bool             bDBNO           = false;
    FVector          DeathLocation   {};
    float            Distance        = 0.f;
    EDeathCause      DeathCause      = EDeathCause::Unspecified;
    AFortPlayerState* FinisherOrDowner = nullptr;
};

enum ENetRole : uint8 {
    ROLE_None             = 0,
    ROLE_SimulatedProxy   = 1,
    ROLE_AutonomousProxy  = 2,
    ROLE_Authority        = 3,
};

enum ENetMode : uint8 {
    NM_Standalone,
    NM_DedicatedServer,
    NM_ListenServer,
    NM_Client,
    NM_MAX,
};

enum ETravelType : uint8 {
    TRAVEL_Absolute = 0,
    TRAVEL_Partial  = 1,
    TRAVEL_Relative = 2,
};

enum class ESpawnActorCollisionHandlingMethod : uint8 {
    Undefined = 0,
    AlwaysSpawn,
    AdjustIfPossibleButAlwaysSpawn,
    AdjustIfPossibleButDontSpawnIfColliding,
    DontSpawnIfColliding,
};

enum EMovementMode : uint8 {
    MOVE_None   = 0,
    MOVE_Walking,
    MOVE_NavWalking,
    MOVE_Falling,
    MOVE_Swimming,
    MOVE_Flying,
    MOVE_Custom,
};

#define AddressToFunction(addr, fn) \
    (fn) = reinterpret_cast<decltype(fn)>(addr)

inline bool IsBadReadPtr(const void* p, size_t) { return p == nullptr; }
