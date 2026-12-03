CC = gcc
AS = gcc
LD = ld

CFLAGS = -m32 -ffreestanding -fno-pie -fno-stack-protector -O2 -Wall -Wextra
ASFLAGS = -m32 -ffreestanding
LDFLAGS = -m elf_i386 -T kernel/linker.ld

all: iso

boot.o: boot/boot.s
	$(AS) $(ASFLAGS) -c $< -o $@

kernel.o: kernel/kernel.c
	$(CC) $(CFLAGS) -c $< -o $@

kernel.elf: boot.o kernel.o
	$(LD) $(LDFLAGS) -o $@ $^

iso: kernel.elf
	mkdir -p iso/boot
	cp kernel.elf iso/boot/kernel.elf
	grub-mkrescue -o arjun.iso iso

run: iso
	qemu-system-i386 -m 16M -smp 1 -vga std -cdrom arjun.iso

clean:
	rm -f *.o kernel.elf arjun.iso
	rm -f iso/boot/kernel.elf

.PHONY: all iso run clean
