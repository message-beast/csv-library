#include <stdlib.h>
__attribute__((hot, aligned(64), const, leaf, reproducible)) double Atof(char* str, int length);

#ifndef __x86_64__
    #define ATOF(s, l) atof(s, l)
#else
    #define ATOF(s, l) Atof(s, l)
#endif
