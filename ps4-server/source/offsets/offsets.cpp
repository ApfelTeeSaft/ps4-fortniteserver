#include "offsets.h"
#include "../platform/platform.h"

#include "../../OrbisHooker/source/hook/pattern.h"

static uintptr_t ScanOrFail(const char* name,
                             const char* pattern,
                             bool bRelative = false,
                             int relOffset = 0)
{
    uintptr_t base = Platform::GetImageBase();
    size_t    size = Platform::GetImageSize();

    void* addr = Hookah::ScanPattern(base, size, pattern);
    if (!addr) {
        Platform::Log("[PS4GS][FATAL] Pattern not found: %s\n", name);
        return 0;
    }

    uintptr_t result = reinterpret_cast<uintptr_t>(addr);
    if (bRelative) {
        // Decode a 32-bit signed displacement at result+relOffset.
        result = (result + relOffset + 4) +
                 *reinterpret_cast<int32_t*>(result + relOffset);
    }
    return result;
}
uintptr_t Offsets_ScanOrFail(const char* name,
                              const char* pattern,
                              bool        bRelative,
                              int         relOffset)
{
    return ScanOrFail(name, pattern, bRelative, relOffset);
}
