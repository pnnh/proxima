// KeplerWorker-Bridging-Header.h
// Swift-to-C bridge. Pure C declarations only — no C++ headers.
// <xpc/xpc.h> is a C header; safe to include here.

#pragma once
#include <xpc/xpc.h>

// extern "C" is required because SWIFT_OBJC_INTEROP_MODE = objcxx causes the
// bridging header to be compiled as ObjC++. Without this guard, C function
// declarations get C++ name mangling and won't resolve to the extern "C"
// definitions in xpc_handler.cpp.
#ifdef __cplusplus
extern "C" {
#endif

// Loads the default GGUF model at startup.
void KWTryLoadDefaultModel(void);

// Dispatches an incoming XPC message.
// Declared here with proper XPC types for Swift interop.
// Implementation in xpc_handler.cpp uses void* internally (same ABI).
void KWHandleMessage(xpc_connection_t peer, xpc_object_t event);

#ifdef __cplusplus
}
#endif
