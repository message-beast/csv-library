#include "types.h"
#ifndef _POSIX_C_SOURCE
    #define _POSIX_C_SOURCE 200809L
#endif
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include "basic.h"
#include "utils.h"

void __attribute__((noreturn)) abort() {
    register int status = 1;
    do {
        status = raise(SIGKILL);
    }while(__builtin_expect(status != 0, 0));
    __builtin_unreachable();
}






void __attribute__((noreturn, naked)) exit(int i) {
    __asm__ volatile (
        ".intel_syntax noprefix\n\t"
        "push rbp\n\t"
        "mov rbp, rsp\n\t"
        "mov rax, 0\n\t"
        "syscall\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "rax"
    );
}




void __attribute__((noreturn)) panic(int i) {
    if (i > 0) exit(i);
    abort();
    __builtin_unreachable();
}






__attribute__((hot, aligned(64))) void freeDf(DF** __df) {
    DF* df = *(__df);
    if (__builtin_expect(df != NULL, 1)) {
        free(df->headers);
        free(df->data_types);
        free(df->rows);
        free(df);
        df = NULL;
    }
}
