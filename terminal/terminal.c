#include "terminal/terminal.h"

typedef unsigned short u16;

#define vgaMem ((volatile u16*)0xB8000)
#define vgaW 80
#define vgaH 25
#define txtCol 0x02

// current cur position
static int curX = 0;
static int curY = 0;

static void scrollUp(void) {
    for (int i = 0; i < vgaW * (vgaH - 1); i++) vgaMem[i] = vgaMem[i + vgaW];
    for (int i = vgaW * (vgaH - 1); i < vgaW * vgaH; i++) vgaMem[i] = (txtCol << 8) | ' ';
    curX = vgaH - 1;
}

void termClear(void) {
    for (int i = 0; i < vgaW * vgaH; i++) vgaMem[i] = (txtCol << 8) | ' ';

    curX = 0;
    curY = 0;
}

void termPut(char c)
{
    if (c == '\n')
    {
        curY = 0;
        curX++;
    }
    else if (c == '\b')
    {
        if (curY > 0)
        {
            curY--;
            vgaMem[curX * vgaW + curY] =
                (txtCol << 8) | ' ';
        }
    }
    else if (c == '\t')
    {
        for (int i = 0; i < 4; i++)
            termPut(' ');
    }
    else
    {
        vgaMem[curX * vgaW + curY] =
            (txtCol << 8) | c;

        curY++;
    }

    if (curY >= vgaW)
    {
        curY = 0;
        curX++;
    }

    if (curX >= vgaH)
        scrollUp();
}

void termPrint(const char *str)
{
    while (*str)
        termPut(*str++);
}
