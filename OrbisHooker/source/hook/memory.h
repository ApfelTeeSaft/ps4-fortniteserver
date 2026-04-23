// OrbisHookah, Copyright @2026 apfelteesaft

#pragma once
#include <stddef.h>
#include <stdint.h>

namespace Hookah {

// PS4 (FreeBSD x86_64) page size. mprotect requires page-aligned addresses.
// PS4 uses 16 KB pages (0x4000).
static constexpr size_t kPageSize = 0x4000;

// Allocate a block of memory that is simultaneously readable, writable, and
// executable.  Used to hold generated trampoline code.
// Returns nullptr on failure.
void* AllocateExecutable(size_t size);

// Free memory allocated by AllocateExecutable.
void FreeExecutable(void* addr, size_t size);

// Change the protection flags of a memory region.
// 'prot' uses the standard POSIX PROT_READ / PROT_WRITE / PROT_EXEC flags.
// Internally aligns the range to PS4 page boundaries.
// Returns true on success.
bool ProtectMemory(void* address, size_t size, int prot);

// Write 'size' bytes from 'src' to 'dst', even if 'dst' is a read-only or
// execute-only region.  Temporarily grants RWX, copies, then restores RX.
// Returns true on success.
bool SafeWrite(void* dst, const void* src, size_t size);

} // namespace Hookah
