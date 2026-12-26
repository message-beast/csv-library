//rdi before_floating_point
//rsi after floating point
//rdx frac_number
.global getDouble
.intel_syntax noprefix
getDouble:
    mov rcx, rdi
    mov rdi, rdx
    mov r9, rdx
    mov rax, 1
    test rdi, rdi
    jnz normalPath
    cvtsi2sd xmm0, rcx
    ret



normalPath:
    imul rax, rax, 10
    dec r9
    jnz normalPath


.done:
    cvtsi2sd xmm2, rsi
    cvtsi2sd xmm3, rax
    divsd xmm2, xmm3
    cvtsi2sd xmm0, rcx
    addsd xmm0, xmm2
    ret
