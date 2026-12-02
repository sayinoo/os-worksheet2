#include "drivers/input.h"
#include "drivers/framebuffer.h"

static volatile u8int input_buffer[INPUT_BUFFER_SIZE];
static volatile u32int buffer_head = 0;
static volatile u32int buffer_tail = 0;

void input_put(u8int c)
{
    u32int next = (buffer_head + 1) % INPUT_BUFFER_SIZE;

    if (next == buffer_tail) {
        return;
    }
    input_buffer[buffer_head] = c;
    buffer_head = next;
}

char getc(void)
{
    char c;

    __asm__ volatile ("cli");
    while (buffer_head == buffer_tail) {
        __asm__ volatile ("sti\n\thlt\n\tcli");
    }
    c = input_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    __asm__ volatile ("sti");

    return c;
}

s32int readline(char *buffer, s32int size)
{
    s32int count = 0;
    char c;

    if (buffer == 0 || size <= 0) {
        return -1;
    }

    while (1) {
        c = getc();

        if (c == '\n') {
            fb_newline();
            break;
        } else if (c == '\b') {
            if (count > 0) {
                count--;
                fb_backspace();
            }
        } else if (count < size - 1) {
            buffer[count] = c;
            count++;
            fb_write_char(c);
        }
    }

    buffer[count] = '\0';
    return count;
}
