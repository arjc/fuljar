#include "drivers/io.h"
#include "terminal/commands/commands.h"
#include "terminal/terminal.h"

static void rebootVm(void)
{
    __asm__ volatile ("cli");

    while (inb(0x64) & 0x02)
        ;

    outb(0x64, 0xFE);

    while (1)
        __asm__ volatile ("hlt");
}

void cmdReboot(void)
{
    termPrint("Rebooting FULJAR.\n");
    rebootVm();
}
