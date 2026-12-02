#include "drivers/framebuffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"
#include "drivers/input.h"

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
    char line[20];
    s32int length;

    fb_set_colour(FB_WHITE, FB_BLACK);
    fb_clear();
    fb_write_string("Welcome to my tiny OS!\n");
    fb_write_string("readline test: lines are cut at 19 characters.\n\n");

    interrupts_install_idt();
    enable_hardware_interrupts();

    while (1) {
        fb_set_colour(FB_WHITE, FB_BLACK);
        fb_write_string("Type a line: ");
        fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
        length = readline(line, sizeof(line));
        fb_set_colour(FB_YELLOW, FB_BLACK);
        fb_write_string("You typed \"");
        fb_write_string(line);
        fb_write_string("\" (");
        fb_write_int(length);
        fb_write_string(" characters)\n");
    }
}
