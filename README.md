# PROJECT OPERATING SYSTEM 2026
=============================
The following Operating system project contains a 32bit x86 kernel
Current build features: 
- read keys from the keyboard
- write text to the screen
[It is not a full desktop operating system (yet)]

=============================

## PREFACE

This documentation is suitable and could be easily understood by developers who know how to program and write code using C and have a basic idea about memory, CPU etc., and have not studied operating systems entirely but have an idea on basic operating system concepts; for instance know what a kernel is (just the basic idea is enough) or know how the system boots up. Only basics of x86 assembly is required get started, most of them are documented here.

I have essentially created a boilerplate / a way to create an operating system from scratch using the c programing language and some assembly code. Follow the steps and write create issues on this repo if you face any trouble during any steps, I will be more than happy to assist you.

## =FORWARD=

# CHAPTER 1

### ------------------[1]------------------
**INSTALL TOOLS:**
>apt pakcage manager available in ubuntu, mint, debian etc. If you are on windows use wsl

```sh
sudo apt update
sudo apt install build-essential gcc-multilib grub-pc-bin grub-common xorriso mtools qemu-system-x86
```

#### `build-essential` for gcc, make and other tools 
#### `gcc-multilib` for compiling 32bit code
#### `grub-pc-bin grub-common` for GRUB bootloader 
>  you can create your own bootloader too; but imo its not worth the extra effort
#### `xorriso mtools` for createing ISO
#### `qemu-system-x86` for testing without VM (optional)

### ------------------[2]------------------
**CREATE THE OS FILE SYSEM**

```sh
mkdir -p ArjunOS/boot ArjunOS/kernel ArjunOS/iso/boot/grub
cd ArjunOS
touch boot/boot.s kernel/kernel.c kernel/linker.ld iso/boot/grub/grub.cfg Makefile
```
#### TREE

```text
ArjunOS/
├── boot/
│   └── boot.s                 # first startup assembly
├── kernel/
│   ├── kernel.c               # kernel
│   └── linker.ld              # instructions for arranging the kernel
│
├── drivers/                   # [TBI] hardware support, driver code
├── terminal/                  # [TBI] terminal and commands
├── iso/
│   └── boot/
│       └── grub/
│           └── grub.cfg       # Bootloader COnfig
├── Makefile                   # build instructions
└── README.md                  # this guide
```

The directories `drivers` and `terminal`'s basic functionality is managed in `kernel/kernel.c`. They are empty for the future.

# CHAPTER 2

### ------------------[3]------------------

#### STARTUP ENTRY POINT [boot/boot.s]

`boot.s` is entry point code for the kernel. 
- GRUB loads kernel into memory and transfers control to it. 
- The processor needs some initial setup before it can execute C code.

> C assumes that certain prerequisites already exist including a valid stack. In this freestanding kernel environment, assembly allows us to set up that stack ourselves. ==This is why I used Assembly instead of C==

> In assembly `$value` means a value, while `%esp` names a processor register. The GNU assembler documentation explains this syntax.

##### MULTIBOOT CONFIGURATION HEADER 

```asm
.set ALIGN,    1<<0
.set MEMINFO,  1<<1
.set FLAGS,    ALIGN | MEMINFO
.set MAGIC,    0x1BADB002
.set CHECKSUM, -(MAGIC + FLAGS)

.section .multiboot, "a"
.align 4

.long MAGIC
.long FLAGS
.long CHECKSUM
```

0x1BADB002 is the Multiboot header magic number stored in `MAGIC.`
GRUB searches the kernel binary for this specific value to identify a Multiboot-compatible kernel. It is like a recognizable signature.

`ALIGN` to inform bootloader to load the kernel at a 4B aligned address.

`MEMINFO` to inform bootloader to provide details about available memory.

`FLAGS` combines both. Since ALIGN | MEMINFO is 01 | 10 = 11.

When GRUB reads this header, it uses `FLAGS` to know that the kernel requires both 4B alignment and memory information.

`.long` tells the assembler to emit a 32-bit value.
`.multiboot` section is marked "a", meaning allocatable

##### KERNEL STACK

```asm
.section .bss
.align 16

stack_bottom:
.skip 16384
stack_top:
```
creates a 16KB memory area that your kernel will use as its stack

[`.bss` is how we create uninitialised static vars in asm]
[`.align` is to align next memory address to a 16-byte boundary]

`stack_bottom:` marks the starting address of reserved stack memory
-- where `.skip 16384` reserves 16_384 bytes of memory.
`stack_top:` marks the address immediately after the 16KB reserved region.

> Dont get confused; the x86 stack grows downwards, from higher memory to lower memory addresses.

##### ENTRY POINT TO KERNEL 

```asm
.section .text
.global _start
.type _start, @function
```
`.text` section stores executable machine instructions
`_start` is used in the linker file `linker.ld` so it is required that it becomes global function


##### INIT STACK THAT WE CREATED AND CALL MAIN

```asm 
_start:
    mov $stack_top, %esp
    call kernel_main
```
Sets up stack that we created.
where, `esp` is the current stack pointer; this is common for all x86 systems.

Transfers execution to C function kernel_main (our main function).

##### INFINITE LOOP USING HALT

```asm
halt:
    cli
    hlt
    jmp halt
```
Once kernel_main() is over, execution returns to assembly code immediately after call kernel_main.
Without this, CPU shall execute unintended instructions...

# CHAPTER 3 [following chapter is an AI generated summary]

### ------------------[4]------------------

##### `kernel/kernel.c`: the main kernel code

- The `typedef` lines give short names to unsigned 8-bit and 16-bit numbers.
  The kernel defines them itself because it is not using the normal C runtime.
- The `#define` lines name hardware locations and display settings:
  `VGA_MEMORY` points to the text screen, and the width, height, and color
  constants describe how the screen is used.
- `cursor_row`, `cursor_col`, `shift_pressed`, and `caps_lock` are shared
  state. They remember the text position and keyboard modifier keys.
- `normal_keys` and `shifted_keys` are lookup tables. A scan code is used as
  an array index to find the character for a key.
- `inb()` uses a small inline assembly instruction to read a byte from a
  hardware port. It is used by the keyboard code to read the keyboard
  controller.
- `clear_screen()`, `scroll_screen()`, `terminal_putc()`, and `print()` form a
  tiny text-output system. They fill VGA screen memory, move text when the
  screen is full, handle a few control characters, and print strings.
- `keyboard_getchar()` waits for keyboard data, reads a scan code, ignores
  unsupported or key-release codes, tracks Shift/Caps Lock, and returns a
  character for supported keys.
- `kernel_main()` is the C entry point called by `_start`. It clears the
  screen, prints the welcome text, and then loops forever reading and echoing
  characters.


##### How the kernel displays text

The kernel uses the computer's VGA text area, a special region of memory at
address `0xB8000`. Writing a value there changes a character on the screen.
Each screen cell stores both a character and its color.

In `kernel/kernel.c`:

- `VGA_WIDTH` and `VGA_HEIGHT` describe an 80-column by 25-row text screen.
- `WHITE_ON_BLACK` selects the character color.
- `cursor_row` and `cursor_col` remember where the next character should go.
- `clear_screen()` fills the screen with spaces and resets the cursor.
- `terminal_putc()` displays one character. It also handles newline,
  backspace, tab, and scrolling.
- `print()` repeatedly calls `terminal_putc()` to display a string.
- `scroll_screen()` moves existing rows up when the cursor reaches the bottom.

This is a simple text display, not a window system or graphics desktop.

##### How keyboard input works

The keyboard does not give the kernel a ready-made C character. It sends small
numeric values called **scan codes**. The kernel reads them from hardware
input/output ports:

- Port `0x64` reports whether a scan code is ready.
- Port `0x60` supplies the scan code.

`keyboard_getchar()` repeatedly checks the status port until a key is ready.
This repeated checking is called **polling**. The function ignores key-release
codes and the extended-key prefixes it does not support, then uses
`normal_keys` or `shifted_keys` to turn a supported key into a character.
`shift_pressed` and `caps_lock` track the state of those keys.

This implementation is deliberately small. It does not use keyboard
interrupts, and some keys (including many special or extended keys) are not
handled.


### ------------------[5]------------------

##### `kernel/linker.ld`: arrange code in memory

- `ENTRY(_start)` tells the linker which function should be the first one run.
- `SECTIONS` begins the rules for placing pieces of the compiled files.
- `. = 1M` starts the kernel's memory layout at 1 megabyte. This is a
  conventional location for this kind of small Multiboot kernel.
- `.multiboot` keeps the header. `KEEP` tells the linker not to discard it.
- `.text` contains instructions, `.rodata` contains read-only values such as
  text constants, `.data` contains initialized writable values, and `.bss`
  reserves space for writable values that start as zero.

The linker also handles compiler-created sections that are not named explicitly
in this short script.

### ------------------[6]------------------

##### GRUB Config `iso/boot/grub/grub.cfg`

- `set timeout=0` skips waiting at a boot menu.
- `set default=0` selects the first menu entry by default.
- `menuentry "ArjunOS"` defines that entry's name.
- `multiboot /boot/kernel.elf` asks GRUB to load that file as a Multiboot
  kernel.
- `boot` tells GRUB to start the kernel it just loaded.

# CHAPTER 4

### ------------------[7]------------------

#### FINAL COMPILE EXECUTE C AND `make` CONFIG

##### COMPILE Bootloader assembly
```sh
gcc -m32 -ffreestanding -c boot/boot.s -o boot.o
```
(compiled file: boot.o)
##### COMPILE Kernel
```sh 
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -O2 -Wall -Wextra -c kernel/kernel.c -o kernel.o
```
(compiled file: kernel.o)
##### LINK `boot.o` and `kernel.o`
```sh
ld -m elf_i386 -T kernel/linker.ld -o kernel.elf boot.o kernel.o
```
(creates `kernel.elf`) -- created by the rules of `linker.ld`
`.elf` files are 32-bit Intel x86 ELF executable 

##### SETUP THE DIR FOR ISO AND COPY THE CREATED ELF

```sh
mkdir -p iso/boot && cp kernel.elf iso/boot/kernel.elf
```

##### FINALIZE AND CREATE BOOTABLE ISO

```sh
grub-mkrescue -o arjun.iso iso
```

-----------------==(creates arjun.iso)==-----------------

##### TEST ISO WITHOUT USING VM
```sh
qemu-system-i386 -m 16M -smp 1 -vga std -cdrom arjun.iso
```
OR
```sh
qemu-system-i386 -m 16M -smp 1 -cdrom ArjunOS.iso -display curses
```

## ---BUILD TOOLS---

##### I have made a `make` tool to autocreate the iso
> Make sure that you have the `Makefile` in the cd to use make

`make` to automate all the above and create the ==iso==
`make iso` to just compile kernel and make iso
`make run` run os on terminal without vm 
`make clean` delete previous make

> The `.s` and `.c` files are human-written source code. The `.o`, `.elf`, and `.iso` files are build products made from that source.

# SUMMARY

##### What happens when it boots

1. The Makefile gives it 16 MB of memory, one CPU, and a standard VGA display.
2. **Firmware starts.** Firmware is small built-in startup
   software, similar to the BIOS in a physical computer. SeaBIOS is the
   firmware commonly seen in this QEMU setup.
3. **Firmware starts the bootable CD image.** The image contains GRUB, a
   separate boot program. Messages about an empty hard disk or floppy are
   normal if the computer has no bootable system on those devices.
4. **GRUB reads `iso/boot/grub/grub.cfg`.** The configuration tells GRUB to
   load `/boot/kernel.elf` using the Multiboot format.
5. **GRUB starts the kernel.** A kernel is the central part of an operating
   system that runs directly on the computer. GRUB uses the Multiboot header
   in the kernel file to recognize and load it.
6. **The processor begins at `_start`.** The linker marks `_start` as the
   kernel's entry point. The assembly code sets up a stack, then calls the C
   function `kernel_main`.
7. **The kernel clears the screen and prints its heading.** It then repeatedly
   waits for a key and prints the resulting character.

##### Files written for this project

| File | In simple terms |
| --- | --- |
| `boot/boot.s` | A small piece of x86 assembly. It contains the Multiboot header GRUB looks for, reserves a 16 KB stack, sets the stack pointer, and calls `kernel_main`. Assembly is used here because the processor needs a few very low-level instructions before C code can run. |
| `kernel/kernel.c` | The current kernel. It writes characters directly to the VGA text screen, reads keyboard input, and converts common keyboard scan codes into characters. |
| `kernel/linker.ld` | Instructions for the linker, the program that combines compiled files. It places the kernel in memory starting at 1 MB, keeps the Multiboot header, and marks `_start` as the entry point. |
| `iso/boot/grub/grub.cfg` | GRUB's menu and loading instructions. It selects the ArjunOS entry, loads `/boot/kernel.elf` as a Multiboot kernel, and starts it. |
| `Makefile` | A list of build steps and shortcuts. `make` follows these steps to compile the code, create the ISO, or launch QEMU. |
| `README.md` | This guide. |

# RESOURCE AND BIBLIOGRAPHY

##### Documentation and learning links

- [GNU GRUB Multiboot manual](https://www.gnu.org/software/grub/manual/multiboot/multiboot.html):
  the boot format used to hand control from GRUB to this kernel.
- [GCC manual](https://gcc.gnu.org/onlinedocs/): compiler options and C
  compilation.
- [GNU assembler manual](https://sourceware.org/binutils/docs/as.html):
  assembly directives and instruction syntax.
- [GNU linker scripts manual](https://sourceware.org/binutils/docs/ld/Scripts.html):
  how `kernel/linker.ld` places sections and selects the entry point.
- [GNU Make manual](https://www.gnu.org/software/make/manual/): how targets in
  the `Makefile` work.
- [QEMU system emulation manual](https://www.qemu.org/docs/master/system/):
  options for running virtual computers.
- [OSDev Wiki: Bare Bones](https://wiki.osdev.org/Bare_Bones): a community
  tutorial about building a small kernel. It is not an official standard, but
  it gives useful background and next steps.


# CONCLUSION

##### What the terminal can and cannot do today

The screen says “Interactive Terminal,” but this is not yet a command shell.
The kernel reads a character and immediately displays it. It does not collect
a line, recognize words such as `help`, or run commands.

The current project also does not yet include a filesystem, user programs,
processes, networking, or a full memory manager. Those are common operating
system features, but they have not been built here. At this stage, the
keyboard-and-screen loop is the main interaction.

##### What a more complete operating system usually contains

These are common parts of operating systems. They do not all have to be
written at once, and there is no single required folder layout.

| Part | Simple explanation | ArjunOS today |
| --- | --- | --- |
| Boot code and bootloader | Find the kernel, load it into memory, and start it. | GRUB does most of this; `boot/boot.s` provides the kernel's first instructions. |
| Kernel | The trusted central code that controls the computer. | A small kernel that starts a screen and reads keys. |
| Device drivers | Let the kernel communicate with devices such as keyboards, disks, and displays. | Basic keyboard and VGA code lives in `kernel/kernel.c`; there are no separate driver files yet. |
| Memory manager | Keeps track of which parts of RAM are in use and who may use them. | Not implemented yet; the kernel uses fixed hardware addresses and a simple stack. |
| Interrupt handling | Lets hardware signal the processor when something needs attention. | Not implemented for the keyboard; the kernel polls the keyboard instead. |
| Process scheduler | Shares the processor between multiple running programs. | Not implemented; there is one kernel loop. |
| Filesystem | Organizes files on a disk and lets programs read or write them. | Not implemented; the ISO only carries the boot files. |
| System calls | A safe, defined way for ordinary programs to ask the kernel for services. | Not implemented; there are no separate user programs. |
| Shell or graphical interface | Lets a person ask the computer to do things. | The screen echoes keys, but there is no command parser or desktop yet. |
| Networking and services | Allow communication with other computers and provide background features. | Not implemented. |

Folder names are just a way to organize source code; creating a folder does
not add that operating-system feature by itself. For example, `drivers/` can
hold driver source files when they are split out, and `terminal/` can hold
keyboard, screen, and command-interpreter files later. In this project, those
features are still in `kernel/kernel.c`.

##### Where to add things next

To add commands, the kernel will first need a line buffer: collect characters
until Enter, then compare the completed line with command names and call the
matching C function. For example, `help` could print a list and `clear` could
call the existing `clear_screen()` function. The current kernel does not do
this yet.

As the project grows, keyboard input, screen output, and commands can be moved
from `kernel/kernel.c` into separate source files. For now, keeping them
together makes it easier to see the complete path from a key press to a
character on the screen.
