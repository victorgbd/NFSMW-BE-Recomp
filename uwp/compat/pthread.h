#pragma once
// the one pthread call the game's sources make (src/d3d/render_thread.cpp names its thread)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>

using pthread_t = HANDLE;
inline pthread_t pthread_self() { return GetCurrentThread(); }
inline int pthread_setname_np(pthread_t t, const char* name) {
    std::wstring w(name, name + std::char_traits<char>::length(name));
    return FAILED(SetThreadDescription(t, w.c_str()));
}
