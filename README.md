# UFCFWK-15-2 Operating Systems: Worksheet 2

Name: Zhansaya Mustafina

Student number: 25017599

A tiny 32-bit operating system that boots with GRUB, calls C from assembly, draws to the screen through a framebuffer driver, reads the keyboard using interrupts, and runs a small shell.

Everything is built and run on csctcloud.uwe.ac.uk with NASM, gcc (-m32), ld, genisoimage and qemu-system-i386.

## How to build and run

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;make&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;# builds kernel.elf and os.iso  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;make run&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;# boots the OS in qemu (curses mode)  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;make clean&nbsp;&nbsp;&nbsp;&nbsp;# deletes everything that was built  

To quit qemu in curses mode, open a second terminal and run pkill -u $USER qemu, or type shutdown in the shell.

## Repo layout

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Makefile  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;source/  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;loader.asm&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;multiboot header, sets up the stack, calls C  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;link.ld&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;linker script, loads the kernel at 1 MB  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;kmain.c&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;C entry point (kmain) and the part 1 C functions  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;shell.c/.h&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;the shell (part 2, task 3)  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;drivers/  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;io.s/.h&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;outb, inb, outw (talking to I/O ports)  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;framebuffer.c/.h&nbsp;&nbsp;writing text and colours to the screen  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;type.h&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;short type names (u8int, u32int, ...)  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;pic.c/.h&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;sets up the Programmable Interrupt Controller  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;interrupts.c/.h&nbsp;&nbsp;&nbsp;the IDT and the C interrupt handler  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;interrupt_asm.s&nbsp;&nbsp;&nbsp;assembly entry point for interrupt 33  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;interrupt_handlers.s&nbsp;&nbsp;load_idt  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;hardware_interrupt_enabler.s/.h&nbsp;&nbsp;sti / cli  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;keyboard.c/.h&nbsp;&nbsp;&nbsp;scan code to ASCII  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;input.c/.h&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;circular buffer, getc and readline (part 2, task 2)  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;iso/boot/grub/menu.lst&nbsp;&nbsp;&nbsp;GRUB config  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;screenshots/  

## The big picture in one paragraph

When qemu starts, it acts like a real PC. GRUB (the bootloader) runs first, finds my kernel on the CD image, loads it into memory at 1 MB and jumps to loader.asm. loader.asm sets up a stack and calls kmain in C. From then on everything is my own code: there is no Linux and no C library underneath, so to print I write straight into screen memory, and to read the keyboard I set up interrupts so the hardware tells the CPU when a key is pressed.

# Part 1

## Task 1: Booting

loader.asm starts with the multiboot header, which is what GRUB looks for to know this is a kernel it can load:

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;MAGIC_NUMBER equ 0x1BADB002  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;FLAGS&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;equ 0x0  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;CHECKSUM&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;equ -MAGIC_NUMBER  

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;dd MAGIC_NUMBER  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;dd FLAGS  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;dd CHECKSUM  

In simple terms: GRUB searches the start of the file for the magic number 0x1BADB002. The checksum is a safety check so GRUB knows it isn't a random match: magic + flags + checksum must add up to 0. Flags is 0, so the checksum is just minus the magic number. dd means "put a 4-byte value here".

The linker script link.ld puts the code at address 0x00100000 (1 MB), because memory below 1 MB is used by GRUB and the BIOS. The Makefile copies kernel.elf and GRUB's stage2_eltorito into iso/boot, and genisoimage turns the folder into a bootable CD image, os.iso. menu.lst tells GRUB which file is the kernel.

To prove it booted, the loader put 0xCAFEBABE in EAX and then looped forever. Running qemu with -d cpu -D logQ.txt writes the CPU registers to a log, and grep EAX=cafebabe logQ.txt found it. If my code had not run, that value would never appear in EAX.

![GRUB boot](screenshots/task1_grub_boot.png)
![EAX = CAFEBABE](screenshots/task1_cafebabe.png)

## Task 2: Calling C from assembly

C needs a stack (for local variables, arguments and return addresses), but nothing has set one up yet. So the loader reserves 4 KB in .bss and points ESP at the top of it. It points at the top because the stack grows downwards: each push makes ESP smaller.

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;mov esp, kernel_stack + KERNEL_STACK_SIZE  

Then it calls three C functions using the cdecl rules (the normal way C functions are called on 32-bit x86):
- arguments are pushed in reverse order (last one first), so the first argument ends up on top
- the result comes back in EAX
- the caller removes the arguments afterwards by adding to ESP

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;push dword 3  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;push dword 2  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;push dword 1  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;call sum_of_three&nbsp;&nbsp;&nbsp;; returns 6 in eax  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;add&nbsp;&nbsp;esp, 12&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;; 3 arguments x 4 bytes  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;mov&nbsp;&nbsp;ebx, eax  

