CC = gcc
AS = gcc
LD = ld

CFLAGS = -m32 -ffreestanding -fno-pie -fno-stack-protector -O2 -Wall -Wextra -I.
ASFLAGS = -m32 -ffreestanding
LDFLAGS = -m elf_i386 -T kernel/linker.ld

all: iso

boot.o: boot/boot.s
	$(AS) $(ASFLAGS) -c $< -o $@

kernel.o: kernel/kernel.c terminal/besh.h
	$(CC) $(CFLAGS) -c $< -o $@

besh.o: terminal/besh.c terminal/besh.h drivers/io.h drivers/keyboard.h terminal/terminal.h
	$(CC) $(CFLAGS) -c $< -o $@

keyboard.o: drivers/keyboard.c drivers/keyboard.h drivers/io.h
	$(CC) $(CFLAGS) -c $< -o $@

terminal.o: terminal/terminal.c terminal/terminal.h
	$(CC) $(CFLAGS) -c $< -o $@

kernel.elf: boot.o kernel.o besh.o keyboard.o terminal.o
	$(LD) $(LDFLAGS) -o $@ $^

iso: kernel.elf
	mkdir -p iso/boot
	cp kernel.elf iso/boot/kernel.elf
	grub-mkrescue -o fuljar.iso iso

run: iso
	qemu-system-i386 -m 16M -smp 1 -cdrom fuljar.iso -display curses

clean:
	rm -f *.o kernel.elf fuljar.iso
	rm -f iso/boot/kernel.elf

.PHONY: all iso run clean
