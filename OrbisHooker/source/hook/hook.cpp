// OrbisHookah, Copyright @2026 apfelteesaft

#include "hook.h"
#include "memory.h"
#include "pattern.h"

#include <string.h>
#include <stdarg.h>
#include <stdio.h>

// ---------------------------------------------------------------------------
// PS4 kernel module API
//
// These symbols are resolved from libkernel_stub at link time.  We declare
// them ourselves so this file has no hard dependency on the OpenOrbis
// libkernel.h layout, which differs across SDK versions.
//
// sceKernelGetModuleList  – enumerate loaded module handles
// sceKernelGetModuleInfo  – query name, segments, etc. for one module
// ---------------------------------------------------------------------------
extern "C" {

typedef int32_t OrbisKernelModule;

struct OrbisKernelModuleSegmentInfo {
    uint64_t address;  // virtual base address of this segment
    uint32_t size;     // byte size of this segment
    uint32_t prot;     // mprotect-style flags: 1=R, 2=W, 4=X
};

// Caller must set info->size = sizeof(*info) before calling.
struct OrbisKernelModuleInfo {
    uint64_t                     size;           // sizeof(OrbisKernelModuleInfo)
    OrbisKernelModule            handle;
    char                         name[256];
    OrbisKernelModuleSegmentInfo segmentInfo[4];
    uint32_t                     numSegments;
    uint8_t                      fingerprint[20];
};

int sceKernelGetModuleList(int                flag,
                           OrbisKernelModule* pArray,
                           int                numMax,
                           int*               pNumModules);

int sceKernelGetModuleInfo(OrbisKernelModule       handle,
                           OrbisKernelModuleInfo*  pInfo);

} // extern "C"

namespace Hookah {

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------

// 14-byte absolute indirect JMP for x86_64:
//   FF 25 00 00 00 00        jmp qword ptr [rip+0]
//   XX XX XX XX XX XX XX XX  64-bit destination address
//
// Using an absolute JMP (rather than the 5-byte near JMP) is mandatory on
// PS4 because ASLR places the SPRX and the EBOOT potentially more than 2 GB
// apart, exceeding the range of a rel32 operand.
static constexpr int kPatchSize      = 14;
static constexpr int kMaxHooks       = 128;

// Each trampoline holds the original bytes plus a JMP-back, so allocate
// twice the patch size (28 bytes; rounded to 32 for alignment).
static constexpr int kTrampolineSize = kPatchSize * 2;

// ---------------------------------------------------------------------------
// Internal hook record
// ---------------------------------------------------------------------------

struct HookEntry {
    void*    target;                   // original function address
    void*    detour;                   // our replacement function
    void**   original;                 // caller's pointer that receives trampoline
    uint8_t* trampoline;               // allocated executable trampoline buffer
    uint8_t  savedBytes[kPatchSize];   // bytes overwritten at target+0
    bool     enabled;                  // true → JMP patch is live in target
    bool     valid;                    // true → slot is in use
};

// ---------------------------------------------------------------------------
// Global state
// ---------------------------------------------------------------------------

static bool      g_initialized = false;
static HookEntry g_hooks[kMaxHooks];
static int       g_hookCount   = 0;
static int       g_failedHooks = 0;
static uintptr_t g_moduleBase  = 0;
static size_t    g_moduleSize  = 0;
static char      g_lastError[512];

// ---------------------------------------------------------------------------
// Error recording
// ---------------------------------------------------------------------------

static void SetError(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_lastError, sizeof(g_lastError), fmt, ap);
    va_end(ap);
}

static void ClearError() {
    g_lastError[0] = '\0';
}

// ---------------------------------------------------------------------------
// x86_64 JMP encoding
// ---------------------------------------------------------------------------

// Write a 14-byte absolute indirect JMP at dst that redirects execution to
// the address stored immediately after the opcode bytes.
//
//   dst[0..5]  = FF 25 00 00 00 00   (jmp [rip+0])
//   dst[6..13] = 64-bit target address
//
// When the CPU executes "jmp [rip+0]", rip already points to dst+6 (the
// next instruction), so [rip+0] dereferences the 8 bytes at dst+6.
static void WriteAbsJmp(uint8_t* dst, uintptr_t target) {
    dst[0] = 0xFF;
    dst[1] = 0x25;
    dst[2] = 0x00;
    dst[3] = 0x00;
    dst[4] = 0x00;
    dst[5] = 0x00;
    *reinterpret_cast<uint64_t*>(dst + 6) = target;
}

// ---------------------------------------------------------------------------
// Module base resolution
// ---------------------------------------------------------------------------

