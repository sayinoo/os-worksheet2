#include "../drivers/framebuffer.h"

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int multiply(int a, int b)
{
    return a * b;
}

int max(int a, int b)
{
    if (a > b) {
        return a;
    }
    return b;
}

void kmain(void)
{
    fb_set_colour(FB_WHITE, FB_BLACK);
    fb_clear();
    fb_write_string("Welcome to my tiny OS!\n\n");

    fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("sum_of_three(1, 2, 3) = ");
    fb_write_int(sum_of_three(1, 2, 3));
    fb_write_string("\nmultiply(6, 7) = ");
    fb_write_int(multiply(6, 7));
    fb_write_string("\nmax(10, 25) = ");
    fb_write_int(max(10, 25));
    fb_write_string("\nnegative number: ");
    fb_write_int(-123);

    fb_set_colour(FB_YELLOW, FB_BLUE);
    fb_move(30, 12);
    fb_write_string("Moved to x=30, y=12");

    fb_set_colour(FB_LIGHT_RED, FB_BLACK);
    fb_move(0, 20);
    fb_write_string("Red text at the bottom");
}
