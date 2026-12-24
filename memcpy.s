.global Memcpy
.intel_syntax noprefix
Memcpy:
    cmp rdx, 8
    jb .small
    lea r10, [rdi + rdx - 8]
    lea r11, [rsi + rdx - 8]
.quad_copy:
    test rdx, rdx
    jz .done
    mov rax, [rsi]
    mov [rdi], rax
    add rdi, 8
    add rsi, 8
    sub rdx, 8
    cmp rdx, 8
    jae .quad_copy
    mov rax, [r11]
    mov [r10], rax
    ret

.small:
    mov al, [rsi]
    mov [rdi], al
    inc rsi
    inc rdi
    dec rdx
    test rdx, rdx
    jz .done
    jmp .small


.done:
    ret