uintptr_t GetBase() {
    if (g_moduleBase != 0) return g_moduleBase;

    OrbisKernelModule handles[256];
    int count = 0;

    if (sceKernelGetModuleList(0, handles, 256, &count) != 0) {
        SetError("sceKernelGetModuleList failed");
        return 0;
    }

    for (int i = 0; i < count; i++) {
        OrbisKernelModuleInfo info;
        memset(&info, 0, sizeof(info));
        info.size = sizeof(info);

        if (sceKernelGetModuleInfo(handles[i], &info) != 0)
            continue;

        // The main executable is identified by "eboot" in its name.
        // As a fallback we also check module index 0, which is always the
        // primary module on PS4.
        bool isMain = (strstr(info.name, "eboot") != nullptr) || (i == 0);
        if (!isMain) continue;

        // Find the first executable segment — that is the .text section.
        for (uint32_t s = 0; s < info.numSegments && s < 4; s++) {
            if (info.segmentInfo[s].prot & 0x04 /* PROT_EXEC */) {
                g_moduleBase = static_cast<uintptr_t>(info.segmentInfo[s].address);
                g_moduleSize = static_cast<size_t>(info.segmentInfo[s].size);
                return g_moduleBase;
            }
        }
    }

    SetError("Failed to locate main executable (.text) segment");
    return 0;
}

size_t GetModuleSize() {
    if (g_moduleBase == 0) GetBase();
    return g_moduleSize;
}

uintptr_t ResolveAddress(uintptr_t offset) {
    return GetBase() + offset;
}

// ---------------------------------------------------------------------------
// Hook table helpers
// ---------------------------------------------------------------------------

static HookEntry* FindEntry(void* target) {
    for (int i = 0; i < g_hookCount; i++) {
        if (g_hooks[i].valid && g_hooks[i].target == target)
            return &g_hooks[i];
    }
    return nullptr;
}

static HookEntry* AllocEntry() {
    if (g_hookCount >= kMaxHooks) {
        SetError("Hook table full (limit = %d)", kMaxHooks);
        return nullptr;
    }
    HookEntry* e = &g_hooks[g_hookCount++];
    memset(e, 0, sizeof(*e));
    return e;
}

// ---------------------------------------------------------------------------
// Patch install / remove
// ---------------------------------------------------------------------------

// Write the JMP detour into the target function.  Called when a hook is enabled.
static bool InstallPatch(HookEntry& e) {
    uint8_t jmp[kPatchSize];
    WriteAbsJmp(jmp, reinterpret_cast<uintptr_t>(e.detour));

    if (!SafeWrite(e.target, jmp, kPatchSize)) {
        SetError("SafeWrite failed patching target %p", e.target);
        return false;
    }
    e.enabled = true;
    return true;
}

// Restore the original bytes at the target.  Called when a hook is disabled.
static bool RemovePatch(HookEntry& e) {
    if (!SafeWrite(e.target, e.savedBytes, kPatchSize)) {
        SetError("SafeWrite failed restoring target %p", e.target);
        return false;
    }
    e.enabled = false;
    return true;
}

// Build the trampoline and record the hook in the table.
// The target function is NOT yet patched; call EnableHook() to activate.
//
// Trampoline layout (kTrampolineSize bytes):
//
//   [0 .. kPatchSize-1]
//       Copy of the first kPatchSize bytes of the original function.
//
//   [kPatchSize .. 2*kPatchSize-1]
//       Absolute JMP back to target+kPatchSize, resuming the original flow.
//
// When the detour calls (*original)(...), execution:
//   1. Runs the copied original bytes in the trampoline.
//   2. JMPs to target+kPatchSize.
//   3. Continues the rest of the original function normally.
//
// LIMITATION: if the first kPatchSize bytes of the target contain
// RIP-relative instructions (e.g. "mov rax, [rip+X]"), those references
// will resolve incorrectly from the trampoline's new address.  A proper
// solution requires an x86 length-disassembler to copy only complete
// instructions and fix up their operands.  For most function prologues on
// PS4 (push rbp; mov rbp,rsp; sub rsp,N; …), this is not a problem.
static bool CreateHook(HookEntry& e) {
    // Allocate executable memory for the trampoline.
    e.trampoline = reinterpret_cast<uint8_t*>(AllocateExecutable(kTrampolineSize));
    if (!e.trampoline) {
        SetError("Trampoline allocation failed");
        return false;
    }

    // Save the original bytes we are about to overwrite.
    memcpy(e.savedBytes, e.target, kPatchSize);

    // Part 1: copy original bytes to trampoline.
    memcpy(e.trampoline, e.target, kPatchSize);

    // Part 2: emit JMP back to target+kPatchSize.
    WriteAbsJmp(e.trampoline + kPatchSize,
                reinterpret_cast<uintptr_t>(e.target) + kPatchSize);

    // Give the caller a usable function pointer to the trampoline.
    if (e.original)
        *e.original = e.trampoline;

    return true; // hook created but NOT yet enabled
}

// ---------------------------------------------------------------------------
// Public lifecycle
// ---------------------------------------------------------------------------

