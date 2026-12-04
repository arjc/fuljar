#include "terminal/terminal.h"

typedef unsigned short uint16_t;

#define VGA_MEMORY ((volatile uint16_t*)0xB8000)
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define WHITE_ON_BLACK 0x0F

static int cursor_row = 0;
static int cursor_col = 0;

static void scroll_screen(void)
{
    for (int i = 0; i < VGA_WIDTH * (VGA_HEIGHT - 1); i++)
        VGA_MEMORY[i] = VGA_MEMORY[i + VGA_WIDTH];

    for (int i = VGA_WIDTH * (VGA_HEIGHT - 1);
         i < VGA_WIDTH * VGA_HEIGHT; i++)
        VGA_MEMORY[i] = (WHITE_ON_BLACK << 8) | ' ';

    cursor_row = VGA_HEIGHT - 1;
}

void terminal_clear_screen(void)
{
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        VGA_MEMORY[i] = (WHITE_ON_BLACK << 8) | ' ';

    cursor_row = 0;
    cursor_col = 0;
}

void terminal_putc(char c)
{
    if (c == '\n')
    {
        cursor_col = 0;
        cursor_row++;
    }
    else if (c == '\b')
    {
        if (cursor_col > 0)
        {
            cursor_col--;
            VGA_MEMORY[cursor_row * VGA_WIDTH + cursor_col] =
                (WHITE_ON_BLACK << 8) | ' ';
        }
    }
    else if (c == '\t')
    {
        for (int i = 0; i < 4; i++)
            terminal_putc(' ');
    }
    else
    {
        VGA_MEMORY[cursor_row * VGA_WIDTH + cursor_col] =
            (WHITE_ON_BLACK << 8) | c;

        cursor_col++;
    }

    if (cursor_col >= VGA_WIDTH)
    {
        cursor_col = 0;
        cursor_row++;
    }

    if (cursor_row >= VGA_HEIGHT)
        scroll_screen();
}

void terminal_print(const char *str)
{
    while (*str)
        terminal_putc(*str++);
}
