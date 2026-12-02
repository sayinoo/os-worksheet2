OBJECTS = source/loader.o source/kmain.o drivers/io.o drivers/framebuffer.o drivers/pic.o drivers/interrupts.o drivers/interrupt_asm.o drivers/interrupt_handlers.o drivers/hardware_interrupt_enabler.o drivers/keyboard.o drivers/input.o source/shell.o
CC = gcc
CFLAGS = -I. -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c
AS = nasm
ASFLAGS = -f elf
LDFLAGS = -T source/link.ld -melf_i386

all: os.iso

kernel.elf: $(OBJECTS) source/link.ld
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	cp /opt/os/stage2_eltorito iso/boot/grub/
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o os.iso iso

run: os.iso
	qemu-system-i386 -display curses -monitor telnet::45454,server,nowait -boot d -cdrom os.iso -m 32 -no-reboot -d cpu -D logQ.txt

%.o: %.c $(wildcard drivers/*.h) $(wildcard source/*.h)
	$(CC) $(CFLAGS) $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt
