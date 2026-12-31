#pragma once
/* C interface of the Sammelsurium engine. GPL-3.0-or-later. */
#include <stdint.h>
#if defined(_WIN32) && defined(SAM_DLL)
#define SAM_API __declspec(dllexport)
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#define SAM_API EMSCRIPTEN_KEEPALIVE
#else
#define SAM_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
#define SAM_CH 34 /* 0,1 = mix, 2+2k = channel k left, 3+2k = right */
SAM_API void sam_root(const char* resourceDir);
SAM_API void* sam_create(float sampleRate);
SAM_API void sam_destroy(void*);
SAM_API void sam_rate(void*, float sampleRate);
SAM_API int sam_add(void*, int id, const char* plugin, const char* model); /* 1 ok */
SAM_API void sam_remove(void*, int id);
SAM_API void sam_clear(void*);
SAM_API int sam_cable(void*, int cid, int om, int op, int im, int ip);
SAM_API void sam_uncable(void*, int cid);
SAM_API void sam_param(void*, int id, int p, float v);
SAM_API float sam_get(void*, int id, int p);
SAM_API int sam_params(void*, int id, float* out, int max);
SAM_API int sam_lights(void*, int id, float* out, int max);
SAM_API void sam_action(void*, int id, int what); /* 0 reset 1 randomize 2 bypass on 3 bypass off */
SAM_API const char* sam_state(void*, int id);
SAM_API void sam_setstate(void*, int id, const char* json);
SAM_API void sam_transport(void*, float bpm, int playing, double ppq); /* ppq < 0: free running */
SAM_API void sam_tempo(void*, int id, int p, double base, double mul, double off); /* parameter p follows the tempo: bpm = base^v * mul + off, base 0: v * mul + off; p < 0 sets it free */
SAM_API void sam_midi(void*, int status, int d1, int d2);
SAM_API void sam_process(void*, float** out, int frames);
SAM_API float* sam_buffer(void*);                 /* SAM_CH * 128 floats, used by the browser */
SAM_API void sam_block(void*, int frames);
SAM_API float sam_meter(void*, int ch);           /* peak of the 16 channels, then the mix */
SAM_API int sam_load(void*, const char* patchJson);
SAM_API void sam_pack(const unsigned char* data, int size); /* unpacks samples below the resource directory */
#ifdef __cplusplus
}
#endif
