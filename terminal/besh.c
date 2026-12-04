#include "drivers/keyboard.h"
#include "terminal/besh.h"
#include "terminal/commands/commands.h"
#include "terminal/terminal.h"

#define cmdMaxLen 78
#define cmdBufSize (cmdMaxLen + 1)

static int strEq(const char *left, const char *right)
{
    while (*left && *right && *left == *right) { left++; right++; }
    return *left == *right;
}

typedef void (*cmdFn)(void);

typedef struct
{
    const char *name;
    cmdFn handler;
} shellCmd;

// SHELL COMMANDS =======================================================
static const shellCmd commands[] = {
    {"clr", cmdClr},
    {"exit", cmdExit},
    {"reboot", cmdReboot}
};

static int runCmd(const char *input)
{
    for (unsigned int i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) if (strEq(input, commands[i].name))
        {
            commands[i].handler();
            return 1;
        }
    return 0;
}

// BESH MAIN ==========================================================

void beshRun(void)
{
    char cmd[cmdBufSize]; int cmdLen = 0;

    termClear();
    termPrint("FULJAR alpha0.2 First use lightweight jobs kernel");
    termPrint("\nVisit https://www.github.com/arjc/fuljar for for information");
    termPrint("\nAn Open Source Operating System By Arjun M Liji.");
    termPrint("\nBESH 1.0.1 Bourne Essential Shell -  a tribute to Jibesh");
    termPrint("\n\nBESH> ");

    while (1)
    {
        char c = keyGetChar();

        if (c == '\n')
        {
            termPut('\n');
            cmd[cmdLen] = '\0';

            if (cmdLen > 0 && !runCmd(cmd))
            {
                termPrint("Unknown command: ");
                termPrint(cmd);
                termPut('\n');
            }

            cmdLen = 0;
            termPrint("BESH> ");
        }
        else if (c == '\b')
        {
            if (cmdLen > 0)
            {
                cmdLen--;
                termPut('\b');
            }
        }
        else if (c >= ' ' && c <= '~' &&
                 cmdLen < cmdMaxLen)
        {
            cmd[cmdLen++] = c;
            termPut(c);
        }
    }
}