Step by step: 3, 2 and 1 are pushed, so 1 is on top and C sees sum_of_three(1, 2, 3). C returns 1 + 2 + 3 = 6 in EAX. add esp, 12 throws away the three arguments (3 × 4 bytes). The answer is copied to EBX so it isn't lost when the next call uses EAX.

multiply(6, 7) was stored in ESI and max(10, 25) in EDI. The log shows EBX=6, ESI=0x2a (42) and EDI=0x19 (25). The log shows numbers in hex, so 0x2a is 42 and 0x19 is 25.

The C code is compiled with flags like -nostdlib -nostdinc -fno-builtin because there is no operating system underneath us, so there is no standard C library. That's why there's no printf and I have to write my own printing functions.

![C functions called from assembly](screenshots/task2_c_functions.png)

## Task 3: Framebuffer driver

The screen in text mode is memory-mapped at 0xB8000. That means writing to that memory address puts a character on the screen. It is 80 x 25 cells and each cell is 2 bytes: the character, then a colour byte (background in the top 4 bits, foreground in the bottom 4).

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;static void fb_write_cell(unsigned int i, char c, unsigned char attr)  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;{  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;fb[i \* 2] = c;  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;fb[i \* 2 + 1] = attr;  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;}  

i is the cell number. Each cell is 2 bytes, so cell i starts at byte i × 2. The character goes in the first byte and the colour in the second. To get the cell number for column x and row y: i = y × 80 + x, because each row has 80 cells. For example, column 5 on row 2 is cell 2 × 80 + 5 = 165.

Colour example: the colour byte is (background << 4) | foreground. Green text (2) on black (0) is 0x02. White (15) on blue (1) is 0x1F.

The blinking cursor is separate from the text. It is moved by sending its position to the VGA controller through I/O ports 0x3D4 (command) and 0x3D5 (data), using outb written in assembly. Command 14 says "high byte coming next" and command 15 says "low byte coming next". The position is one 16-bit number but a port takes one byte at a time, so it's sent in two halves.

