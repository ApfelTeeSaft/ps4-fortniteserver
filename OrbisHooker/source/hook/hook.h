// OrbisHookah, Copyright @2026 apfelteesaft

#pragma once
#include <stdint.h>
#include <stddef.h>

namespace Hookah {

// ---------------------------------------------------------------------------
// Diagnostics
// ---------------------------------------------------------------------------

struct HookStats {
    int totalHooks;  // hooks successfully created (enabled or disabled)
    int activeHooks; // hooks currently installed in target memory
    int failedHooks; // hooks that failed at creation or scan time
};

// ---------------------------------------------------------------------------
// Module / address helpers
//
// OrbisHookah resolves the main executable (eboot.bin) at runtime by
// walking the PS4 module list via sceKernelGetModuleList / sceKernelGetModuleInfo.
// All offsets passed to ResolveAddress() are relative to that base.
// ---------------------------------------------------------------------------

// Return the base virtual address of the main executable.
// Result is cached after the first call.  Returns 0 on failure.
uintptr_t GetBase();

// Return the byte-size of the main executable's executable segment.
size_t GetModuleSize();

// Return GetBase() + offset.  Convenience wrapper for absolute-offset hooks.
uintptr_t ResolveAddress(uintptr_t offset);

// ---------------------------------------------------------------------------
// Lifecycle
//
// Initialize() must be called before any Hook*() function.
// Uninitialize() disables all active hooks, frees trampolines, and resets state.
// Calling Initialize() a second time without Uninitialize() returns false.
// ---------------------------------------------------------------------------

bool Initialize();
bool Uninitialize();

// ---------------------------------------------------------------------------
// Hook installation
//
// Hook() and HookPattern() create a hook entry in an internal table and build
// a trampoline but do NOT yet patch the target.  Call EnableHook() or
// EnableAllHooks() to activate the patches.  This two-phase design mirrors
// MinHook's MH_CreateHook / MH_EnableHook separation.
//
// On success, *original is set to the trampoline entry point, which can be
// called to invoke the original function even while the hook is active.
//
// Hook() will fail (and return false) if the same target is registered twice.
// ---------------------------------------------------------------------------

// Hook the function at an absolute virtual address.
bool Hook(void* target, void* detour, void** original);

// Scan the main executable for an AOB pattern and hook the first match.
//   pattern – space-delimited hex string, e.g. "48 89 E5 48 83 EC ??"
//             where "??" (or "?") is a wildcard byte.
bool HookPattern(const char* pattern, void* detour, void** original);

// MinHook-compatible variant: raw byte array + 'x'/'?' mask string.
//   bytes – the byte values to search for
//   mask  – parallel string: 'x' = must match, '?' = wildcard
//   len   – number of bytes / mask chars
bool HookPatternMask(const char* bytes,
                     const char* mask,
                     size_t      len,
                     void*       detour,
                     void**      original);

// ---------------------------------------------------------------------------
// Hook control
// ---------------------------------------------------------------------------

// Activate a previously created hook.  Writes the JMP patch into the target.
bool EnableHook(void* target);

// Deactivate a hook.  Restores the original bytes at the target.
// The trampoline stays valid; *original continues to work correctly.
bool DisableHook(void* target);

// Enable / disable every hook in the internal table.
bool EnableAllHooks();
bool DisableAllHooks();

// ---------------------------------------------------------------------------
// Diagnostics
// ---------------------------------------------------------------------------

HookStats   GetStats();

// Returns a human-readable description of the last error, or nullptr if none.
const char* GetLastError();

} // namespace Hookah
