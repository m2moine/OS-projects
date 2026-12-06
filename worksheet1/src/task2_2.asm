%include "asm_io.inc"

segment .data
    res_msg db "Sum of array (1 to 100): ", 0

segment .bss
    arr     resd 100            ; 100 x 4-byte integers

segment .text
    global asm_main

asm_main:
    enter   0, 0
    pusha

    mov     ecx, 0
init_loop:
    cmp     ecx, 100
    jge     init_done
    mov     eax, ecx
    inc     eax
    mov     [arr + ecx*4], eax
    inc     ecx
    jmp     init_loop

init_done:
    mov     ecx, 0
    mov     eax, 0
sum_loop:
    cmp     ecx, 100
    jge     sum_done
    add     eax, [arr + ecx*4]
    inc     ecx
    jmp     sum_loop

sum_done:
    mov     ebx, eax
    mov     eax, res_msg
    call    print_string
    mov     eax, ebx
    call    print_int
    call    print_nl

    popa
    mov     eax, 0
    leave
    ret