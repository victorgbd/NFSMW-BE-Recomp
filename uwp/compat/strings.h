#pragma once
// POSIX's case-blind compares, as the game's sources call them
#include <string.h>

inline int strcasecmp(const char* a, const char* b) { return _stricmp(a, b); }
inline int strncasecmp(const char* a, const char* b, size_t n) { return _strnicmp(a, b, n); }
