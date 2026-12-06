#include "frame_buffer.h"

int sum_of_three(int arg1, int arg2, int arg3) {
    return arg1 + arg2 + arg3;
}

int multiply_two(int a, int b) {
    return a * b;
}

int max_of_two(int a, int b) {
    return (a > b) ? a : b;
}

int kmain(void) {
    fb_set_color(FB_WHITE, FB_BLACK);
    fb_clear();

    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_move(2, 1);
    fb_write_string("=== Tiny OS Framebuffer Driver ===");

    fb_set_color(FB_LIGHT_CYAN, FB_BLACK);
    fb_move(2, 3);
    fb_write_string("sum_of_three(10, 20, 30) = ");
    fb_write_int(sum_of_three(10, 20, 30));

    fb_set_color(FB_WHITE, FB_BLUE);
    fb_move(2, 5);
    fb_write_string("multiply_two(7, 6) = ");
    fb_write_int(multiply_two(7, 6));

    fb_set_color(FB_LIGHT_RED, FB_BLACK);
    fb_move(2, 7);
    fb_write_string("max_of_two(-5, 99) = ");
    fb_write_int(max_of_two(-5, 99));

    fb_set_color(FB_WHITE, FB_BLACK);
    fb_move(2, 10);
    fb_write_string("Cursor moved to (2, 10). Boot successful!");

    return 0;
}