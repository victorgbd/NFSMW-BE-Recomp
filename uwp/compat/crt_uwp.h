#pragma once
// included before every host source of the UWP build (uwp/uwp.cmake): the POSIX bits the shared sources call
#include <ctime>

inline struct tm* localtime_r(const time_t* t, struct tm* out) { return localtime_s(out, t) == 0 ? out : nullptr; }
inline struct tm* gmtime_r(const time_t* t, struct tm* out) { return gmtime_s(out, t) == 0 ? out : nullptr; }
