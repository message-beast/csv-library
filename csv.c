#ifndef _POSIX_C_SOURCE
    #define _POSIC_C_SOURCE 200809L
#endif
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include "basic.h"
#include "utils.h"
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "types.h"
#include "mm.h"
#include "atof.h"






DECLARE_GIVE_STRING_FUNCTION


static inline __attribute__((hot, aligned(64), always_inline, nonnull(1), warn_unused_result)) char* fileContents(const char* __restrict__ pathName, long* __restrict__ size, int* __fd) {
    int fd = open(pathName, O_RDONLY);
    if (__builtin_expect(fd == -1, 0)) {
        perror("can not open file!\n");
        panic(-1);
    }
    struct stat st;
    if (__builtin_expect(fstat(fd, &st) != 0, 0)) {
        perror("fstat failed on csv file\n");
        goto fail1;
    }

    char* data = mmap(NULL, st.st_size, PROT_READ, MAP_SHARED, fd, 0);
    if (__builtin_expect(mmap == MAP_FAILED, 0)) {
        perror("mmap failed on a csv file!\n");
        goto fail1;
    }
    *size = st.st_size;
    *__fd = fd;
    return data;
    fail1:
        close(fd);
        panic(-1);
}




typedef __attribute__((may_alias)) char may_alias;


static inline __attribute__((always_inline, hot, aligned(64), const, reproducible)) enum Data_Type getDataType(char* buffer, int length) {
    const int numbers[] = {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39};
    int dots = 0;
    //_Bool isNumber = 0;
    for (int i = 0; __builtin_expect(i < length, 0); ++i) {
        if (__builtin_expect((i & 63) == 0, 0)) __builtin_prefetch(&buffer[i+64], 0, 3);
        char comparableChar = buffer[i];
        char dotc = 0x2e;
        int found = 0;
        for (int j = 0; __builtin_expect(j < 10, 0); ++j) {
            if (__builtin_expect((i & 9) == 0, 0)) __builtin_prefetch(&numbers[j+10], 0, 3);
            if ((int)comparableChar == numbers[j]) {
                //isNumber = 1;
                found = 1;
                break;
            }
        }
        if (__builtin_expect(found == 0, 0)) {
            if ((int)comparableChar == dotc) {
                //isNumber = 1;
                ++dots;
            } else return STRING_TYPE;
        }
        if (__builtin_expect(dots > 1, 0)) {
            return STRING_TYPE;
        }
    }

    return FLOATING_TYPE;
}


static inline __attribute__((always_inline, hot, aligned(64), nonnull_if_nonzero(1, 2), flatten)) Data* getData(char* buffer, int length) {
    enum Data_Type data_type = getDataType(buffer, length);
    Data* data = allocateSingleSlot(sizeof(Data));
    if (__builtin_expect(data == NULL, 0)) return NULL;
    data->data_type = data_type;
    data->is_null = (length & 0xffffffff) == 0;
    if(!(data->is_null)) {
        switch(data->data_type) {
            case FLOATING_TYPE:
                data->value.floating = (double)ATOF(buffer, length);
                return data;
            case STRING_TYPE:
                data->value.string = pStrdup(buffer, length);
                return data;
        }
    }
    return data;
}

static inline __attribute__((always_inline, hot, aligned(64), nonnull_if_nonzero(1, 2), flatten)) Data* ExtractData(const char* buffer, int length, enum Data_Type type) {
    Data* data = allocateSingleSlot(sizeof(Data));
    if (__builtin_expect(data == NULL, 0)) {
        perror("failed to allocate memory for data!\n");
        panic(-1);
    }
    data->is_null = (length & 0xffffffff) == 0;
    data->data_type = type;
    if (__builtin_expect(!(data->is_null), 1)) {
        switch(type) {
            case FLOATING_TYPE:
                data->value.floating = (double)ATOF((void*)buffer, length);
                return data;
            case STRING_TYPE:
                data->value.string = pStrdup((void*)buffer, length);
                return data;
        }
    }
    return data;
}




#define __INITIAL_ESCAPE_CHARACHTERS_CAPACITY__ 20




static inline __attribute__((hot , always_inline, aligned(64), const, reproducible)) char formatHex(escapeVerbose* esc) {
    __uint8_t firstValue = ((int)esc->esc_chr[1] < 58) ? (int)esc->esc_chr[1] - 48 : ((int)esc->esc_chr[1] < 71) ? (int)esc->esc_chr[1] - 55 : (int)esc->esc_chr[1] - 87;
    __uint8_t secondValue = ((int)esc->esc_chr[2] < 58) ? (int)esc->esc_chr[2] - 48 : ((int)esc->esc_chr[2] < 71) ? (int)esc->esc_chr[2] - 55 : (int)esc->esc_chr[2] - 87;
    __uint8_t result = (firstValue << 4) | secondValue;
    return (char)result;
}

static inline __attribute__((always_inline, hot, aligned(64), const, reproducible)) int getHexLength(char* hex) {
    if (((hex[2] >= 'a' || hex[2] >= 'A') && (hex[2] <= 'f' || hex[2] <= 'F')) || ((hex[2] <= '9' && hex[2] >= '0'))) {
        return 2;
    }
    return 1;
}


static inline __attribute__((always_inline, hot, aligned(64), const, reproducible)) char extractCharacter(escapeVerbose* esc, int* length) {
    switch(esc->esc_chr[0]) {
        case 'n':
            *(length) = 2;
            return '\n';
        case 't':
            *(length) = 2;
            return '\t';
        case 'x':
            int leng = getHexLength(esc->esc_chr);
            if (leng < 2) {
                esc->esc_chr[2] = esc->esc_chr[1];
                esc->esc_chr[1] = '0';
            }
            *(length) = leng + 1;
            return formatHex(esc);
        case 'b':
            *(length) = 2;
            return '\b';
        case 'r':
            *(length) = 2;
            return '\r';
        case 'f':
            *(length) = 2;
            return '\f';
        case 'v':
            *(length) = 2;
            return '\v';
        case '0':
            *(length) = 2;
            return '\0';
        default: return esc->esc_chr[0];
    }
}



static inline __attribute__((always_inline, hot, aligned(64), null_terminated_string_arg(1), flatten)) char* formatString(char* string, int length, _Bool standard_csv) {
    if (((__uint8_t)standard_csv & 0xff) != 0) goto formatStandardCsv;
    goto formatNonStandardCsv;
    formatNonStandardCsv:
        {
            int escape_capacity = __INITIAL_ESCAPE_CHARACHTERS_CAPACITY__;
            int* index = malloc(sizeof(int) * __INITIAL_ESCAPE_CHARACHTERS_CAPACITY__);
            index[0] = -1;
            if (__builtin_expect(index == NULL, 0)) {
                perror("can not allocate memory for escape charachters!\n");
                panic(-1);
            }
            int numberOfindexes = 0;
            for (register int i = 0; i < length; ++i) {
                if (__builtin_expect((i & 511) == 0, 0)) __builtin_prefetch(&string[i+512], 0, 3);
                if (__builtin_expect(string[i] == '\\', 0)) {
                    if (__builtin_expect((numberOfindexes ^ escape_capacity) == 0,  0)) {
                        int newSize = escape_capacity * 2;
                        int* reallocated_index = realloc(index, sizeof(int) * newSize);
                        if (__builtin_expect(reallocated_index == NULL, 0)) {
                            perror("failed to reallocate index memory for escape chars!\n");
                            free(index);
                            panic(-1);
                        }
                        index = reallocated_index;
                        escape_capacity = newSize;
                    }
                    index[numberOfindexes++] = i;
                }
            }
            if (string == NULL ||(index[0] == -1 && length == 0)) {
                free(index);
                return NULL;
            }
            if (index[0] == -1 || index[0] < 0) {
                char* buffer = pStrdup(string, length);
                if (__builtin_expect(buffer == NULL, 0)) {
                    perror("can not copy buffer!\n");
                    free(index);
                    panic(-1);
                }
                free(index);
                return buffer;
            }
            const int newRawBufferSize = length - numberOfindexes;
            const int newBufferSize = newRawBufferSize + 1;
            char* newBuffer = allocateString(newBufferSize);
            register unsigned int fsi = 0;
            register unsigned int fdi = 0;
            for (register int i = 0; i < numberOfindexes; ++i) {
                if (__builtin_expect((i & 63) == 0, 0)) __builtin_prefetch(&string[i+64], 0, 3);
                int copy_size = index[i] - fsi;
                if (__builtin_expect((copy_size & 0xffffffff) != 0, 0)) MEMCPY(newBuffer + fdi, string + fsi, copy_size);
                int length = 2;
                escapeVerbose esc;
                MEMCPY(esc.esc_chr, string + index[i], 3);
                newBuffer[fdi + copy_size] = extractCharacter(&esc, &length);
                fsi += copy_size + length;
                fdi += copy_size + 1;
            }
            if ((length ^ fsi) != 0 && (newRawBufferSize ^ fdi) != 0) MEMCPY(newBuffer+ fdi, string + fsi, length - fsi);
            newBuffer[newRawBufferSize] = '\0';
            free(index);
            return newBuffer;
        }
    formatStandardCsv:
        {
            int escape_capacity = __INITIAL_ESCAPE_CHARACHTERS_CAPACITY__;
            int* index = malloc(sizeof(int) * __INITIAL_ESCAPE_CHARACHTERS_CAPACITY__);
            index[0] = -1;
            if (__builtin_expect(index == NULL, 0)) {
                perror("can not allocate memory for escape charachters!\n");
                panic(-1);
            }
            int numberOfindexes = 0;
            for (register int i = 0; i < length; ++i) {
                if (__builtin_expect((i & 127) == 0, 0)) __builtin_prefetch(&string[i+128], 0, 3);
                if (__builtin_expect(string[i] == '"' && (i + 1) < length && string[i + 1] == '"', 0)) {
                    if (__builtin_expect((numberOfindexes ^ escape_capacity) == 0,  0)) {
                        int newSize = escape_capacity * 2;
                        int* reallocated_index = realloc(index, sizeof(int) * newSize);
                        if (__builtin_expect(reallocated_index == NULL, 0)) {
                            perror("failed to reallocate index memory for escape chars!\n");
                            free(index);
                            panic(-1);
                        }
                        index = reallocated_index;
                        escape_capacity = newSize;
                    }
                    index[numberOfindexes++] = i;
                    ++i;
                }
            }
            if (string == NULL ||(index[0] == -1 && length == 0)) {
                free(index);
                return NULL;
            }
            if (index[0] == -1 || index[0] < 0) {
                char* buffer = pStrdup(string, length);
                if (__builtin_expect(buffer == NULL, 0)) {
                    perror("can not malloc buffer!\n");
                    free(index);
                    panic(-1);
                }
                free(index);
                return buffer;
            }
            const int newRawBufferSize = length - numberOfindexes;
            const int newBufferSize = newRawBufferSize + 1;
            char* newBuffer = allocateString(newBufferSize);
            register unsigned int fsi = 0;
            register unsigned int fdi = 0;
            for (register int i = 0; i < numberOfindexes; ++i) {
                int copy_size = index[i] - fsi;
                if (__builtin_expect((copy_size & 0xffffffff) != 0, 0)) MEMCPY(newBuffer + fdi, string + fsi, copy_size);
                newBuffer[fdi + copy_size] = '"';
                fsi += copy_size + 2;
                fdi += copy_size + 1;
            }
            if ((length ^ fsi) != 0 && (newRawBufferSize ^ fdi) != 0) MEMCPY(newBuffer+ fdi, string + fsi, length - fsi);
            newBuffer[newRawBufferSize] = '\0';
            free(index);
            return newBuffer;
        }

}




