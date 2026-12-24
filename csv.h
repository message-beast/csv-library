#include <stdio.h>
#include "basic.h"
__attribute__((hot, nonnull(1))) DF* parseCsv(const char* pathName, char separator, char delimeter, _Bool standardCsv);