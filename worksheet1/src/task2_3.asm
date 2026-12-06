%include "asm_io.inc"

segment .data
    prompt_start db "Enter range start (1-100): ", 0
    prompt_end   db "Enter range end (1-100): ", 0
    err_range    db "Error: Invalid range. Must satisfy 1 <= start <= end <= 100.", 0
    res_msg      db "Sum of range: ", 0

segment .bss
    arr          resd 100
    range_start  resd 1
    range_end    resd 1

segment .text
    global asm_main

asm_main:
    enter   0, 0
    pusha

    mov     ecx, 0
init_loop:
    cmp     ecx, 100
    jge     get_input
    mov     eax, ecx
    inc     eax
    mov     [arr + ecx*4], eax
    inc     ecx
    jmp     init_loop

get_input:
    mov     eax, prompt_start
    call    print_string
    call    read_int
    mov     [range_start], eax

    mov     eax, prompt_end
    call    print_string
    call    read_int
    mov     [range_end], eax

    mov     eax, [range_start]
    mov     ebx, [range_end]
    cmp     eax, 1
    jl      invalid_range
    cmp     ebx, 100
    jg      invalid_range
    cmp     eax, ebx
    jg      invalid_range

    dec     eax                 ; 1-based to 0-based index
    dec     ebx
    mov     ecx, eax
    mov     edx, 0

sum_loop:
    cmp     ecx, ebx
    jg      print_result
    add     edx, [arr + ecx*4]
    inc     ecx
    jmp     sum_loop

print_result:
    mov     eax, res_msg
    call    print_string
    mov     eax, edx
    call    print_int
    call    print_nl
    jmp     end_prog

invalid_range:
    mov     eax, err_range
    call    print_string
    call    print_nl

end_prog:
    popa
    mov     eax, 0
    leave
    ret