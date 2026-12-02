#include "drivers/framebuffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"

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
    fb_write_string("Welcome to my tiny OS!\n");
    fb_write_string("Type something! Backspace deletes, Enter = new line, Esc clears.\n\n");

    fb_set_colour(FB_LIGHT_GREEN, FB_BLACK);
    interrupts_install_idt();
    enable_hardware_interrupts();
}
