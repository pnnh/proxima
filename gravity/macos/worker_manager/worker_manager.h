#pragma once
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void WorkerManagerStart(void);
void WorkerManagerStop(void);

typedef void (*GenerateCallback)(const char* result, const char* error, void* ctx);
void WorkerManagerGenerate(const char* prompt, GenerateCallback cb, void* ctx);

// Asks the worker process to load the given model file (filename only, e.g.
// "my-model.gguf"). The worker searches its own candidate directories.
// cb is called on the main queue:
//   success → result=nullptr, error=nullptr
//   failure → result=nullptr, error=<message>
typedef void (*LoadModelCallback)(const char* error, void* ctx);
void WorkerManagerLoadModel(const char* filename, LoadModelCallback cb, void* ctx);

bool WorkerManagerIsRunning(void);

typedef void (*CrashCallback)(void* ctx);
void WorkerManagerSetCrashCallback(CrashCallback cb, void* ctx);

#ifdef __cplusplus
}
#endif
