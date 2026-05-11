#pragma once
#include "common/services/model_loader/model_loader.h"

// Returns the process-wide singleton ModelLoader.
WorkerAI::ModelLoader& GetLoader();

// Message handler declared with void* to avoid xpc_connection_t / xpc_object_t
// ABI mismatch between C++ (.cpp) and ObjC++ (.mm) compilation modes.
// main.mm casts to the correct XPC types when calling.
#ifdef __cplusplus
extern "C" {
#endif

void KWHandleMessage(void* peer, void* event);

#ifdef __cplusplus
}
#endif
