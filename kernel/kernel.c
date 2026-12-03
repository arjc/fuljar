
typedef unsigned short uint16_t;
typedef unsigned char uint8_t;

#define VGA_MEMORY ((volatile uint16_t*)0xB8000)
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define WHITE_ON_BLACK 0x0F

int cursor_row = 0;
int cursor_col = 0;

int shift_pressed = 0;
int caps_lock = 0;

/* Keyboard scan code tables (Set 1) */

const char normal_keys[128] = {
    [0x02]='1', [0x03]='2', [0x04]='3',
    [0x05]='4', [0x06]='5', [0x07]='6',
    [0x08]='7', [0x09]='8', [0x0A]='9',
    [0x0B]='0', [0x0C]='-', [0x0D]='=',
    [0x0E]='\b', [0x0F]='\t',

    [0x10]='q', [0x11]='w', [0x12]='e',
    [0x13]='r', [0x14]='t', [0x15]='y',
    [0x16]='u', [0x17]='i', [0x18]='o',
    [0x19]='p', [0x1A]='[', [0x1B]=']',

    [0x1C]='\n', [0x1E]='a', [0x1F]='s',
    [0x20]='d', [0x21]='f', [0x22]='g',
    [0x23]='h', [0x24]='j', [0x25]='k',
    [0x26]='l', [0x27]=';', [0x28]='\'',
    [0x29]='`', [0x2B]='\\',

    [0x2C]='z', [0x2D]='x', [0x2E]='c',
    [0x2F]='v', [0x30]='b', [0x31]='n',
    [0x32]='m', [0x33]=',', [0x34]='.',
    [0x35]='/', [0x39]=' '
};

const char shifted_keys[128] = {
    [0x02]='!', [0x03]='@', [0x04]='#',
    [0x05]='$', [0x06]='%', [0x07]='^',
    [0x08]='&', [0x09]='*', [0x0A]='(',
    [0x0B]=')', [0x0C]='_', [0x0D]='+',

    [0x10]='Q', [0x11]='W', [0x12]='E',
    [0x13]='R', [0x14]='T', [0x15]='Y',
    [0x16]='U', [0x17]='I', [0x18]='O',
    [0x19]='P', [0x1A]='{', [0x1B]='}',

    [0x1E]='A', [0x1F]='S', [0x20]='D',
    [0x21]='F', [0x22]='G', [0x23]='H',
    [0x24]='J', [0x25]='K', [0x26]='L',
    [0x27]=':', [0x28]='"', [0x29]='~',
    [0x2B]='|',

    [0x2C]='Z', [0x2D]='X', [0x2E]='C',
    [0x2F]='V', [0x30]='B', [0x31]='N',
    [0x32]='M', [0x33]='<', [0x34]='>',
    [0x35]='?', [0x39]=' '
};

/* Read from an x86 I/O port */

static inline uint8_t inb(uint16_t port)
{
    uint8_t result;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(result)
        : "Nd"(port)
    );

    return result;
}

/* Terminal */

void clear_screen(void)
{
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        VGA_MEMORY[i] = (WHITE_ON_BLACK << 8) | ' ';

    cursor_row = 0;
    cursor_col = 0;
}

void scroll_screen(void)
{
    for (int i = 0; i < VGA_WIDTH * (VGA_HEIGHT - 1); i++)
        VGA_MEMORY[i] = VGA_MEMORY[i + VGA_WIDTH];

    for (int i = VGA_WIDTH * (VGA_HEIGHT - 1);
         i < VGA_WIDTH * VGA_HEIGHT; i++)
        VGA_MEMORY[i] = (WHITE_ON_BLACK << 8) | ' ';

    cursor_row = VGA_HEIGHT - 1;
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

void print(const char *str)
{
    while (*str)
        terminal_putc(*str++);
}

/* Keyboard driver */

char keyboard_getchar(void)
{
    while (1)
    {
        /* Wait until keyboard data is available */
        if (!(inb(0x64) & 1))
            continue;

        uint8_t scancode = inb(0x60);

        /* Ignore extended keys for now */
        if (scancode == 0xE0 || scancode == 0xE1)
            continue;

        /* Shift key pressed */
        if (scancode == 0x2A || scancode == 0x36)
        {
            shift_pressed = 1;
            continue;
        }

        /* Shift key released */
        if (scancode == 0xAA || scancode == 0xB6)
        {
            shift_pressed = 0;
            continue;
        }

        /* Caps Lock */
        if (scancode == 0x3A)
        {
            caps_lock = !caps_lock;
            continue;
        }

        /* Ignore other key releases */
        if (scancode & 0x80)
            continue;

        if (scancode >= 128)
            continue;

        char c = normal_keys[scancode];

        if (c >= 'a' && c <= 'z')
        {
            if (shift_pressed ^ caps_lock)
                c = c - 'a' + 'A';
        }
        else if (shift_pressed && shifted_keys[scancode])
        {
            c = shifted_keys[scancode];
        }

        if (c)
            return c;
    }
}

void kernel_main(void)
{
    clear_screen();

    print("ArjunOS v0.2");
    print("\nInteractive Terminal");
    print("\nKeyboard driver: ONLINE");
    print("\n\n>");

    while (1)
    {
        char c = keyboard_getchar();
        terminal_putc(c);
    }
}
