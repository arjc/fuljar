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

.section .bss
.align 16
stackBottom:
.skip 16384
stackTop:

.section .text
.global bootStart
.type bootStart, @function

bootStart:
    mov $stackTop, %esp

    call kernelMain

halt:
    cli
    hlt
    jmp halt