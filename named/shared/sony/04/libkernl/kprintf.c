/* kprintf.c. Serial and DECI2 console output. */
#include "kprintf.h"
#include "ee_regs.h"
#define DOUBLE_BIAS 1023
#define FRACTION_BITS 52
#define SIGNIFICAND_BITS (FRACTION_BITS + 1)
#define SIGN_EXP_BITS 12
#define GUARD_BITS 2
#define GUARD_MASK ((1UL << GUARD_BITS) - 1)
#define FTOI_OVERFLOW 9999
#define HIDDEN_BIT (1UL << FRACTION_BITS)
#define DECIMAL_SCALE 1000000.0

static void serialPutchar(int ch);
static int count = 0;
static char linebuf[LINE_SIZE];
static OutputChar _putchar = serialPutchar;

/* Wait for space in the serial transmitter and send a character. */
static int kputchar(int ch)
{
    while (SIO_ISR & SIO_TX_FULL) {
    }
    SIO_TXFIFO = ch;
    return ch;
}

/* Buffer DECI2 output until a newline or the line limit is reached. */
static void deci2Putchar(int ch)
{
    if (count >= LINE_SIZE - 2) {
        count = 0;
        linebuf[LINE_SIZE - 1] = 0;
        kputs(linebuf);
    }
    if (ch == '\n') {
        linebuf[count++] = ch;
        linebuf[count] = 0;
        count = 0;
        kputs(linebuf);
    } else {
        linebuf[count++] = ch;
    }
}

/* Translate LF to CR/LF for the serial console. */
static void serialPutchar(int ch)
{
    if (ch == '\n') {
        kputchar('\r');
        kputchar('\n');
    } else {
        kputchar(ch);
    }
}

/* Extract the significand and round when both low guard bits are set. */
static int ftoi(u_long bits)
{
    long shift = (bits << 1) >> SIGNIFICAND_BITS;
    shift -= DOUBLE_BIAS + FRACTION_BITS;
    if (shift < -SIGNIFICAND_BITS) return 0;
    if (shift > SIGN_EXP_BITS) return FTOI_OVERFLOW;
    bits = (bits << SIGN_EXP_BITS) >> SIGN_EXP_BITS;
    bits |= HIDDEN_BIT;
    if (shift < 0) {
        shift = -shift;
        bits >>= shift - GUARD_BITS;
        if ((bits & GUARD_MASK) == GUARD_MASK) {
            bits = (bits >> GUARD_BITS) + 1;
        } else {
            bits >>= GUARD_BITS;
        }
    } else {
        bits <<= shift;
    }
    return bits;
}

/* Scale a nonzero number to one decimal mantissa and print its exponent. */
static void printfloat(double value)
{
    int exp = 0;
    if (value < 0.0) {
        value = 0.0 - value;
        _putchar('-');
    }
    if (value < 0.1) {
        while (value < 0.1) {
            value *= 10.0;
            --exp;
        }
    } else if (value >= 1.0) {
        while (value >= 1.0) {
            value /= 10.0;
            ++exp;
        }
    }
    {
        int digits = ftoi(value * DECIMAL_SCALE);
        kprintf("0.%d", digits);
    }
    if (exp >= 0) {
        kprintf("e+%d", exp);
    } else {
        kprintf("e%d", exp);
    }
}

#define GET_NUMBER(type, short_type, long_type) \
    (length == 'l' ? NEXT_ARG(args, long_type) : \
     length == 'h' ? NEXT_ARG(args, short_type) : NEXT_ARG(args, type))

/* Process the kernel's small format language with interrupts masked. */
void _printf(const char *format, PrintArgs args)
{
    char number[NUMBER_SIZE];
    char *p;
    long value;
    u_long magnitude;
    int intr = DIntr();
    while (*format) {
        char *pad = 0;
        int length = 0;
        if (*format == '%') {
            for (;;) {
                switch (*++format) {
                case '0': {
                    int width = format[1] - '0';
                    int next = format[2];
                    if ((u_char)width < 10) {
                        if ((u_int)(next - '0') < 10) {
                            width = width * 10 + (next - '0');
                            format += 2;
                            if (width >= NUMBER_SIZE) width = NUMBER_SIZE - 1;
                        } else {
                            ++format;
                        }
                        pad = &number[NUMBER_SIZE - 1 - width];
                        while (width > 0) {
                            number[NUMBER_SIZE - 1 - width--] = '0';
                        }
                    }
                    continue;
                }
                case 'l':
                    length = 'l';
                    continue;
                case 'h':
                    length = 'h';
                    continue;
                case 'o': {
                    magnitude = GET_NUMBER(u_int, u_short, u_long);
                    p = &number[NUMBER_SIZE - 1];
                    *p = 0;
                    if (!magnitude) {
                        *--p = '0';
                    } else {
                        while (magnitude) {
                            *--p = '0' + (magnitude & 7);
                            magnitude >>= 3;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'x': {
                    magnitude = GET_NUMBER(u_int, u_short, u_long);
                    p = &number[NUMBER_SIZE - 1];
                    *p = 0;
                    if (!magnitude) {
                        *--p = '0';
                    } else {
                        while (magnitude) {
                            u_long digit = magnitude & 15;
                            if (digit >= 10) *--p = 'a' + digit - 10;
                            else *--p = '0' + digit;
                            magnitude >>= 4;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'd': {
                    value = GET_NUMBER(int, short, long);
                    p = &number[NUMBER_SIZE - 1];
                    *p = 0;
                    if (!value) {
                        *--p = '0';
                    } else {
                        if (value < 0) {
                            value = -value;
                            _putchar('-');
                        }
                        while (value) {
                            *--p = '0' + value % 10;
                            value /= 10;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'u': {
                    magnitude = GET_NUMBER(u_int, u_short, u_long);
                    p = &number[NUMBER_SIZE - 1];
                    *p = 0;
                    if (!magnitude) {
                        *--p = '0';
                    } else {
                        while (magnitude) {
                            *--p = '0' + magnitude % 10;
                            magnitude /= 10;
                        }
                    }
                    if (pad && pad < p) p = pad;
                    while (*p) _putchar(*p++);
                    break;
                }
                case 'e':
                case 'f': {
                    float real = NEXT_ARG(args, double);
                    if (real == 0.0f) {
                        _putchar('0');
                    } else {
                        printfloat(real);
                    }
                    break;
                }
                case 's': {
                    char *str = NEXT_ARG(args, char *);
                    if (!*str) {
                        _putchar('(');
                        _putchar('n');
                        _putchar('u');
                        _putchar('l');
                        _putchar('l');
                        _putchar(')');
                    } else {
                        p = str;
                        while (*p) _putchar(*p++);
                    }
                    break;
                }
                case 'c': {
                    value = NEXT_ARG(args, char);
                    _putchar(value);
                    break;
                }
                default:
                    break;
                }
                ++format;
                break;
            }
        } else {
            _putchar(*format++);
        }
    }
    if (intr) EIntr();
}

/* Format to the current console. */
void kprintf(const char *format, ...)
{
    PrintArgs args = PRINT_ARGS(format);
    _printf(format, args);
}

/* Temporarily direct formatted console output to DECI2. */
void scePrintf(const char *format, ...)
{
    OutputChar saved = _putchar;
    PrintArgs args = PRINT_ARGS(format);
    _putchar = deci2Putchar;
    _printf(format, args);
    _putchar = saved;
}
