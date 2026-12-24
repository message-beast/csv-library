#pragma once

void Memcpy(void* destination, void* source, long length);

#if defined(__x86_64__)
    #define MEMCPY(dest, src, len) Memcpy((void*)dest, (void*)src, len)
#else
    #define MEMCPY(dest, src, len) memcpy(dest, src, len)
#endif
