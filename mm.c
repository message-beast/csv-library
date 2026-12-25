#include "basic.h"
#include "types.h"
#include <stdlib.h>
#include "utils.h"
#include "memcpy.h"
typedef struct Memory {
    void* memory;
    long start;
    long capacity;
    struct Memory* next;
} __attribute__((packed, designated_init)) Memory;

__attribute__((section(".data"), aligned(64))) Memory* rowPack = NULL;
__attribute__((section(".data"), aligned(64))) Memory* singleSlot = NULL;
__attribute__((section(".data"), aligned(64))) Memory* pureString = NULL;

static inline __attribute__((always_inline)) void initializeRowPack() {
    Memory* m = malloc(sizeof(Memory));
    if (__builtin_expect(m == NULL, 0)) {
        perror("failed to allocate space for memory bumper!\n");
        panic(-1);
    }
    rowPack = m;
    long size = sizeof(Data*) * __INITIAL_CAPACITY_OF_ROWS;
    Data** __mem = malloc(size);
    if (__builtin_expect(__mem == NULL, 0)) {
        perror("failed to allocate the bump arena for row pack!\n");
        panic(-1);
    }
    rowPack->memory = __mem;
    rowPack->capacity = size;
    rowPack->start = 0;
    rowPack->next = 0;
}


static inline __attribute__((always_inline)) void initializeSingleSlot() {
    Memory* m = malloc(sizeof(Memory));
    if (__builtin_expect(m == NULL, 0)) {
        perror("failed to allocate space for memory bumper!\n");
        panic(-1);
    }
    singleSlot = m;
    int size = (__INITIAL_CAPACITY_OF_ROWS * INITIAL_CAPACITY_OF_HEADERS);
    long size_bytes = sizeof(Data) * size;
    Data* __mem = malloc(size_bytes);
    if (__builtin_expect(__mem == NULL, 0)) {
        perror("failed to allocate arena for single slots!\n");
        panic(-1);
    }
    singleSlot->memory = __mem;
    singleSlot->capacity = size_bytes;
    singleSlot->start = 0;
    singleSlot->next = NULL;
}


static inline __attribute__((always_inline)) void initializePureString() {
    Memory* m = malloc(sizeof(Memory));
    if (__builtin_expect(m == NULL, 0)) {
        perror("failed to allocate space for memory bumper!\n");
        panic(-1);
    }
    pureString = m;
    int size = __INITIAL_CAPACITY_OF_PURE_STRINGS;
    char* __mem = malloc(size);
    if (__builtin_expect(__mem == NULL, 0)) {
        perror("failed to allocate arena for pureStrings!\n");
        panic(-1);
    }
    pureString->memory = __mem;
    pureString->capacity = size;
    pureString->start = 0;
    pureString->next = NULL;
}



__attribute__((constructor, no_reorder)) void initalizeMemory() {
    initializeRowPack();
    initializeSingleSlot();
    initializePureString();
}


static inline __attribute__((always_inline)) void freeArena(Memory** __m) {
    Memory* m = *(__m);
    while (m != NULL) {
        Memory* next = m->next;
        free(m->memory);
        free(m);
        m = next;
    }
    m = NULL;
}

__attribute__((hot, aligned(64), warn_unused_result)) void* allocateRowPack(long size) {
    if (__builtin_expect((size & 0xffffffffffffffff) == 0, 0)) return NULL;
    if (__builtin_expect((rowPack->capacity - rowPack->start) < size, 0)) {
        Memory* newRowPack = malloc(sizeof(Memory));
        if (__builtin_expect(newRowPack == NULL, 0)) {
            perror("failed to allocate memory for another rowpack bump!\n");
            panic(-1);
        }
        long newSize = rowPack->capacity;
        Data** newBump = malloc(newSize);
        if (__builtin_expect(newBump == NULL, 0)) {
            perror("failed to allocate memory for another slot bump!\n");
            freeArena(&rowPack);
            panic(-1);
        }
        Memory* before = rowPack;
        rowPack = newRowPack;
        rowPack->next = before;
        rowPack->capacity = newSize;
        rowPack->memory = newBump;
        void* req_mem = rowPack->memory;
        rowPack->start = size;
        return req_mem;
    }
    void* req_memory = rowPack->memory + rowPack->start;
    rowPack->start += size;
    return req_memory;
}





__attribute__((hot, aligned(64), warn_unused_result)) void* allocateSingleSlot(long size) {
    if (__builtin_expect((size & 0xffffffffffffffff) == 0, 0)) return NULL;
    if(__builtin_expect((singleSlot->capacity - singleSlot->start) < size, 0)) {
        Memory* newSingleSlot = malloc(sizeof(Memory));
        if (__builtin_expect(newSingleSlot == NULL, 0)) {
            perror("failed to allocate memory for another singleSlot bump!\n");
            panic(-1);
        }
        long newSize = singleSlot->capacity;
        Data** newBump = malloc(newSize);
        if (__builtin_expect(newBump == NULL, 0)) {
            perror("failed to allocate memory for another slot bump!\n");
            freeArena(&singleSlot);
            panic(-1);
        }
        Memory* before = singleSlot;
        singleSlot = newSingleSlot;
        singleSlot->next = before;
        singleSlot->capacity = newSize;
        singleSlot->memory = newBump;
        void* req_mem = singleSlot->memory;
        singleSlot->start = size;
        return req_mem;
    }
    void* req_memory = singleSlot->memory + singleSlot->start;
    singleSlot->start += size;
    return req_memory;
}





__attribute__((hot, aligned(64))) char* allocateString(long size) {
    if (__builtin_expect((size & 0xffffffffffffffff) == 0, 0)) return NULL;
    if(__builtin_expect((pureString->capacity - pureString->start) < size, 0)) {
        Memory* newPureString = malloc(sizeof(Memory));
        if (__builtin_expect(newPureString == NULL, 0)) {
            perror("failed to allocate memory for another newPureString bump!\n");
            panic(-1);
        }
        long newSize = pureString->capacity;
        char* newBump = malloc(newSize);
        if (__builtin_expect(newBump == NULL, 0)) {
            perror("failed to allocate memory for another pureString bump!\n");
            freeArena(&pureString);
            panic(-1);
        }
        Memory* before = pureString;
        pureString = newPureString;
        pureString->next = before;
        pureString->capacity = newSize;
        pureString->memory = newBump;
        void* req_mem = pureString->memory;
        pureString->start = size;
        return req_mem;
    }
    void* req_memory = pureString->memory + pureString->start;
    pureString->start += size;
    return req_memory;
}



__attribute__((aligned(64), hot, warn_unused_result, nonnull_if_nonzero(1, 2))) char* pStrdup(char* buffer, int length) {
    if (__builtin_expect((length & 0xffffffffffffffff) == 0 || buffer == NULL, 0)) return NULL;
    char* destString = allocateString(length + 1);
    if (__builtin_expect(destString == NULL, 0)) return NULL;
    MEMCPY(destString, buffer, length);
    destString[length] = '\0';
    return destString;
}









__attribute__((destructor, no_reorder)) void freeMemories() {
    freeArena(&singleSlot);
    freeArena(&rowPack);
    freeArena(&pureString);
}
