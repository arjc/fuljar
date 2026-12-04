#include "drivers/io.h"
#include "drivers/keyboard.h"
#include "terminal/besh.h"
#include "terminal/terminal.h"

#define COMMAND_MAX_LENGTH 78
#define COMMAND_BUFFER_SIZE (COMMAND_MAX_LENGTH + 1)

static int string_equals(const char *left, const char *right)
{
    while (*left && *right && *left == *right)
    {
        left++;
        right++;
    }

    return *left == *right;
}

static void shutdown_system(void)
{
    __asm__ volatile ("cli");

    outw(0x604, 0x2000);
    outw(0xB004, 0x2000);

    while (1)
        __asm__ volatile ("hlt");
}

static void reboot(void)
{
    __asm__ volatile ("cli");

    while (inb(0x64) & 0x02)
        ;

    outb(0x64, 0xFE);

    while (1)
        __asm__ volatile ("hlt");
}

typedef void (*command_handler_t)(void);

typedef struct
{
    const char *name;
    command_handler_t handler;
} shell_command_t;

static void clear_command(void)
{
    terminal_clear_screen();
}

static void exit_command(void)
{
    terminal_print("Shutting down FULJAR.\n");
    shutdown_system();
}

static void reboot_command(void)
{
    terminal_print("Rebooting FULJAR.\n");
    reboot();
}

static const shell_command_t commands[] = {
    {"clr", clear_command},
    {"exit", exit_command},
    {"reboot", reboot_command}
};

static int run_command(const char *input)
{
    for (unsigned int i = 0; i < sizeof(commands) / sizeof(commands[0]); i++)
    {
        if (string_equals(input, commands[i].name))
        {
            commands[i].handler();
            return 1;
        }
    }

    return 0;
}

void besh_run(void)
{
    char command[COMMAND_BUFFER_SIZE];
    int command_length = 0;

    terminal_clear_screen();

    terminal_print("FULJAR v0.2");
    terminal_print("\nBESH - Bourne Essential Shell");
    terminal_print("\nKeyboard driver: ONLINE");
    terminal_print("\n\nBESH> ");

    while (1)
    {
        char c = keyboard_getchar();

        if (c == '\n')
        {
            terminal_putc('\n');
            command[command_length] = '\0';

            if (command_length > 0 && !run_command(command))
            {
                terminal_print("Unknown command: ");
                terminal_print(command);
                terminal_putc('\n');
            }

            command_length = 0;
            terminal_print("BESH> ");
        }
        else if (c == '\b')
        {
            if (command_length > 0)
            {
                command_length--;
                terminal_putc('\b');
            }
        }
        else if (c >= ' ' && c <= '~' &&
                 command_length < COMMAND_MAX_LENGTH)
        {
            command[command_length++] = c;
            terminal_putc(c);
        }
    }
}
