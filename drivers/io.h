#ifndef fuljarIoH
#define fuljarIoH

typedef unsigned short u16;
typedef unsigned char u8;

static inline u8 inb(u16 port)
{
    u8 result;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(result)
        : "Nd"(port)
    );

    return result;
}

static inline void outb(u16 port, u8 value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

static inline void outw(u16 port, u16 value)
{
    __asm__ volatile (
        "outw %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

#endif
