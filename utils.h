#pragma once
#include "memcpy.h"
#include "basic.h"
#include <stdio.h>
#include "mm.h"

#define DEBUG_MODE

__attribute__((noreturn)) void panic(int i);
#define DECLARE_GIVE_STRING_FUNCTION \
static inline __attribute__((hot, aligned(64), always_inline)) char* giveString(const char* string, int startingIndex, int endingIndex) {\
    int size = endingIndex - startingIndex;\
    if (__builtin_expect(size == 0, 0)) return NULL;\
    char* newString = allocateString(size + 1);\
    if (__builtin_expect(newString == NULL, 0)) {\
        perror("failed to allocate memory!\n");\
        panic(-1);\
    }\
    MEMCPY(newString, string + startingIndex, size);\
    newString[size] = '\0';\
    return newString;\
}\

__attribute__((hot, aligned(64))) void freeDf(DF** __df);



#ifdef DEBUG_MODE

    #define DEBUG printf("######DEBUG %s %i\n", __FILE__, __LINE__);
#else
    #define DEBUG
#endif
