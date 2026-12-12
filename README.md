=======================================================================================================================================

FULJAR KERNEL <br />
\===========

The FULJAR "First Use lightweight jobs kernel by Arjun M Liji" kernel is a 32-bit x86 kernel and 
it is the core of any FULJAR operating system. It (doesn't) manage hardware, system resources, 
and provides the fundamental services for all other software.

![DEMO GIF](./.public/demo.gif)

Current features: 
-read keys from the keyboard
-write text to the screen
-BESH termnal with `clr`, `exit`, and `reboot` built-in commands
[not a full desktop operating system (yet)]

FULJAR is available under the MIT License. See [LICENSE](./LICENSE).

=======================================================================================================================================

# DOUMENTATION ON HOW TO BUILD ONE ON YOUR OWN...

# PREFACE

This documentation is suitable and could be easily understood by developers who know how to program and write code using C and have a basic idea about memory, CPU etc., and have not studied operating systems entirely but have an idea on basic operating system concepts; for instance know what a kernel is (just the basic idea is enough) or know how the system boots up. Only basics of x86 assembly is required get started, most of them are documented here.

I have essentially created a boilerplate / a way to create an operating system from scratch using the c programing language and some assembly code. Follow the steps and write create issues on this repo if you face any trouble during any steps, I will be more than happy to assist you.

# INDEX

- [Multiboot configuration header](#multiboot-configuration-header)
- [Kernel stack](#kernel-stack)
- [Entry point to kernel](#entry-point-to-kernel)
- [Initialize stack and call main](#init-stack-that-we-created-and-call-main)
- [Infinite loop using halt](#infinite-loop-using-halt)
- [How the kernel source is organized](#how-the-kernel-source-is-organized)
- [How the kernel displays text](#how-the-kernel-displays-text)
- [How keyboard input works](#how-keyboard-input-works)
- [`kernel/linker.ld`: arrange code in memory](#kernellinkerld-arrange-code-in-memory)
- [GRUB Config](#grub-config-isobootgrubgrubcfg)
- [Compile bootloader assembly](#compile-bootloader-assembly)
- [Build and link the kernel](#build-and-link-the-kernel)
- [Set up the ISO directory and copy the ELF](#set-up-the-iso-directory-and-copy-the-elf)
- [Create the bootable ISO](#create-the-bootable-iso)
- [Test the ISO](#test-the-iso)
- [Use the Makefile](#use-the-makefile)
- [What happens when it boots](#what-happens-when-it-boots)
- [Files written for this project](#files-written-for-this-project)
- [Documentation and learning links](#documentation-and-learning-links)
- [What the terminal can and cannot do today](#what-the-terminal-can-and-cannot-do-today)
- [What a more complete operating system usually contains](#what-a-more-complete-operating-system-usually-contains)
- [Where to add things next](#where-to-add-things-next)

# CHAPTER 1

### ------------------[1]------------------
**INSTALL TOOLS:**
>apt pakcage manager available in ubuntu, mint, debian etc. If you are on windows use wsl

```
sudo apt update
sudo apt install build-essential gcc-multilib grub-pc-bin grub-common xorriso mtools qemu-system-x86
```

`build-essential` for gcc, make and other tools 

`gcc-multilib` for compiling 32bit code

`grub-pc-bin grub-common` for GRUB bootloader (you can create your own bootloader too; but imo its not worth the extra effort)

`xorriso mtools` for createing ISO

`qemu-system-x86` for testing without VM (optional)

### ------------------[2]------------------
**CREATE THE OS FILE SYSEM**

```
mkdir -p FULJAR/boot FULJAR/kernel FULJAR/drivers \
  FULJAR/terminal/commands FULJAR/iso/boot/grub
cd FULJAR
touch boot/boot.s kernel/kernel.c kernel/linker.ld \
  drivers/io.h drivers/keyboard.c drivers/keyboard.h \
  terminal/besh.c terminal/besh.h terminal/terminal.c terminal/terminal.h \
  terminal/commands/commands.h terminal/commands/clr.c \
  terminal/commands/exit.c terminal/commands/reboot.c \
  iso/boot/grub/grub.cfg Makefile LICENSE
```
#### TREE

```
FULJAR/
├── boot/
│   └── boot.s                 # first startup assembly
├── kernel/
│   ├── kernel.c               # kernel entry point
│   └── linker.ld              # instructions for arranging the kernel
├── drivers/
│   ├── io.h                   # x86 port input/output helpers
│   ├── keyboard.c             # keyboard scan-code handling
│   └── keyboard.h
├── terminal/
│   ├── besh.c                 # BESH shell and built-in commands
│   ├── besh.h
│   ├── commands/
│   │   ├── commands.h        # built-in command declarations
│   │   ├── clr.c             # clear-screen command
│   │   ├── exit.c            # shutdown command
│   │   └── reboot.c          # restart command
│   ├── terminal.c             # VGA text output
│   └── terminal.h
├── iso/
│   └── boot/
│       └── grub/
│           └── grub.cfg       # Bootloader COnfig
├── Makefile                   # build instructions
├── LICENSE                    # MIT License
└── README.md                  # this guide
```

Each module has a header declaring the functions other modules can use.
`kernel/kernel.c` starts the shell; the keyboard driver, terminal display, and
command handling are implemented separately.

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

stackBottom:
.skip 16384
stackTop:
```
creates a 16KB memory area that your kernel will use as its stack

[`.bss` is how we create uninitialised static vars in asm]
[`.align` is to align next memory address to a 16-byte boundary]

`stackBottom:` marks the starting address of reserved stack memory
-- where `.skip 16384` reserves 16_384 bytes of memory.
`stackTop:` marks the address immediately after the 16KB reserved region.

> Dont get confused; the x86 stack grows downwards, from higher memory to lower memory addresses.

##### ENTRY POINT TO KERNEL 

```asm
.section .text
.global bootStart
.type bootStart, @function
```
`.text` section stores executable machine instructions
`bootStart` is used in the linker file `linker.ld`, so it must be global.


##### INIT STACK THAT WE CREATED AND CALL MAIN

```asm 
bootStart:
    mov $stackTop, %esp
    call kernelMain
```
Sets up stack that we created.
where, `esp` is the current stack pointer; this is common for all x86 systems.

Transfers execution to the C function `kernelMain`.

##### INFINITE LOOP USING HALT

```asm
halt:
    cli
    hlt
    jmp halt
```
Once `kernelMain()` returns, execution continues at the assembly code after
the call.
Without this, CPU shall execute unintended instructions...

# CHAPTER 3 [following chapter is an AI generated summary]

### ------------------[4]------------------

##### How the kernel source is organized

- `kernel/kernel.c` provides `kernelMain()`, the entry point called by
  `bootStart`. It starts BESH.
- `drivers/keyboard.c` polls the keyboard controller and translates supported
  scan codes into characters. Its public function is declared in
  `drivers/keyboard.h`.
- `drivers/io.h` contains the low-level x86 port input/output helpers shared by
  device code.
- `terminal/terminal.c` writes text to VGA memory, handles cursor movement and
  scrolling, and exposes its output functions through `terminal/terminal.h`.
- `terminal/besh.c` implements BESH (Bourne Essential Shell) and its command
  table. Each built-in command is implemented separately under
  `terminal/commands/`.
- `terminal/commands/commands.h` declares the command handlers used by BESH.


##### How the kernel displays text

The kernel uses the computer's VGA text area, a special region of memory at
address `0xB8000`. Writing a value there changes a character on the screen.
Each screen cell stores both a character and its color.

In `terminal/terminal.c`:

- `vgaW` and `vgaH` describe an 80-column by 25-row text screen.
- `txtCol` selects the character color.
- `curX` and `curY` remember the cursor position.
- `termClear()` fills the screen with spaces and resets the cursor.
- `termPut()` displays one character. It also handles newline,
  backspace, tab, and scrolling.
- `termPrint()` repeatedly calls `termPut()` to display a string.
- `scrollUp()` moves existing rows up when the cursor reaches the bottom.

This is a simple text display, not a window system or graphics desktop.

##### How keyboard input works

The keyboard does not give the kernel a ready-made C character. It sends small
numeric values called **scan codes**. The kernel reads them from hardware
input/output ports:

- Port `0x64` reports whether a scan code is ready.
- Port `0x60` supplies the scan code.

`keyGetChar()` in `drivers/keyboard.c` repeatedly checks the status port
until a key is ready. This repeated checking is called **polling**. The
function ignores key-release codes and unsupported extended-key prefixes,
then uses its normal and shifted lookup tables to turn a supported key into a
character. Port access is provided by `drivers/io.h`.

This implementation is deliberately small. It does not use keyboard
interrupts, and some keys (including many special or extended keys) are not
handled.


### ------------------[5]------------------

##### `kernel/linker.ld`: arrange code in memory

- `ENTRY(bootStart)` tells the linker which function should be the first one run.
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
- `menuentry "FULJAR"` defines that entry's name.
- `multiboot /boot/kernel.elf` asks GRUB to load that file as a Multiboot
  kernel.
- `boot` tells GRUB to start the kernel it just loaded.

# CHAPTER 4

### ------------------[#7]------------------

<a id="compile-bootloader-assembly"></a>
##### COMPILE Bootloader assembly
```sh
gcc -m32 -ffreestanding -c boot/boot.s -o boot.o
```
(compiled file: boot.o)

<a id="build-and-link-the-kernel"></a>
##### BUILD AND LINK THE KERNEL
```sh
make kernel.elf
```
This builds the kernel entry point, BESH, each command, the keyboard driver,
and the terminal, then links them into `kernel.elf`.

<a id="set-up-the-iso-directory-and-copy-the-elf"></a>
##### SETUP THE DIR FOR ISO AND COPY THE CREATED ELF

```sh
mkdir -p iso/boot && cp kernel.elf iso/boot/kernel.elf
```

<a id="create-the-bootable-iso"></a>
##### FINALIZE AND CREATE BOOTABLE ISO

```sh
grub-mkrescue -o fuljar.iso iso
```

-----------------(creates fuljar.iso)-----------------

<a id="test-the-iso"></a>
##### TEST ISO WITHOUT USING VM
```sh
qemu-system-i386 -m 16M -smp 1 -vga std -cdrom fuljar.iso
```
OR
```sh
qemu-system-i386 -m 16M -smp 1 -cdrom fuljar.iso -display curses
```


<a id="use-the-makefile"></a>
##### I have made a `make` tool to autocreate the iso
> Make sure that you have the `Makefile` in the cd to use make

`make` to automate all the above and create the iso
`make iso` to make iso from compiled kernel
`make run` to run the compiled kernel on terminal using qemu-system-i386
`make clean` delete previous make

> The `.s` and `.c` files are human-written source code. The `.o`, `.elf`, and `.iso` files are build products made from that source.

# ---------------------------------------------------------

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
6. **The processor begins at `bootStart`.** The linker marks `bootStart` as the
   kernel's entry point. The assembly code sets up a stack, then calls the C
   function `kernelMain`.
7. **The kernel starts the shell.** The keyboard driver reads key presses, the
   terminal displays text, and the shell dispatches recognized commands.

##### Files written for this project

| File | In simple terms |
| --- | --- |
| `boot/boot.s` | A small piece of x86 assembly. It contains the Multiboot header GRUB looks for, reserves a 16 KB stack, sets the stack pointer, and calls `kernelMain`. Assembly is used here because the processor needs a few very low-level instructions before C code can run. |
| `kernel/kernel.c` | The C entry point. It starts the shell. |
| `kernel/linker.ld` | Instructions for the linker, the program that combines compiled files. It places the kernel in memory starting at 1 MB, keeps the Multiboot header, and marks `bootStart` as the entry point. |
| `drivers/io.h` | Inline x86 port input/output helpers used by low-level device code. |
| `drivers/keyboard.c`, `drivers/keyboard.h` | Read keyboard scan codes and provide characters to the shell. |
| `terminal/terminal.c`, `terminal/terminal.h` | Display text using VGA memory and provide terminal output functions. |
| `terminal/besh.c`, `terminal/besh.h` | BESH command line and command dispatch table. |
| `terminal/commands/clr.c` | The `clr` built-in command. |
| `terminal/commands/exit.c` | The `exit` built-in command. |
| `terminal/commands/reboot.c` | The `reboot` built-in command. |
| `terminal/commands/commands.h` | Declarations for command handlers registered in BESH. |
| `iso/boot/grub/grub.cfg` | GRUB's menu and loading instructions. It selects the FULJAR entry, loads `/boot/kernel.elf` as a Multiboot kernel, and starts it. |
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

The terminal runs BESH (Bourne Essential Shell), which collects a line and
recognizes `clr` to clear the screen, `exit` to request shutdown through
QEMU/Bochs/VirtualBox poweroff ports, and `reboot` to restart the machine.
These are built-in kernel commands, not separate user-space programs; other
input is reported as an unknown command.

The current project also does not yet include a filesystem, user programs,
processes, networking, or a full memory manager. Those are common operating
system features, but they have not been built here. At this stage, the
keyboard-and-screen loop is the main interaction.

##### What a more complete operating system usually contains

These are common parts of operating systems. They do not all have to be
written at once, and there is no single required folder layout.

| Part | Simple explanation | FULJAR today |
| --- | --- | --- |
| Boot code and bootloader | Find the kernel, load it into memory, and start it. | GRUB does most of this; `boot/boot.s` provides the kernel's first instructions. |
| Kernel | The trusted central code that controls the computer. | A small kernel that starts a screen and reads keys. |
| Device drivers | Let the kernel communicate with devices such as keyboards, disks, and displays. | Keyboard scan-code handling is in `drivers/keyboard.c`; terminal output is in `terminal/terminal.c`. |
| Memory manager | Keeps track of which parts of RAM are in use and who may use them. | Not implemented yet; the kernel uses fixed hardware addresses and a simple stack. |
| Interrupt handling | Lets hardware signal the processor when something needs attention. | Not implemented for the keyboard; the kernel polls the keyboard instead. |
| Process scheduler | Shares the processor between multiple running programs. | Not implemented; there is one kernel loop. |
| Filesystem | Organizes files on a disk and lets programs read or write them. | Not implemented; the ISO only carries the boot files. |
| System calls | A safe, defined way for ordinary programs to ask the kernel for services. | Not implemented; there are no separate user programs. |
| Shell or graphical interface | Lets a person ask the computer to do things. | BESH is an in-kernel shell with `clr`, `exit`, and `reboot`; there is no desktop. |
| Networking and services | Allow communication with other computers and provide background features. | Not implemented. |

The folders separate responsibilities: `drivers/` contains keyboard and
hardware I/O code, `terminal/` contains display and shell code, and `kernel/`
contains the entry point and linker script. Splitting files makes the code
easier to navigate without changing what the kernel can do.

##### Where to add things next

Each built-in command has its own source file under `terminal/commands/`.
To add one, implement its handler, declare it in `commands.h`, then register
its name and handler in the BESH command table in `terminal/besh.c`.

The Makefile builds each module separately and links the resulting object
files into the kernel.
