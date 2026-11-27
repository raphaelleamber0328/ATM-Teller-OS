
#include <stdint.h>

#include "keyboard.h"
#include "arch/i386/irq.h"
#include "arch/i386/pic.h"

/* PS/2 keyboard data port */
#define KEYBOARD_DATA_PORT 0x60

/* Keyboard input buffer */
#define KEYBOARD_BUFFER_SIZE 128

static volatile char keyboard_buffer[KEYBOARD_BUFFER_SIZE];
static volatile uint32_t buffer_head = 0;
static volatile uint32_t buffer_tail = 0;

/* Modifier state */
static int shift_pressed = 0;

/* Standard US keyboard map */
static const char keyboard_map[128] =
{
    [2] = '1', [3] = '2', [4] = '3',
    [5] = '4', [6] = '5', [7] = '6',
    [8] = '7', [9] = '8', [10] = '9',
    [11] = '0', [12] = '-', [13] = '=',
    [16] = 'q', [17] = 'w', [18] = 'e',
    [19] = 'r', [20] = 't', [21] = 'y',
    [22] = 'u', [23] = 'i', [24] = 'o',
    [25] = 'p', [26] = '[', [27] = ']',
    [30] = 'a', [31] = 's', [32] = 'd',
    [33] = 'f', [34] = 'g', [35] = 'h',
    [36] = 'j', [37] = 'k', [38] = 'l',
    [39] = ';', [40] = '\'',
    [41] = '`', [43] = '\\',
    [44] = 'z', [45] = 'x', [46] = 'c',
    [47] = 'v', [48] = 'b', [49] = 'n',
    [50] = 'm', [51] = ',', [52] = '.',
    [53] = '/', [57] = ' '
};

/* Shifted US keyboard map */
static const char keyboard_shift_map[128] =
{
    [2] = '!', [3] = '@', [4] = '#',
    [5] = '$', [6] = '%', [7] = '^',
    [8] = '&', [9] = '*', [10] = '(',
    [11] = ')', [12] = '_', [13] = '+',
    [16] = 'Q', [17] = 'W', [18] = 'E',
    [19] = 'R', [20] = 'T', [21] = 'Y',
    [22] = 'U', [23] = 'I', [24] = 'O',
    [25] = 'P', [26] = '{', [27] = '}',
    [30] = 'A', [31] = 'S', [32] = 'D',
    [33] = 'F', [34] = 'G', [35] = 'H',
    [36] = 'J', [37] = 'K', [38] = 'L',
    [39] = ':', [40] = '"',
    [41] = '~', [43] = '|',
    [44] = 'Z', [45] = 'X', [46] = 'C',
    [47] = 'V', [48] = 'B', [49] = 'N',
    [50] = 'M', [51] = '<', [52] = '>',
    [53] = '?', [57] = ' '
};

/* Read a byte from a hardware port */
static inline uint8_t keyboard_inb(uint16_t port)
{
    uint8_t value;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

/* Add a character to the keyboard buffer */
static void keyboard_buffer_push(char character)
{
    uint32_t next = (buffer_head + 1) % KEYBOARD_BUFFER_SIZE;

    /* Do not overwrite unread input */
    if (next == buffer_tail)
    {
        return;
    }

    keyboard_buffer[buffer_head] = character;
    buffer_head = next;
}

/* Keyboard interrupt handler */
static void keyboard_handler(void)
{
    uint8_t scan_code = keyboard_inb(KEYBOARD_DATA_PORT);

    /* Shift pressed */
    if (scan_code == 0x2A || scan_code == 0x36)
    {
        shift_pressed = 1;
        return;
    }

    /* Shift released */
    if (scan_code == 0xAA || scan_code == 0xB6)
    {
        shift_pressed = 0;
        return;
    }

    /* Ignore key-release codes */
    if (scan_code & 0x80)
    {
        return;
    }

    /* Backspace */
    if (scan_code == 0x0E)
    {
        keyboard_buffer_push('\b');
        return;
    }

    /* Enter */
    if (scan_code == 0x1C)
    {
        keyboard_buffer_push('\n');
        return;
    }

    if (scan_code >= 128)
    {
        return;
    }

    /* Convert scan code into a character */
    char character = shift_pressed
        ? keyboard_shift_map[scan_code]
        : keyboard_map[scan_code];

    if (character != 0)
    {
        keyboard_buffer_push(character);
    }
}

/* Initialize keyboard input */
void keyboard_initialize(void)
{
    shift_pressed = 0;
    buffer_head = 0;
    buffer_tail = 0;

    irq_register_handler(1, keyboard_handler);

    pic_clear_mask(1);
}

/* Retrieve one character from the buffer */
int keyboard_getchar(void)
{
    if (buffer_head == buffer_tail)
    {
        return -1;
    }

    char character = keyboard_buffer[buffer_tail];

    buffer_tail = (buffer_tail + 1) % KEYBOARD_BUFFER_SIZE;

    return (unsigned char)character;
}