The difference between the two ways of talking to hardware: the text uses memory-mapped I/O (normal memory writes), while the cursor uses I/O ports (special in/out instructions, which C can't do on its own, so outb is written in assembly).

The driver's functions: fb_clear, fb_move(x, y), fb_set_colour(fg, bg), fb_write_char, fb_write_string, fb_write_int (handles negative numbers and 0), and fb_newline. When text reaches the bottom of the screen, fb_scroll copies every row up by one and blanks the last row.

How fb_write_int works: it takes the digits off the number one at a time with % 10 (which gives the last digit) and / 10 (which removes it). That gives the digits backwards, so it stores them and then prints them in reverse. 0 is a special case because the loop would print nothing, and a negative number prints a minus sign first.

![Framebuffer test](screenshots/task3_framebuffer.png)

# Part 2

## Task 1: Showing keyboard input

An interrupt is the hardware tapping the CPU on the shoulder. Instead of the CPU constantly checking "has a key been pressed yet?", the keyboard sends a signal, the CPU stops what it's doing, runs my handler, then carries on. When a key is pressed, the keyboard raises IRQ 1. The steps to handle it:

1. PIC (pic.c): the PIC is a chip that collects hardware signals (IRQs) and passes them to the CPU. pic_remap moves the hardware interrupts to numbers 32 to 47 so they don't clash with CPU exceptions (0 to 31). It then masks (blocks) every IRQ, and interrupts_install_idt unmasks only IRQ 1, the keyboard. That means the timer can't fire an interrupt we have no handler for.
2. IDT (interrupts.c): the IDT is a table that tells the CPU which function to run for each interrupt number. Entry 33 (32 + 1) points at interrupt_handler_33. load_idt runs the lidt instruction to tell the CPU where the table is.
3. Assembly entry (interrupt_asm.s): pushes an error code and the interrupt number, saves the registers, calls the C interrupt_handler, restores the registers and returns with iret. It has to be assembly because a normal C function returns with ret, but an interrupt must return with iret, and the registers must be put back exactly as they were.
4. C handler: reads the scan code from port 0x60, ignores key releases (bit 7 set, so the code is 0x80 or more), converts it to ASCII with keyboard_scan_code_to_ascii, then acknowledges the PIC by sending 0x20. Without the acknowledgement, the PIC thinks we're still busy and no more keyboard interrupts arrive.
5. sti (enable_hardware_interrupts) turns interrupts on. This is done last, after everything is set up.

Example of one key press: I press A. The keyboard sends IRQ 1 to the PIC, the PIC turns it into interrupt 33, the CPU looks up entry 33 in the IDT and jumps to my assembly, the assembly calls the C handler, the handler reads scan code 0x1E from port 0x60 and turns it into 'a', and then acknowledges the PIC. When I let go of A the keyboard sends 0x9E (0x1E + 0x80), which is ignored.

In task 1 the handler drew characters straight to the screen. Backspace called a new fb_backspace that moves the cursor back one cell and blanks it. Enter called fb_newline, and Esc cleared the screen.

![Typing on the screen](screenshots/p2_task1_keyboard.png)

## Task 2: Input buffer, getc and readline

Drawing inside the interrupt handler isn't useful for programs that want to read input, so the handler now only stores characters in a circular buffer (input.c). The keyboard puts keys in, and getc takes them out later, in the same order.

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;void input_put(u8int c)  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;{  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;u32int next = (buffer_head + 1) % INPUT_BUFFER_SIZE;  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;if (next == buffer_tail) {  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;return;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;/\* buffer full: drop the key \*/  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;}  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;input_buffer[buffer_head] = c;  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;buffer_head = next;  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;}  

head is where the next key is written and tail is where the next key is read. Both wrap round with % INPUT_BUFFER_SIZE, so the 256-byte array is reused forever: after slot 255 comes slot 0 again. The buffer is empty when head == tail and full when head is one behind tail. When it's full, new keys are dropped instead of overwriting old ones. One slot is always left empty, otherwise "full" and "empty" would both look like head == tail.

Example: the buffer starts empty with head = 0 and tail = 0. I type h and i. h goes in slot 0 and i in slot 1, so head = 2. getc reads slot 0 (h) and tail becomes 1, then reads slot 1 (i) and tail becomes 2. Now head == tail again, so it's empty.

getc() waits until there is a character, then removes and returns it. The interrupt handler can change buffer_head at any moment, so getc turns interrupts off (cli) while it checks and updates the buffer, so the two can't get in each other's way. While it waits, it runs sti; hlt, which sleeps until the next interrupt instead of spinning in a busy loop. The variables are volatile so the compiler always re-reads them from memory, because they can be changed by the interrupt handler without the compiler knowing.

readline(buffer, size) calls getc in a loop. It echoes each character, handles backspace (only if something has been typed, so you can't delete the prompt), stops at Enter, never writes more than size - 1 characters, and always adds the '\0'. It returns the length. The size - 1 is to leave room for the '\0' at the end, which marks where the string stops.

To test it I set the line limit to 20 (19 characters plus '\0') and typed a normal line, a line with backspace, and a line that was too long.

![readline test](screenshots/p2_task2_readline.png)

## Task 3: Shell

shell.c shows a myos> prompt, reads a line with readline, and runs the command, then repeats forever. The commands live in a table, as the worksheet suggested:

&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;struct command {  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;const char \*name;  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;const char \*help;  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;void (\*function)(char \*args);  
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;};  

Each entry has the command's name, a short help message, and a function pointer, which is the address of the function to run for that command. So to add a new command, I only write its function and add one line to the table. help just loops over the table and prints each name and help message.

To run a line, it skips leading spaces, puts a '\0' after the first word (the command name), and treats the rest as the arguments. Then it compares the name with each entry in the table and calls that function. An empty line does nothing, and an unknown command prints an error in red.

Example: I type "add 5 -3". The '\0' is put after "add", so the name is "add" and the args are "5 -3". The table entry for add is found, and its function reads the two numbers and prints 2.

Commands:
- help: lists the commands (loops over the table)
- echo [text]: prints the text
- clear: clears the screen
- version: prints the OS version
- colour [green, red, yellow or white]: changes the text colour
- add [a] [b]: parses two integers (negatives work) and prints the sum
- shutdown: writes 0x2000 to port 0x604 with outw, which turns qemu off; on other machines it stops the CPU with cli; hlt (interrupts off, then halt, so nothing can wake it)

![Shell](screenshots/p2_task3_shell.png)

## Problems I ran into

- A heredoc pasted while nano was open put cat > ... and EOF lines into kmain.c, so gcc failed. I deleted those lines with sed.
- qemu in curses mode can't be quit with Ctrl+C, so I quit it from a second terminal with pkill.
- Pressing the arrow keys in bash scrolled through old commands and messed up the screen. Ctrl+C and clear fixed it.

## Reflection

This worksheet showed me what an operating system actually has to do by itself. In worksheet 1 I could call print_int and Linux did the rest, but here there was nothing underneath, so even putting a letter on the screen meant writing to address 0xB8000, and reading a key meant setting up the PIC, the IDT and an interrupt handler. I learned the difference between memory-mapped I/O (the screen) and I/O ports (the cursor and the keyboard), and why some parts have to be written in assembly.

The hardest part for me was interrupts, because so many pieces have to be right at the same time: the PIC remap, the IDT entry, the assembly handler, acknowledging the PIC, and turning interrupts on last. If any one is missing, nothing happens and there is no error message to help. The circular buffer also took me a while, especially why one slot is always left empty and why getc has to turn interrupts off while it reads.

I also had a lot of problems with the tools rather than the code, like quitting qemu in curses mode and pasting into nano by mistake. Next time I would start earlier, test each small step before moving on, and write more of the code myself so it is easier to explain.
