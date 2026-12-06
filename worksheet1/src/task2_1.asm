%include "asm_io.inc"

segment .data
    prompt_name  db "Enter your name: ", 0
    prompt_num   db "Enter number of times (51 to 99): ", 0
    welcome_msg  db "Welcome, ", 0
    err_msg      db "Error: number must be greater than 50 and less than 100.", 0

segment .bss
    name_buf     resb 64
    count        resd 1

segment .text
    global asm_main

asm_main:
    enter   0, 0
    pusha

    mov     eax, prompt_name
    call    print_string

    mov     ebx, name_buf
    mov     ecx, 0
read_name_loop:
    call    read_char
    cmp     al, 10              ; stop at Enter ('\n')
    je      done_reading
    cmp     ecx, 63
    jge     done_reading
    mov     [ebx + ecx], al
    inc     ecx
    jmp     read_name_loop

done_reading:
    mov     byte [ebx + ecx], 0 ; null-terminate

    mov     eax, prompt_num
    call    print_string
    call    read_int
    mov     [count], eax

    cmp     eax, 50
    jle     invalid_num
    cmp     eax, 100
    jge     invalid_num

    mov     ecx, [count]
print_loop:
    mov     eax, welcome_msg
    call    print_string
    mov     eax, name_buf
    call    print_string
    call    print_nl
    loop    print_loop
    jmp     end_prog

invalid_num:
    mov     eax, err_msg
    call    print_string
    call    print_nl

end_prog:
    popa
    mov     eax, 0
    leave
    ret