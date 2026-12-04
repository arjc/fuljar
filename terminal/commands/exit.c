#include "drivers/io.h"
#include "terminal/commands/commands.h"
#include "terminal/terminal.h"

static void powerOff(void)
{
    __asm__ volatile ("cli");

    outw(0x604, 0x2000);  /* QEMU ACPI */
    outw(0xB004, 0x2000); /* Bochs */
    outw(0x4004, 0x3400); /* VirtualBox ACPI */

    while (1)
        __asm__ volatile ("hlt");
}

void cmdExit(void)
{
    termPrint("Shutting down FULJAR.\n");
    powerOff();
}
