# UFCFWK-15-2 Operating Systems — Worksheet 2: Starting a Tiny OS

## Overview
This project implements a 32-bit x86 operating system kernel booted via GRUB Legacy and emulated in QEMU. It covers multiboot initialization, calling C functions from assembly with a custom stack, a 2D VGA framebuffer driver, hardware keyboard interrupts (PIC + IDT), a circular input buffer (`getc` / `readline`), and an interactive `myos>` shell.

## Directory Structure
* `source/` — Bootloader entry (`loader.asm`), linker script (`link.ld`), kernel entry and shell (`kmain.c`), and I/O port wrappers (`io.s`)
* `drivers/` — Framebuffer driver (`frame_buffer.c`, `frame_buffer.h`), I/O header (`io.h`), fixed-width types (`type.h`), 8259 PIC (`pic.c`, `pic.h`), IDT and circular buffer (`interrupts.c`, `interrupts.h`, `interrupt_asm.s`, `interrupt_handlers.s`), interrupt enable/disable (`hardware_interrupt_enabler.s`, `hardware_interrupt_enabler.h`), and PS/2 keyboard driver (`keyboard.c`, `keyboard.h`)
* `iso/boot/grub/` — GRUB Legacy bootloader (`stage2_eltorito`) and configuration (`menu.lst`)
* `Makefile` — Automates assembling, compiling, linking, ISO generation, and running QEMU

---

# Part 1: Bootloader, C Runtime & Framebuffer Driver

## Task 1: Booting a Minimal Kernel (`0xCAFEBABE`)
To boot from scratch without an existing OS or C runtime, `loader.asm` defines a Multiboot-compliant header (`MAGIC_NUMBER = 0x1BADB002`, `FLAGS = 0x0`, `CHECKSUM = -MAGIC_NUMBER`) so GRUB recognizes the binary as a valid kernel. A custom linker script (`source/link.ld`) loads the kernel at `0x00100000` (1 MB) to avoid overwriting BIOS and memory-mapped I/O regions.

```nasm
loader:
    mov eax, 0xCAFEBABE
.loop:
    jmp .loop
```

Running `make run` boots `os.iso` in QEMU and logs CPU registers to `logQ.txt`, confirming `EAX=cafebabe`:

![Task 1 Verification](./images/task1.png)

---

## Task 2: Calling C from Assembly
Before calling C code, `loader.asm` allocates a 4 KB stack in the `.bss` section and points `esp` to the top of the stack (since the x86 stack grows downward), then calls `kmain`:

```nasm
loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE
    call kmain
.loop:
    jmp .loop
```

In `source/kmain.c`, `kmain` tests `sum_of_three` along with two custom functions (`multiply_two` and `max_of_two`), returning `0x0012304A` in `EAX`:

```c
int kmain(void) {
    int s = sum_of_three(0x100000, 0x20000, 0x3000); /* 0x123000 */
    int p = multiply_two(0x10, 0x4);                 /* 0x000040 */
    int m = max_of_two(0x5, 0xA);                    /* 0x00000A */
    return s + p + m;                                /* 0x0012304A */
}
```

Checking `logQ.txt` confirms `EAX=0012304a`:

![Task 2 Verification](./images/task2.png)

---

## Task 3: 2D Framebuffer Driver
The framebuffer driver (`drivers/frame_buffer.c`) writes characters and color attributes directly to VGA memory-mapped I/O starting at `0x000B8000` (80×25 text grid, 2 bytes per cell: ASCII byte + foreground/background color byte).

Hardware cursor movement uses x86 I/O ports (`0x3D4` command port and `0x3D5` data port) via an assembly `outb` wrapper in `source/io.s`:

```c
static void fb_update_cursor(void) {
    unsigned short pos = cursor_y * FB_WIDTH + cursor_x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_CMD);
    outb(FB_DATA_PORT,    (pos >> 8) & 0x00FF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_CMD);
    outb(FB_DATA_PORT,    pos & 0x00FF);
}
```

### Driver API
* `fb_set_color(fg, bg)` — Sets active foreground and background VGA colors
* `fb_move(x, y)` — Moves the cursor to 2D coordinates `(x, y)`
* `fb_clear()` — Clears the 80×25 screen and resets the cursor to `(0, 0)`
* `fb_write_char(c)` / `fb_write_string(str)` / `fb_write_int(num)` — Outputs characters, strings, and integers with newline and wrap handling
* `fb_newline()` / `fb_backspace()` — Moves to the next line or erases the previous character

### Output in QEMU (Curses Mode)
`Makefile` runs QEMU in curses mode with a telnet monitor (`telnet localhost 45454` → `quit` to exit cleanly):

![Task 3 Framebuffer Output](./images/task3.png)

---

# Part 2: Interrupts, Input Buffer & Interactive Shell

## Part 2 — Task 1: Hardware Interrupts & Keyboard Driver
The 8259 Programmable Interrupt Controller (PIC) is remapped (`0x20`/`0x28`) so hardware IRQs do not collide with CPU exceptions, and IRQ1 (keyboard, interrupt `33`) is unmasked. When a key is pressed, the CPU invokes `interrupt_handler_33`, which saves register state, calls `interrupt_handler()`, and returns via `iret`.

```c
void interrupts_install_idt(void) {
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);
    idt.address = (u32int) &idt_descriptors;
    idt.size    = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
    load_idt((u32int) &idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);
    outb(0x21, inb(0x21) & ~(1 << 1)); /* Unmask IRQ1 (keyboard) */
}
```

![Part 2 Task 1 — Live Keyboard Input](./images/part2_task1.png)

---

## Part 2 — Task 2: Circular Input Buffer (`getc` & `readline`)
To decouple interrupt handling from display output, `interrupt_handler()` pushes decoded ASCII characters into a 256-byte circular buffer (`buffer_head` / `buffer_tail`). `getc()` halts the CPU with `hlt` until a character is available, and `readline()` builds a null-terminated string while preventing Backspace from erasing the prompt.

```c
char getc(void) {
    while (buffer_head == buffer_tail) {
        __asm__ volatile("hlt");
    }
    char c = input_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    return c;
}
```

![Part 2 Task 2 — Input Buffer Test](./images/part2_task2.png)

---

## Part 2 — Task 3: Interactive `myos>` Shell
`source/kmain.c` implements a freestanding command-line shell using `readline()` and custom string comparison helpers (`str_cmp` / `str_ncmp`).

### Supported Commands
* `help` — Lists all available shell commands
* `clear` — Clears the VGA framebuffer and resets the cursor
* `echo [text]` — Prints the provided arguments to the screen
* `version` — Displays TinyOS version and architecture details
* `shutdown` — Disables interrupts (`cli`) and halts the CPU (`hlt`)

![Part 2 Task 3 — Interactive Shell](./images/part2_task3.png)

---

## Build & Run
```bash
make clean
make
make run
```