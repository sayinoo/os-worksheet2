OBJECTS = source/loader.o source/kmain.o
CC = gcc
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -fno-pie -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c

all: os.iso

source/loader.o: source/loader.asm
	nasm -f elf source/loader.asm -o source/loader.o

source/kmain.o: source/kmain.c
	$(CC) $(CFLAGS) source/kmain.c -o source/kmain.o

kernel.elf: $(OBJECTS) source/link.ld
	ld -T source/link.ld -melf_i386 $(OBJECTS) -o kernel.elf

os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	cp /opt/os/stage2_eltorito iso/boot/grub/
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot -boot-load-size 4 -A os -input-charset utf8 -quiet -boot-info-table -o os.iso iso

run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

clean:
	rm -f source/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt
