#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

using int8   = int8_t;
using int16  = int16_t;
using int32  = int32_t;
using int64  = int64_t;
using uint8  = uint8_t;
using uint16 = uint16_t;
using uint32 = uint32_t;
using uint64 = uint64_t;

#define FORCEINLINE   __attribute__((always_inline)) inline
#define FORCENOINLINE __attribute__((noinline))
#define ALIGN(n)      __attribute__((aligned(n)))

namespace Platform {

void Sleep(unsigned int seconds);
void SleepMs(unsigned int ms);
void* AllocateExecutableMemory(size_t size);
void FreeExecutableMemory(void* ptr, size_t size);
void Log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
uintptr_t GetImageBase();
size_t GetImageSize();

} // namespace Platform
