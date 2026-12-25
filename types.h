#pragma once
#include <stdio.h>
enum Data_Type {
     FLOATING_TYPE = 1,
     STRING_TYPE = 2
};

typedef struct Data {
    union {
        double floating;
        char* string;
    } value;
    enum Data_Type data_type;
    __uint8_t is_null;
} __attribute__((packed)) Data;

typedef struct {
    char esc_chr[3];
} __attribute__((packed)) escapeVerbose;

#define NONE_DELIMETER (char)0x00
#define QUOTE_DELIMETER '"'
#define SINGLE_QUOTE_DELIMETER '\''
#define DEFAULT_SEPARATOR ','
#define PIPE_SEPARATOR '|'
#define ESCAPE_SEPARATOR '\\'
#define STANDARD_CSV 1
#define NON_STANDRARD_CSV 0
