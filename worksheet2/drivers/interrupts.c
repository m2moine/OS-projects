#include "interrupts.h"
#include "pic.h"
#include "io.h"
#include "frame_buffer.h"
#include "keyboard.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD         33
#define INPUT_BUFFER_SIZE           256

struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
struct IDT idt;

/* Circular input buffer */
static char input_buffer[INPUT_BUFFER_SIZE];
static volatile u32int buffer_head = 0;
static volatile u32int buffer_tail = 0;

static void buffer_push(char c) {
    u32int next = (buffer_head + 1) % INPUT_BUFFER_SIZE;
    if (next != buffer_tail) {
        input_buffer[buffer_head] = c;
        buffer_head = next;
    }
}

char getc(void) {
    while (buffer_head == buffer_tail) {
        __asm__ volatile("hlt");
    }
    char c = input_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    return c;
}

void readline(char *buffer, u32int max_len) {
    u32int i = 0;
    if (max_len == 0) {
        return;
    }

    while (1) {
        char c = getc();

        if (c == '\n') {
            fb_newline();
            buffer[i] = '\0';
            return;
        } else if (c == '\b') {
            if (i > 0) {
                i--;
                fb_backspace();
            }
        } else if (i < max_len - 1) {
            buffer[i++] = c;
            fb_write_char(c);
        }
    }
}

void interrupts_init_descriptor(s32int index, u32int address) {
    idt_descriptors[index].offset_high      = (address >> 16) & 0xFFFF;
    idt_descriptors[index].offset_low       = (address & 0xFFFF);
    idt_descriptors[index].segment_selector = 0x08;
    idt_descriptors[index].reserved         = 0x00;
    idt_descriptors[index].type_and_attr    = (0x01 << 7) | 0x0E;
}

void interrupts_install_idt(void) {
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);

    idt.address = (u32int) &idt_descriptors;
    idt.size    = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
    load_idt((u32int) &idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    /* Unmask keyboard interrupt (IRQ1) */
    outb(0x21, inb(0x21) & ~(1 << 1));
}

void interrupt_handler(__attribute__((unused)) struct cpu_state cpu,
                       u32int interrupt,
                       __attribute__((unused)) struct stack_state stack) {
    u8int input;
    u8int ascii;

    switch (interrupt) {
        case INTERRUPTS_KEYBOARD:
            while (inb(0x64) & 1) {
                input = keyboard_read_scan_code();
                if (!(input & 0x80)) {
                    if (input <= KEYBOARD_MAX_ASCII) {
                        ascii = keyboard_scan_code_to_ascii(input);
                        if (ascii != 0) {
                            buffer_push((char) ascii);
                        }
                    }
                }
            }
            pic_acknowledge(interrupt);
            break;

        default:
            break;
    }
}