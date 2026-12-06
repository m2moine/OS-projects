#include "frame_buffer.h"
#include "interrupts.h"
#include "hardware_interrupt_enabler.h"

/* Minimal string helpers (freestanding kernel, no libc) */
static int str_cmp(const char *a, const char *b) {
    while (*a && (*a == *b)) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

static int str_ncmp(const char *a, const char *b, u32int n) {
    while (n > 0 && *a && (*a == *b)) {
        a++;
        b++;
        n--;
    }
    if (n == 0) {
        return 0;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

/* Command handlers */
static void cmd_help(void) {
    fb_set_color(FB_LIGHT_CYAN, FB_BLACK);
    fb_write_string("Available commands:\n");
    fb_set_color(FB_WHITE, FB_BLACK);
    fb_write_string("  help         - Show this help message\n");
    fb_write_string("  clear        - Clear the screen\n");
    fb_write_string("  echo [text]  - Print text to the screen\n");
    fb_write_string("  version      - Display OS version info\n");
    fb_write_string("  shutdown     - Halt the OS safely\n");
}

static void cmd_version(void) {
    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("TinyOS v1.0 (x86 32-bit, Multiboot + Framebuffer + PS/2 Keyboard)\n");
    fb_set_color(FB_WHITE, FB_BLACK);
}

static void cmd_echo(const char *args) {
    fb_write_string(args);
    fb_newline();
}

static void cmd_shutdown(void) {
    fb_set_color(FB_LIGHT_RED, FB_BLACK);
    fb_write_string("Shutting down TinyOS... System halted.\n");
    disable_hardware_interrupts();
    while (1) {
        __asm__ volatile("hlt");
    }
}

static void execute_command(const char *input) {
    if (input[0] == '\0') {
        return;
    }

    if (str_cmp(input, "help") == 0) {
        cmd_help();
    } else if (str_cmp(input, "clear") == 0) {
        fb_clear();
    } else if (str_cmp(input, "version") == 0) {
        cmd_version();
    } else if (str_cmp(input, "shutdown") == 0) {
        cmd_shutdown();
    } else if (str_cmp(input, "echo") == 0) {
        fb_newline();
    } else if (str_ncmp(input, "echo ", 5) == 0) {
        cmd_echo(input + 5);
    } else {
        fb_set_color(FB_LIGHT_RED, FB_BLACK);
        fb_write_string("Unknown command: ");
        fb_set_color(FB_WHITE, FB_BLACK);
        fb_write_string(input);
        fb_write_string("\nType 'help' for a list of commands.\n");
    }
}

int kmain(void) {
    char input[128];

    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_clear();
    fb_write_string("=== Welcome to TinyOS Shell ===\n");
    fb_set_color(FB_WHITE, FB_BLACK);
    fb_write_string("Type 'help' to see available commands.\n\n");

    interrupts_install_idt();
    enable_hardware_interrupts();

    while (1) {
        fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
        fb_write_string("myos> ");
        fb_set_color(FB_WHITE, FB_BLACK);

        readline(input, sizeof(input));
        execute_command(input);
    }

    return 0;
}