bool Initialize() {
    if (g_initialized) {
        SetError("Already initialized; call Uninitialize() first");
        return false;
    }
    memset(g_hooks, 0, sizeof(g_hooks));
    g_hookCount    = 0;
    g_failedHooks  = 0;
    g_moduleBase   = 0;
    g_moduleSize   = 0;
    g_lastError[0] = '\0';
    g_initialized  = true;
    return true;
}

bool Uninitialize() {
    if (!g_initialized) return false;

    // Disable all active hooks first so the target functions are restored.
    DisableAllHooks();

    // Free every trampoline buffer.
    for (int i = 0; i < g_hookCount; i++) {
        if (g_hooks[i].valid && g_hooks[i].trampoline) {
            FreeExecutable(g_hooks[i].trampoline, kTrampolineSize);
            g_hooks[i].trampoline = nullptr;
        }
    }

    memset(g_hooks, 0, sizeof(g_hooks));
    g_hookCount    = 0;
    g_failedHooks  = 0;
    g_moduleBase   = 0;
    g_moduleSize   = 0;
    g_initialized  = false;
    return true;
}

// ---------------------------------------------------------------------------
// Public hook installation
// ---------------------------------------------------------------------------

bool Hook(void* target, void* detour, void** original) {
    ClearError();

    if (!g_initialized) { SetError("Not initialized");              return false; }
    if (!target)         { SetError("target is null");              return false; }
    if (!detour)         { SetError("detour is null");              return false; }
    if (FindEntry(target)) {
        SetError("target %p is already hooked", target);
        return false;
    }

    HookEntry* e = AllocEntry();
    if (!e) return false;

    e->target   = target;
    e->detour   = detour;
    e->original = original;
    e->valid    = true;
    e->enabled  = false;

    if (!CreateHook(*e)) {
        // Roll back: the slot is invalid, decrement the count.
        e->valid = false;
        g_hookCount--;
        g_failedHooks++;
        return false;
    }
    return true;
}

bool HookPattern(const char* pattern, void* detour, void** original) {
    ClearError();

    if (!g_initialized) { SetError("Not initialized");    return false; }
    if (!pattern)        { SetError("pattern is null");   return false; }
    if (!detour)         { SetError("detour is null");    return false; }

    uintptr_t base = GetBase();
    if (!base) return false; // GetBase already called SetError

    void* addr = ScanPattern(base, GetModuleSize(), pattern);
    if (!addr) {
        SetError("Pattern not found: \"%s\"", pattern);
        g_failedHooks++;
        return false;
    }

    return Hook(addr, detour, original);
}

bool HookPatternMask(const char* bytes,
                     const char* mask,
                     size_t      len,
                     void*       detour,
                     void**      original)
{
    ClearError();

    if (!g_initialized) { SetError("Not initialized");  return false; }
    if (!bytes || !mask) { SetError("null bytes/mask"); return false; }
    if (!detour)         { SetError("detour is null");  return false; }

    uintptr_t base = GetBase();
    if (!base) return false;

    void* addr = ScanPatternMask(base, GetModuleSize(), bytes, mask, len);
    if (!addr) {
        SetError("Pattern (mask form) not found");
        g_failedHooks++;
        return false;
    }

    return Hook(addr, detour, original);
}

// ---------------------------------------------------------------------------
// Public hook control
// ---------------------------------------------------------------------------

bool EnableHook(void* target) {
    ClearError();
    HookEntry* e = FindEntry(target);
    if (!e) { SetError("No hook registered for %p", target); return false; }
    if (e->enabled) return true; // already active — not an error
    return InstallPatch(*e);
}

bool DisableHook(void* target) {
    ClearError();
    HookEntry* e = FindEntry(target);
    if (!e) { SetError("No hook registered for %p", target); return false; }
    if (!e->enabled) return true;
    return RemovePatch(*e);
}

bool EnableAllHooks() {
    bool ok = true;
    for (int i = 0; i < g_hookCount; i++) {
        if (g_hooks[i].valid && !g_hooks[i].enabled)
            ok &= InstallPatch(g_hooks[i]);
    }
    return ok;
}

bool DisableAllHooks() {
    bool ok = true;
    for (int i = 0; i < g_hookCount; i++) {
        if (g_hooks[i].valid && g_hooks[i].enabled)
            ok &= RemovePatch(g_hooks[i]);
    }
    return ok;
}

// ---------------------------------------------------------------------------
// Public diagnostics
// ---------------------------------------------------------------------------

HookStats GetStats() {
    HookStats s{};
    s.totalHooks  = g_hookCount;
    s.failedHooks = g_failedHooks;
    for (int i = 0; i < g_hookCount; i++) {
        if (g_hooks[i].valid && g_hooks[i].enabled)
            s.activeHooks++;
    }
    return s;
}

const char* GetLastError() {
    return (g_lastError[0] != '\0') ? g_lastError : nullptr;
}

} // namespace Hookah
