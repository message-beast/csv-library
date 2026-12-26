#include <stdio.h>
double getDouble(long befoe_float, long after_float, long frac_length);


static inline __attribute__((always_inline, hot, aligned(64))) int getNumber(char c) {
    int numbers[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0'};
    for (register int i = 0; i < 10; ++i) {
        if (__builtin_expect(c == numbers[i], 0)) {
            return (int)c - (int)('0');
        }
    }
    return -1;
}



__attribute__((hot, aligned(64), const, leaf, reproducible)) double Atof(char* str, int length) {
    long before_point = 0;
    long after_point = 0;
    long frac_digit = 0;
    __uint8_t foundPoint = 0;
    for (register int i = 0; i < length; ++i) {
        char c = str[i];
        if (__builtin_expect(c != '.', 1)) {
            int n = getNumber(c);
            if (__builtin_expect(n == -1 || foundPoint > 1, 0)) break;
            if (!foundPoint) before_point = 10 * before_point + n;
            else {
                after_point = 10 * after_point + n;
                ++frac_digit;
            }
        } else ++foundPoint;
    }
    double my_double = getDouble(before_point, after_point, frac_digit);
    return my_double;
}