static inline __attribute__((always_inline, hot, aligned(64), flatten)) Data* getFormatedData(char* buffer, int length, _Bool standardCsv) {
    enum Data_Type data_type = getDataType(buffer, length);
    Data* data = allocateSingleSlot(sizeof(Data));
    if (__builtin_expect(data == NULL, 0)) return NULL;
    data->data_type = data_type;
    data->is_null = (length & 0xffffffff) == 0;
    if(__builtin_expect(!(data->is_null), 1)) {
        switch(data_type) {
            case FLOATING_TYPE:
                data->value.floating = (double)ATOF(buffer, length);
                return data;
            case STRING_TYPE:
                char* formatedString = formatString(buffer, length, standardCsv);
                data->value.string = formatedString;
                return data;
        }
    }
    return data;
}

static inline __attribute__((always_inline, hot, aligned(64), flatten)) Data* ExtractFormatedData(char* buffer, int length, enum Data_Type type, _Bool standardCsv) {
    Data* data = allocateSingleSlot(sizeof(Data));
    if (__builtin_expect(data == NULL, 0)) {
        perror("failed to allocate memory for data!\n");
        panic(-1);
    }
    data->is_null = (length & 0xffffffff) == 0;
    data->data_type = type;
    if (__builtin_expect(!(data->is_null), 1)) {
        switch(type) {
            case FLOATING_TYPE:
                data->value.floating = (double)ATOF(buffer, length);
                return data;
            case STRING_TYPE:
                char* formatedString = formatString(buffer, length, standardCsv);
                data->value.string = formatedString;
                return data;
        }
    }
    return data;
}



static inline __attribute__((always_inline, cold)) void freeSingleRow(Data*** __data, int size) {
    Data** data = *(__data);
    for (register int i = 0; i < size; ++i) {
        if (__builtin_expect((i & 511) == 0, 0)) __builtin_prefetch(&data[i+512], 0, 3);
        switch(data[i]->data_type) {
            case STRING_TYPE:
                free(data[i]->value.string);
                break;
            case FLOATING_TYPE:
                break;
        }
        free(data[i]);
    }
    free(data);
}



