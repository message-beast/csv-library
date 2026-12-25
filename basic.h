#pragma once
#include "types.h"
#include <stdio.h>
#define INITIAL_CAPACITY_OF_HEADERS 5
#define __INITIAL_CAPACITY_OF_ROWS 12000
#define __INITIAL_CAPACITY_OF_PURE_STRINGS (INITIAL_CAPACITY_OF_HEADERS * __INITIAL_CAPACITY_OF_ROWS) - (__INITIAL_CAPACITY_OF_ROWS)
#define BOOLEAN(number) (number & 0xff) != 0




typedef struct DF {
    long numberOfHeaders;
    long capacityOfHeaders;
    __attribute__((counted_by(numberOfHeaders))) char** headers;
    enum Data_Type* data_types;
    long numberOfRows;
    long capacityOfRows;
    __attribute__((counted_by(numberOfRows))) Data*** rows;
} __attribute__((designated_init)) DF;
