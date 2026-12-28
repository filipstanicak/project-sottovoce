// What another library may call. In the editor every module is a library of its own, and
// SottovoceCore.Build.cs says so with SV_SHARED; in a game or a test everything is one program
// and this is nothing. Without Unreal's own macro, which would bring an Unreal header with it.
#pragma once

#if defined(SV_SHARED) && defined(_MSC_VER)
#pragma warning(disable : 4251)  // Standard containers cross over: one compiler builds both sides.
#endif

#if !defined(SV_SHARED)
#define SV_API
#elif !defined(_WIN32)
#define SV_API __attribute__((visibility("default")))
#elif defined(SV_INSIDE)
#define SV_API __declspec(dllexport)
#else
#define SV_API __declspec(dllimport)
#endif
