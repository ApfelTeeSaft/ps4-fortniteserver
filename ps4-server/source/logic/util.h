#pragma once

#include "../platform/platform.h"
#include "../sdk/basic_types.h"
#include <stdlib.h>
#include <math.h>

constexpr float PI      = 3.14159265358979323846f;
constexpr float INV_PI  = 0.31830988618f;
constexpr float HALF_PI = 1.57079632679f;

inline void Error(const char* msg, bool bExit = false) {
    Platform::Log("[PS4GS][ERROR] %s\n", msg);
    if (bExit) exit(1);
}

#define CheckNullFatal(x, y) do { if (!(x)) Error((y), true); } while (0)


#define EXECUTE_ONE_TIME if (([] { static bool _first = true; bool _was = _first; _first = false; return _was; }()))

template<typename T>
inline auto Merge(T v) { return v; }

template<typename T, typename... Ts>
inline auto Merge(T var1, Ts... vars) {
    return reinterpret_cast<T*>(int64_t(var1) + int64_t(Merge(vars...)));
}

namespace Utils {

static FORCEINLINE void sinCos(float* outSin, float* outCos, float val) {
    float q = (INV_PI * 0.5f) * val;
    q = (val >= 0.f) ? (float)(int)(q + 0.5f) : (float)(int)(q - 0.5f);
    float y = val - (2.f * PI) * q;

    float sign = 1.f;
    if      (y >  HALF_PI) { y = PI - y;  sign = -1.f; }
    else if (y < -HALF_PI) { y = -PI - y; sign = -1.f; }

    float y2   = y * y;
    *outSin = (((((-2.3889859e-08f * y2 + 2.7525562e-06f) * y2
                  - 0.00019840874f) * y2 + 0.0083333310f) * y2
                - 0.16666667f) * y2 + 1.f) * y;

    float p = ((((-2.6051615e-07f * y2 + 2.4760495e-05f) * y2
                  - 0.0013888378f) * y2 + 0.041666638f) * y2
                - 0.5f) * y2 + 1.f;
    *outCos = sign * p;
}

static inline FQuat RotToQuat(const FRotator& rot) {
    const float D2R = PI / 180.f;
    const float H   = D2R / 2.f;
    float SP, SY, SR, CP, CY, CR;
    sinCos(&SP, &CP, rot.Pitch * H);
    sinCos(&SY, &CY, rot.Yaw   * H);
    sinCos(&SR, &CR, rot.Roll  * H);

    FQuat q;
    q.X = CR * SP * SY - SR * CP * CY;
    q.Y = -CR * SP * CY - SR * CP * SY;
    q.Z = CR * CP * SY - SR * SP * CY;
    q.W = CR * CP * CY + SR * SP * SY;
    return q;
}

static inline FRotator VecToRot(const FVector& v) {
    FRotator r;
    r.Yaw   = atan2f(v.Y, v.X) * (180.f / PI);
    r.Pitch = atan2f(v.Z, sqrtf(v.X*v.X + v.Y*v.Y)) * (180.f / PI);
    r.Roll  = 0.f;
    return r;
}

static inline float FRand() {
    return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
}

template<typename T>
static inline T Max(T a, T b) { return a > b ? a : b; }

static inline int RandomIntInRange(int lo, int hi) {
    return lo + (rand() % (hi - lo + 1));
}

} // namespace Utils
