#include "frame_buffer.h"
#include "io.h"

#define FB_ADDRESS          0x000B8000
#define FB_WIDTH            80
#define FB_HEIGHT           25

#define FB_COMMAND_PORT     0x3D4
#define FB_DATA_PORT        0x3D5
#define FB_HIGH_BYTE_CMD    14
#define FB_LOW_BYTE_CMD     15

static char *fb = (char *) FB_ADDRESS;
static unsigned short cursor_x = 0;
static unsigned short cursor_y = 0;
static unsigned char current_fg = FB_WHITE;
static unsigned char current_bg = FB_BLACK;

static void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg) {
    fb[i * 2]     = c;
    fb[i * 2 + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

static void fb_update_cursor(void) {
    unsigned short pos = cursor_y * FB_WIDTH + cursor_x;
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_CMD);
    outb(FB_DATA_PORT,    (pos >> 8) & 0x00FF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_CMD);
    outb(FB_DATA_PORT,    pos & 0x00FF);
}

void fb_set_color(unsigned char fg, unsigned char bg) {
    current_fg = fg;
    current_bg = bg;
}

void fb_move(unsigned short x, unsigned short y) {
    if (x >= FB_WIDTH)  x = FB_WIDTH - 1;
    if (y >= FB_HEIGHT) y = FB_HEIGHT - 1;
    cursor_x = x;
    cursor_y = y;
    fb_update_cursor();
}

void fb_clear(void) {
    for (unsigned int i = 0; i < FB_WIDTH * FB_HEIGHT; i++) {
        fb_write_cell(i, ' ', current_fg, current_bg);
    }
    fb_move(0, 0);
}

void fb_write_char(char c) {
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else {
        fb_write_cell(cursor_y * FB_WIDTH + cursor_x, c, current_fg, current_bg);
        cursor_x++;
        if (cursor_x >= FB_WIDTH) {
            cursor_x = 0;
            cursor_y++;
        }
    }

    if (cursor_y >= FB_HEIGHT) {
        cursor_y = 0;
    }
    fb_update_cursor();
}

void fb_write_string(const char *str) {
    for (unsigned int i = 0; str[i] != '\0'; i++) {
        fb_write_char(str[i]);
    }
}

void fb_write_int(int num) {
    char buf[12];
    int i = 0;

    if (num == 0) {
        fb_write_char('0');
        return;
    }
    if (num < 0) {
        fb_write_char('-');
        num = -num;
    }
    while (num > 0) {
        buf[i++] = '0' + (num % 10);
        num /= 10;
    }
    while (i > 0) {
        fb_write_char(buf[--i]);
    }
}
void fb_newline(void) {
    fb_write_char('\n');
}

void fb_backspace(void) {
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        cursor_y--;
        cursor_x = FB_WIDTH - 1;
    } else {
        return;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, ' ', current_fg, current_bg);
    fb_update_cursor();
}