__attribute__((hot, nonnull(1))) DF* parseCsv(const char* pathName, char separator, char delimeter, _Bool standardCsv) {
    long fileSize = 0;
    int fd = -1;
    const char* data = fileContents(pathName, &fileSize, &fd);
    DF* df = malloc(sizeof(DF));
    enum {FIND_HEADERS, REGISTER_FIRST_ROW, FILL_OTHER_ROWS} state = FIND_HEADERS;
    int numberOfHeaders = 0;
    int lastIndex = 0;
    char** headers = malloc(sizeof(char*) * INITIAL_CAPACITY_OF_HEADERS);
    if (__builtin_expect(headers == NULL, 0)) {
        perror("failed to allocate memory for headers!\n");
        panic(-1);
    }
    df->headers = headers;
    Data*** rows = malloc(sizeof(Data**) * __INITIAL_CAPACITY_OF_ROWS);
    if (__builtin_expect(rows == NULL, 0)) {
        perror("failed to allocate memory for rows!\n");
        panic(-1);
    }
    df->rows = rows;
    Data** singleRow = NULL;
    int rowCount = 0;
    int foundHeaders = 0;
    int foundDelimeter = 0;
    df->capacityOfHeaders = INITIAL_CAPACITY_OF_HEADERS;
    df->capacityOfRows = __INITIAL_CAPACITY_OF_ROWS;
    df->numberOfHeaders = 0;
    df->numberOfRows = 0;
    df->data_types = NULL;
    enum {FIND_START, EXTRACT_QUOTE, EXTRACT_NO_QUOTE} default_state = FIND_START;
    int foundQuote = 0;
    if ((int)delimeter == NONE_DELIMETER) goto default_parser;
    goto custom_parser;
    custom_parser:
        for (register int i = 0; i < fileSize; ++i) {
            if (__builtin_expect((i & 511) == 0, 0)) __builtin_prefetch(&data[i+512], 0, 3);
            char realSeparator = data[i + 1];
            switch(state) {
                case FIND_HEADERS:
                    if (__builtin_expect(data[i] == delimeter && realSeparator != separator && realSeparator != '\n', 0)) {
                        ++foundDelimeter;
                        lastIndex = i + 1;
                    } else if (__builtin_expect(data[i] == delimeter && (i + 1) < fileSize && realSeparator == separator && realSeparator != '"' && realSeparator != '\\' && foundDelimeter != 0, 0)) {
                        char* header = giveString(data, lastIndex, i);
                        if (__builtin_expect(header == NULL, 0)) {
                            perror("can not allocate memory for header string!\n");
                            goto cleanupAndPanic;
                        }
                        char* headerCopy = formatString(header, i - lastIndex, standardCsv);
                        //free(header);
                        if (__builtin_expect(headerCopy == NULL, 0)) {
                            perror("can not allocate memory for header string!\n");
                            goto cleanupAndPanic;
                        }
                        if (__builtin_expect((numberOfHeaders ^ df->capacityOfHeaders) == 0 || numberOfHeaders > df->capacityOfHeaders, 0)) {
                            long newSize = df->capacityOfHeaders * 2;
                            char** newMemory = realloc(df->headers, sizeof(char*) * newSize);
                            if(__builtin_expect(newMemory == NULL, 0)) {
                                perror("failed to reallocate memory for headers!\n");
                                free(headerCopy);
                                goto cleanupAndPanic;
                            }
                            df->headers = newMemory;
                            df->capacityOfHeaders = newSize;
                        }
                        df->headers[numberOfHeaders++] = headerCopy;
                        lastIndex = i + 3;
                        foundDelimeter ^= foundDelimeter;
                    } else if (__builtin_expect(data[i] == '\n' && foundDelimeter > 0, 0)) {
                        char* header = giveString(data, lastIndex, i - 1);
                        if (__builtin_expect(header == NULL, 0)) {
                            perror("can not allocate memory for header string!\n");
                            goto cleanupAndPanic;
                        }
                        char* headerCopy = formatString(header, i - 1 - lastIndex, standardCsv);
                        //free(header);
                        if (__builtin_expect(headerCopy == NULL, 0)) {
                            perror("can not allocate memory for header string!\n");
                            goto cleanupAndPanic;
                        }
                        if (__builtin_expect((numberOfHeaders ^ df->capacityOfHeaders) == 0 || numberOfHeaders > df->capacityOfHeaders, 0)) {
                            long newSize = df->capacityOfHeaders * 2;
                            char** newMemory = realloc(df->headers, sizeof(char*) * newSize);
                            if(__builtin_expect(newMemory == NULL, 0)) {
                                perror("failed to reallocate memory for headers!\n");
                                free(headerCopy);
                                goto cleanupAndPanic;
                            }
                            df->headers = newMemory;
                            df->capacityOfHeaders = newSize;
                        }
                        df->headers[numberOfHeaders++] = headerCopy;
                        lastIndex = i + 2;
                        df->numberOfHeaders = numberOfHeaders;
                        singleRow = allocateRowPack(sizeof(Data*) * numberOfHeaders);
                        if (__builtin_expect(singleRow == NULL, 0)) {
                            perror("failed to allocate memory for single row");
                            goto cleanupAndPanic;
                        }
                        state = REGISTER_FIRST_ROW;
                        foundDelimeter ^= foundDelimeter;
                    }
                    break;
                case REGISTER_FIRST_ROW:
                    if (__builtin_expect(data[i] == delimeter && (i + 1) < fileSize && realSeparator != separator && realSeparator != '\n', 0)) {
                        ++foundDelimeter;
                        lastIndex = i + 1;
                    } else if (__builtin_expect(data[i] == delimeter && (i + 1) < fileSize && realSeparator == separator && realSeparator != '"' && realSeparator != '\\' && foundDelimeter != 0, 0)) {
                        char* valueBuffer = giveString(data, lastIndex, i);
                        Data* value = getFormatedData(valueBuffer, i - lastIndex, standardCsv);
                        //free(valueBuffer);
                        if (__builtin_expect(value == NULL, 0)) {
                            perror("malloc failed for data!\n");
                            goto cleanupAndPanic;
                        }
                        if (__builtin_expect(foundHeaders >= df->numberOfHeaders, 0)) {
                            fprintf(stderr, "failed to parse the file, unmatched number of headers and column of rows!\n");
                            goto cleanupAndPanic;
                        }
                        singleRow[foundHeaders++] = value;
                        lastIndex = i + 3;
                        foundDelimeter ^= foundDelimeter;
                    } else if (__builtin_expect(data[i] == '\n' && foundDelimeter > 0, 0)) {
                        long delimeterEnd = i - 1;
                        char* valueBuffer = giveString(data, lastIndex, delimeterEnd);
                        Data* value = getFormatedData(valueBuffer, delimeterEnd - lastIndex, standardCsv);
                        //free(valueBuffer);
                        if (__builtin_expect(value == NULL, 0)) {
                            perror("malloc failed for data!\n");
                            freeSingleRow(&singleRow, foundHeaders);
                            goto cleanupAndPanic;
                        }
                        if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                            fprintf(stderr, "unmatched number of headers and column of rows!\n");
                            freeSingleRow(&singleRow, foundHeaders);
                            goto cleanupAndPanic;
                        }
                        singleRow[foundHeaders++] = value;
                        lastIndex = i + 2;
                        df->rows[0] = singleRow;
                        ++rowCount;

                        enum Data_Type* data_types = malloc(sizeof(enum Data_Type) * df->numberOfHeaders);
                        if (__builtin_expect(data_types == NULL, 0)) {
                            perror("failed to allocate memory for data_types!\n");
                            freeSingleRow(&singleRow, foundHeaders);
                            goto cleanupAndPanic;
                        }
                        for (register int j = 0; j < df->numberOfHeaders; ++j) {
                            data_types[j] = singleRow[j]->data_type;
                        }
                        df->data_types = data_types;
                        foundHeaders ^= foundHeaders;
                        foundDelimeter ^= foundDelimeter;
                        singleRow = allocateRowPack(sizeof(Data*) * df->numberOfHeaders);
                        if (__builtin_expect(singleRow == NULL, 0)) {
                            perror("failed to allocate another memory for another row!\n");
                            goto cleanupAndPanic;
                        }
                        state = FILL_OTHER_ROWS;
                    }
                    break;
                case FILL_OTHER_ROWS:
                    if (__builtin_expect(data[i] == delimeter && (i + 1) < fileSize && realSeparator != separator && realSeparator != '\n', 0)) {
                        ++foundDelimeter;
                        lastIndex = i + 1;
                    } else if (__builtin_expect(data[i] == delimeter && realSeparator == separator && realSeparator != '"' && realSeparator != '\\' && foundDelimeter != 0, 0)) {
                        char* valueBuffer = giveString(data, lastIndex, i);
                        Data* value = ExtractFormatedData(valueBuffer, i - lastIndex, df->data_types[foundHeaders], standardCsv);
                        //free(valueBuffer);
                        if (__builtin_expect(value == NULL, 0)) {
                            perror("malloc failed for data!\n");
                            goto cleanupAndPanic;
                        }
                        if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                            fprintf(stderr, "unmatched number of headers and columns of rows!\n");
                            goto cleanupAndPanic;
                        }
                        singleRow[foundHeaders++] = value;
                        lastIndex = i + 3;
                        foundDelimeter ^= foundDelimeter;
                    } else if (__builtin_expect(data[i] == '\n' && foundDelimeter != 0, 0)) {
                        long delimeterEnd = i - 1;
                        char* valueBuffer = giveString(data, lastIndex, delimeterEnd);
                        Data* value = ExtractFormatedData(valueBuffer, delimeterEnd - lastIndex, df->data_types[foundHeaders], standardCsv);
                        //free(valueBuffer);
                        if (__builtin_expect(value == NULL, 0)) {
                            perror("malloc failed for data!\n");
                            freeSingleRow(&singleRow, foundHeaders);
                            goto cleanupAndPanic;
                        }
                        if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                            fprintf(stderr, "unmatched number of headers and columnof rows!\n");
                            freeSingleRow(&singleRow, foundHeaders);
                            goto cleanupAndPanic;
                        }
                        singleRow[foundHeaders++] = value;
                        lastIndex = i + 1;
                        if (__builtin_expect(rowCount >= df->capacityOfRows, 0)) {
                            long newSize = df->capacityOfRows * 2;
                            Data*** newMemory = realloc(df->rows, (sizeof(Data**) * newSize));
                            if (__builtin_expect(newMemory == NULL, 0)) {
                                perror("reallocation of rows failed!\n");
                                freeSingleRow(&singleRow, foundHeaders);
                                goto cleanupAndPanic;
                            }
                            df->rows = newMemory;
                            df->capacityOfRows = newSize;
                        }
                        df->rows[rowCount++] = singleRow;
                        singleRow = allocateRowPack(sizeof(Data*) * df->numberOfHeaders);
                        if (__builtin_expect(singleRow == NULL, 0)) {
                            perror("failed to allocate memory for another row!\n");
                            goto cleanupAndPanic;
                        }
                        foundHeaders ^= foundHeaders;
                        foundDelimeter ^= foundDelimeter;
                    }
                break;

            }
        }
        goto healthy_exit;
    default_parser:
        for (register int i = 0; i < fileSize; ++i) {
            if (__builtin_expect((i & 511) == 0, 0)) __builtin_prefetch(&data[i+512], 0, 3);
            switch(state) {
                case FIND_HEADERS:

                    switch(default_state) {
                        case FIND_START:
                            if (__builtin_expect(data[i] == '"' && (i + 1) < fileSize && data[i + 1] != separator, 0)) {
                                lastIndex = i + 1;
                                ++foundQuote;
                                default_state = EXTRACT_QUOTE;
                            } else {
                                lastIndex = i;
                                default_state = EXTRACT_NO_QUOTE;
                            }
                            break;
                        case EXTRACT_NO_QUOTE:
                            if (__builtin_expect(data[i] == separator, 0)) {
                                char* header = giveString(data, lastIndex, i);
                                if (__builtin_expect(header == NULL, 0)) {
                                    perror("failed to allocate memory for header!\n");
                                    goto cleanupAndPanic;
                                }
                                if(__builtin_expect((numberOfHeaders ^ df->capacityOfHeaders) == 0, 0)) {
                                    int newSize = df->capacityOfHeaders * 2;
                                    char** newMemory = realloc(df->headers, sizeof(char*) * newSize);
                                    if (__builtin_expect(headers == NULL, 0)) {
                                        perror("failed to reallocate memory for headers!\n");
                                        goto cleanupAndPanic;
                                    }
                                    df->headers = newMemory;
                                    df->capacityOfHeaders = newSize;
                                }
                                df->headers[numberOfHeaders++] = header;
                                lastIndex = i + 1;
                                default_state = FIND_START;
                            } else if (__builtin_expect(data[i] == '\n', 0)) {
                                char* header = giveString(data, lastIndex, i);
                                if (__builtin_expect(header == NULL, 0)) {
                                    perror("failed to allocate memory for header!\n");
                                    goto cleanupAndPanic;
                                }
                                if (__builtin_expect((numberOfHeaders >= df->capacityOfHeaders), 0)) {
                                    int newSize = df->capacityOfHeaders * 2;
                                    char** newMemory = realloc(df->headers, sizeof(char*) * newSize);
                                    if (__builtin_expect(headers == NULL, 0)) {
                                        perror("failed to reallocate memory for headers!\n");
                                        goto cleanupAndPanic;
                                    }
                                    df->headers = newMemory;
                                    df->capacityOfHeaders = newSize;
                                }
                                df->headers[numberOfHeaders++] = header;
                                lastIndex = i + 1;
                                df->numberOfHeaders = numberOfHeaders;
                                singleRow = allocateRowPack(numberOfHeaders * sizeof(Data*));
                                if (__builtin_expect(singleRow == NULL, 0)) {
                                    perror("failed to allocate memory for single row");
                                    goto cleanupAndPanic;
                                }
                                state = REGISTER_FIRST_ROW;
                                numberOfHeaders ^= numberOfHeaders;
                                default_state = FIND_START;
                            }
                            break;
                        case EXTRACT_QUOTE:
                            if (__builtin_expect(data[i] == '"' && (i + 1) < fileSize && data[i + 1] == separator && data[i + 1] != '"' && data[i + 1] != '\n' && foundQuote != 0, 0)) {
                                char* header = giveString(data, lastIndex, i);
                                if (__builtin_expect(header == NULL, 0)) {
                                    perror("can not allocate memory for header string!\n");
                                    goto cleanupAndPanic;
                                }
                                char* headerCopy = formatString(header, i - lastIndex, standardCsv);
                                //free(header);
                                if (__builtin_expect(headerCopy == NULL, 0)) {
                                    perror("can not allocate memory for header string!\n");
                                    goto cleanupAndPanic;
                                }
                                if (__builtin_expect((numberOfHeaders ^ df->capacityOfHeaders) == 0 || numberOfHeaders > df->capacityOfHeaders, 0)) {
                                    long newSize = df->capacityOfHeaders * 2;
                                    char** newMemory = realloc(df->headers, sizeof(char*) * newSize);
                                    if(__builtin_expect(newMemory == NULL, 0)) {
                                        perror("failed to reallocate memory for headers!\n");
                                        free(headerCopy);
                                        goto cleanupAndPanic;
                                    }
                                    df->headers = newMemory;
                                    df->capacityOfHeaders = newSize;
                                }
                                df->headers[numberOfHeaders++] = headerCopy;
                                lastIndex = i + 2;
                                ++i;
                                foundQuote ^= foundQuote;
                                default_state = FIND_START;
                            } else if (__builtin_expect(data[i] == '\n' && foundQuote != 0, 0)) {
                                char* header = giveString(data, lastIndex, i - 1);
                                if (__builtin_expect(header == NULL, 0)) {
                                    perror("can not allocate memory for header string!\n");
                                    goto cleanupAndPanic;
                                }
                                char* headerCopy = formatString(header, i - 1 - lastIndex, standardCsv);
                                //free(header);
                                if (__builtin_expect(headerCopy == NULL, 0)) {
                                    perror("can not allocate memory for header string!\n");
                                    goto cleanupAndPanic;
                                }
                                if (__builtin_expect((numberOfHeaders ^ df->capacityOfHeaders) == 0 || numberOfHeaders > df->capacityOfHeaders, 0)) {
                                    long newSize = df->capacityOfHeaders * 2;
                                    char** newMemory = realloc(df->headers, sizeof(char*) * newSize);
                                    if(__builtin_expect(newMemory == NULL, 0)) {
                                        perror("failed to reallocate memory for headers!\n");
                                        free(headerCopy);
                                        goto cleanupAndPanic;
                                    }
                                    df->headers = newMemory;
                                    df->capacityOfHeaders = newSize;
                                }
                                df->headers[numberOfHeaders++] = headerCopy;
                                lastIndex = i + 2;
                                ++i;
                                df->numberOfHeaders = numberOfHeaders;
                                singleRow = allocateRowPack(sizeof(Data*) * numberOfHeaders);
                                if (__builtin_expect(singleRow == NULL, 0)) {
                                    perror("failed to allocate memory for single row");
                                    goto cleanupAndPanic;
                                }
                                state = REGISTER_FIRST_ROW;
                                foundQuote ^= foundQuote;
                                default_state = FIND_START;
                            }
                        break;
                    }

                    break;

                case REGISTER_FIRST_ROW:

                    switch(default_state) {
                    case FIND_START:
                        if (__builtin_expect(data[i] == '"' && (i + 1) < fileSize && data[i + 1] != separator, 0)) {
                            lastIndex = i + 1;
                            ++foundQuote;
                            default_state = EXTRACT_QUOTE;
                        } else {
                            lastIndex = i;
                            default_state = EXTRACT_NO_QUOTE;
                        }

                        break;
                    case EXTRACT_NO_QUOTE:
                        if (__builtin_expect(data[i] == separator, 0)) {
                            char* valueBuffer = giveString(data, lastIndex, i);
                            Data* value = getData(valueBuffer, i - lastIndex);
                            //free(valueBuffer);
                            if (__builtin_expect(value == NULL, 0)) {
                                perror("malloc failed for data!\n");
                                goto cleanupAndPanic;
                            }
                            if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                                fprintf(stderr, "unmatched number of headers and column of rows!\n");
                                freeSingleRow(&singleRow, foundHeaders);
                                goto cleanupAndPanic;
                            }
                            singleRow[foundHeaders++] = value;
                            lastIndex = i + 1;
                            default_state = FIND_START;
                        } else if (__builtin_expect(data[i] == '\n', 0)) {
                            char* valueBuffer = giveString(data, lastIndex, i);
                            Data* value = getData(valueBuffer, i - lastIndex);
                            //free(valueBuffer);
                            if (__builtin_expect(value == NULL, 0)) {
                                perror("malloc failed for data!\n");
                                goto cleanupAndPanic;
                            }
                            if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                                fprintf(stderr, "unmatched number of headers and column of rows!\n");
                                freeSingleRow(&singleRow, foundHeaders);
                                goto cleanupAndPanic;
                            }

                            singleRow[foundHeaders++] = value;
                            lastIndex = i + 1;
                            df->rows[0] = singleRow;
                            df->numberOfRows = ++rowCount;
                            enum Data_Type* data_types = malloc(sizeof(enum Data_Type) * df->numberOfHeaders);
                            if (__builtin_expect(data_types == NULL, 0)) {
                                perror("failed to allocate memory for data_types!\n");
                                goto cleanupAndPanic;
                            }
                            for (register int j = 0; j < df->numberOfHeaders; ++j) {
                                data_types[j] = singleRow[j]->data_type;
                            }
                            df->data_types = data_types;
                            singleRow = allocateRowPack(df->numberOfHeaders * sizeof(Data*));
                            if (__builtin_expect(singleRow == NULL, 0)) {
                                perror("failed to allocate memory for new row!\n");
                            }
                            foundHeaders ^= foundHeaders;
                            state = FILL_OTHER_ROWS;
                            default_state = FIND_START;
                        }

                        break;

                    case EXTRACT_QUOTE:
                        if (__builtin_expect(data[i] == '"' && (i + 1) < fileSize && data[i + 1] == separator && data[i + 1] != '"' && data[i + 1] != '\n' && foundQuote != 0, 0)) {
                            char* valueBuffer = giveString(data, lastIndex, i);
                            Data* value = getFormatedData(valueBuffer, i - lastIndex, standardCsv);
                            //free(valueBuffer);
                            if (__builtin_expect(value == NULL, 0)) {
                                perror("malloc failed for data!\n");
                                goto cleanupAndPanic;
                            }
                            if (__builtin_expect(foundHeaders >= df->numberOfHeaders, 0)) {
                                fprintf(stderr, "failed to parse the file, unmatched number of headers and column of rows!\n");
                                goto cleanupAndPanic;
                            }
                            singleRow[foundHeaders++] = value;
                            lastIndex = i + 2;
                            ++i;
                            foundQuote ^= foundQuote;
                            default_state = FIND_START;
                        } else if (__builtin_expect(data[i] == '\n' && foundQuote != 0, 0)) {
                            long delimeterEnd = i - 1;
                            char* valueBuffer = giveString(data, lastIndex, delimeterEnd);
                            Data* value = getFormatedData(valueBuffer, delimeterEnd - lastIndex, standardCsv);
                            //free(valueBuffer);
                            if (__builtin_expect(value == NULL, 0)) {
                                perror("malloc failed for data!\n");
                                freeSingleRow(&singleRow, foundHeaders);
                                goto cleanupAndPanic;
                            }
                            if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                                fprintf(stderr, "unmatched number of headers and column of rows!\n");
                                freeSingleRow(&singleRow, foundHeaders);
                                goto cleanupAndPanic;
                            }
                            singleRow[foundHeaders++] = value;
                            lastIndex = i + 2;
                            ++i;
                            df->rows[0] = singleRow;
                            ++rowCount;

                            enum Data_Type* data_types = malloc(sizeof(enum Data_Type) * df->numberOfHeaders);
                            if (__builtin_expect(data_types == NULL, 0)) {
                                perror("failed to allocate memory for data_types!\n");
                                freeSingleRow(&singleRow, foundHeaders);
                                goto cleanupAndPanic;
                            }
                            for (register int j = 0; j < df->numberOfHeaders; ++j) {
                                data_types[j] = singleRow[j]->data_type;
                            }
                            df->data_types = data_types;
                            foundHeaders ^= foundHeaders;
                            foundQuote ^= foundQuote;
                            singleRow = allocateRowPack(sizeof(Data*) * df->numberOfHeaders);
                            if (__builtin_expect(singleRow == NULL, 0)) {
                                perror("failed to allocate another memory for another row!\n");
                                goto cleanupAndPanic;
                            }
                            state = FILL_OTHER_ROWS;
                            default_state = FIND_START;
                        }
                        break;
                    }

                    break;

                case FILL_OTHER_ROWS:

                    switch(default_state) {
                        case FIND_START:
                            if (__builtin_expect(data[i] == '"' && (i + 1) < fileSize && data[i + 1] != separator, 0)) {
                                lastIndex = i + 1;
                                ++foundQuote;
                                default_state = EXTRACT_QUOTE;
                            } else {
                                lastIndex = i;
                                default_state = EXTRACT_NO_QUOTE;
                            }
                            break;
                        case EXTRACT_NO_QUOTE:
                            if (__builtin_expect(data[i] == separator, 0)) {
                                char* valueBuffer = giveString(data, lastIndex, i);
                                Data* value = ExtractData(valueBuffer, i - lastIndex, df->data_types[foundHeaders]);
                                //free(valueBuffer);
                                if (__builtin_expect(value == NULL, 0)) {
                                    perror("malloc failed for data!\n");
                                    goto cleanupAndPanic;
                                }
                                if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                                    fprintf(stderr, "#unmatched number of headers and column of rows!\n");
                                    freeSingleRow(&singleRow, foundHeaders);
                                    goto cleanupAndPanic;
                                }
                                singleRow[foundHeaders++] = value;
                                lastIndex = i + 1;
                                default_state = FIND_START;
                            } else if (__builtin_expect(data[i] == '\n', 0)) {
                                df->numberOfRows = rowCount;
                                char* valueBuffer = giveString(data, lastIndex, i);
                                Data* value = ExtractData(valueBuffer, i - lastIndex, df->data_types[foundHeaders]);
                                //free(valueBuffer);
                                if (__builtin_expect(value == NULL, 0)) {
                                    perror("malloc failed for data!\n");
                                    goto cleanupAndPanic;
                                }

                                if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                                    fprintf(stderr, "###unmatched number of headers and column of rows!\n");
                                    freeSingleRow(&singleRow, foundHeaders);
                                    goto cleanupAndPanic;
                                }

                                singleRow[foundHeaders++] = value;
                                lastIndex = i + 1;

                                if (__builtin_expect((rowCount >= df->capacityOfRows), 0)) {
                                    long newSize = df->capacityOfRows * 2;
                                    Data*** newMemory = realloc(df->rows, sizeof(Data**) * newSize);
                                    if (__builtin_expect(newMemory == NULL, 0)) {
                                        perror("reallocation of rows failed!\n");
                                        freeSingleRow(&singleRow, foundHeaders);
                                        goto cleanupAndPanic;
                                    }
                                    df->rows = newMemory;
                                    df->capacityOfRows = newSize;
                                }

                                df->rows[rowCount++] = singleRow;
                                singleRow = allocateRowPack(df->numberOfHeaders * sizeof(Data*));
                                if (__builtin_expect(singleRow == NULL, 0)) {
                                    perror("failed to allocate memory for new row!\n");
                                    goto cleanupAndPanic;
                                }
                                foundHeaders ^= foundHeaders;
                                default_state = FIND_START;
                            }
                            break;

                        case EXTRACT_QUOTE:
                            if (__builtin_expect(data[i] == '"' && (i + 1) < fileSize && data[i + 1] == separator && data[i + 1] != '"' && data[i + 1] != '\n' && foundQuote != 0, 0)) {
                                char* valueBuffer = giveString(data, lastIndex, i);
                                Data* value = ExtractFormatedData(valueBuffer, i - lastIndex, df->data_types[foundHeaders], standardCsv);
                                //free(valueBuffer);
                                if (__builtin_expect(value == NULL, 0)) {
                                    perror("malloc failed for data!\n");
                                    goto cleanupAndPanic;
                                }
                                if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                                    fprintf(stderr, "unmatched number of headers and columns of rows!\n");
                                    goto cleanupAndPanic;
                                }
                                singleRow[foundHeaders++] = value;
                                lastIndex = i + 2;
                                ++i;
                                foundQuote ^= foundQuote;
                                default_state = FIND_START;
                            } else if (__builtin_expect(data[i] == '\n' && foundQuote != 0, 0)) {
                                long delimeterEnd = i - 1;
                                char* valueBuffer = giveString(data, lastIndex, delimeterEnd);
                                Data* value = ExtractFormatedData(valueBuffer, delimeterEnd - lastIndex, df->data_types[foundHeaders], standardCsv);
                                //free(valueBuffer);
                                if (__builtin_expect(value == NULL, 0)) {
                                    perror("malloc failed for data!\n");
                                    freeSingleRow(&singleRow, foundHeaders);
                                    goto cleanupAndPanic;
                                }
                                if (__builtin_expect((foundHeaders >= df->numberOfHeaders), 0)) {
                                    fprintf(stderr, "unmatched number of headers and columnof rows!\n");
                                    freeSingleRow(&singleRow, foundHeaders);
                                    goto cleanupAndPanic;
                                }
                                singleRow[foundHeaders++] = value;
                                lastIndex = i + 2;
                                ++i;
                                if (__builtin_expect(rowCount >= df->capacityOfRows, 0)) {
                                    long newSize = df->capacityOfRows * 2;
                                    Data*** newMemory = realloc(df->rows, (sizeof(Data**) * newSize));
                                    if (__builtin_expect(newMemory == NULL, 0)) {
                                        perror("reallocation of rows failed!\n");
                                        freeSingleRow(&singleRow, foundHeaders);
                                        goto cleanupAndPanic;
                                    }
                                    df->rows = newMemory;
                                    df->capacityOfRows = newSize;
                                }
                                df->rows[rowCount++] = singleRow;
                                singleRow = allocateRowPack(sizeof(Data*) * df->numberOfHeaders);
                                if (__builtin_expect(singleRow == NULL, 0)) {
                                    perror("failed to allocate memory for another row!\n");
                                    goto cleanupAndPanic;
                                }
                                foundHeaders ^= foundHeaders;
                                foundQuote ^= foundQuote;
                                default_state = FIND_START;
                            }
                        break;
                    }

                break;
            }
        }
        goto healthy_exit;
    healthy_exit:
        df->numberOfRows = rowCount;
        munmap((void*)data, fileSize);
        close(fd);
        return df;
    cleanupAndPanic:
        freeDf(&df);
        munmap((void*)data, fileSize);
        close(fd);
        panic(-1);
}
