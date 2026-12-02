#include "framebuffer.h"
#include "io.h"

#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15
#define FB_WIDTH  80
#define FB_HEIGHT 25

static char *fb = (char *) 0x000B8000;
static unsigned short cursor_x = 0;
static unsigned short cursor_y = 0;
static unsigned char colour = 0x0F;

static void fb_write_cell(unsigned int i, char c, unsigned char attr)
{
    fb[i * 2] = c;
    fb[i * 2 + 1] = attr;
}

static void fb_move_cursor(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos >> 8) & 0x00FF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}

void fb_move(unsigned short x, unsigned short y)
{
    if (x >= FB_WIDTH) {
        x = FB_WIDTH - 1;
    }
    if (y >= FB_HEIGHT) {
        y = FB_HEIGHT - 1;
    }
    cursor_x = x;
    cursor_y = y;
    fb_move_cursor(y * FB_WIDTH + x);
}

void fb_set_colour(unsigned char fg, unsigned char bg)
{
    colour = (bg << 4) | (fg & 0x0F);
}

void fb_clear(void)
{
    unsigned int i;
    for (i = 0; i < FB_WIDTH * FB_HEIGHT; i++) {
        fb_write_cell(i, ' ', colour);
    }
    fb_move(0, 0);
}

static void fb_scroll(void)
{
    unsigned int i;
    for (i = 0; i < FB_WIDTH * (FB_HEIGHT - 1); i++) {
        fb[i * 2] = fb[(i + FB_WIDTH) * 2];
        fb[i * 2 + 1] = fb[(i + FB_WIDTH) * 2 + 1];
    }
    for (i = FB_WIDTH * (FB_HEIGHT - 1); i < FB_WIDTH * FB_HEIGHT; i++) {
        fb_write_cell(i, ' ', colour);
    }
}

void fb_newline(void)
{
    cursor_x = 0;
    if (cursor_y < FB_HEIGHT - 1) {
        cursor_y++;
    } else {
        fb_scroll();
    }
    fb_move(cursor_x, cursor_y);
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, c, colour);
    cursor_x++;
    if (cursor_x >= FB_WIDTH) {
        fb_newline();
    } else {
        fb_move(cursor_x, cursor_y);
    }
}

void fb_write_string(const char *s)
{
    while (*s != '\0') {
        fb_write_char(*s);
        s++;
    }
}

void fb_write_int(int n)
{
    char digits[12];
    int count = 0;
    unsigned int value;

    if (n < 0) {
        fb_write_char('-');
        value = (unsigned int) (-(n + 1)) + 1;
    } else {
        value = (unsigned int) n;
    }

    if (value == 0) {
        fb_write_char('0');
        return;
    }

    while (value > 0) {
        digits[count] = '0' + (value % 10);
        count++;
        value = value / 10;
    }
    while (count > 0) {
        count--;
        fb_write_char(digits[count]);
    }
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        cursor_y--;
        cursor_x = FB_WIDTH - 1;
    } else {
        return;
    }
    fb_write_cell(cursor_y * FB_WIDTH + cursor_x, ' ', colour);
    fb_move(cursor_x, cursor_y);
}
