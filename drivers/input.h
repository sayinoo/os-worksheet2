#ifndef INCLUDE_INPUT_H
#define INCLUDE_INPUT_H

#include "drivers/type.h"

#define INPUT_BUFFER_SIZE 256

void input_put(u8int c);
char getc(void);
s32int readline(char *buffer, s32int size);

#endif
