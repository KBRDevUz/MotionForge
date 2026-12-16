#ifndef MOTIONFORGE_PLUGIN_ABI_H
#define MOTIONFORGE_PLUGIN_ABI_H
#include <stddef.h>
#include <stdint.h>
#ifdef _WIN32
#ifdef MFPLUGIN_HOST
#define MFPLUGIN_EXPORT
#else
#define MFPLUGIN_EXPORT __declspec(dllexport)
#endif
#define MFPLUGIN_CALL __cdecl
#else
#define MFPLUGIN_EXPORT __attribute__((visibility("default")))
#define MFPLUGIN_CALL
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* All buffers are host-owned. Do not retain pointers or free them.
 * UTF-8 MFW1 request/response, byte lengths without a terminating NUL.
 * Return 0 on success. On failure return nonzero, never throw across ABI. */
typedef int32_t (MFPLUGIN_CALL *mfplugin_run_v1_fn)(const char*,size_t,char*,size_t,size_t*);
MFPLUGIN_EXPORT int32_t MFPLUGIN_CALL mfplugin_run_v1(const char* request,size_t request_len,char* response,size_t response_capacity,size_t* response_len);
#ifdef __cplusplus
}
#endif
#endif
