#pragma once
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void WorkerManagerStart(void);
void WorkerManagerStop(void);

typedef void (*GenerateCallback)(const char* result, const char* error, void* ctx);
void WorkerManagerGenerate(const char* prompt, GenerateCallback cb, void* ctx);

bool WorkerManagerIsRunning(void);

#ifdef __cplusplus
}
#endif
