#pragma once
#include <stdlib.h>
static inline void* aligned_alloc_16(size_t n) { return aligned_alloc(16, (n + 15) & ~(size_t) 15); }
static inline void aligned_free_16(void* p) { free(p); }
