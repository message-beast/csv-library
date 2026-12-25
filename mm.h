__attribute__((hot, aligned(64), warn_unused_result)) void* allocateRowPack(long size);
__attribute__((hot, aligned(64), warn_unused_result)) void* allocateSingleSlot(long size);
__attribute__((aligned(64), hot, warn_unused_result, nonnull_if_nonzero(1, 2))) char* pStrdup(char* buffer, int length);
__attribute__((hot, aligned(64))) char* allocateString(long size);
