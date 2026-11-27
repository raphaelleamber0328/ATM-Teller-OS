
#include "vga.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((volatile uint16_t*)0xB8000)

static uint16_t cursor_position = 0;
static uint8_t vga_color = 0x0F;

static uint16_t vga_entry(char character, uint8_t color)
{
    return (uint16_t)character | ((uint16_t)color << 8);
}

/* Clear the entire screen */
void vga_clear(void)
{
    for (uint16_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
    {
        VGA_MEMORY[i] = vga_entry(' ', vga_color);
    }

    cursor_position = 0;
}

/* Move existing lines upward when the screen is full */
static void vga_scroll(void)
{
    for (uint16_t i = 0; i < VGA_WIDTH * (VGA_HEIGHT - 1); i++)
    {
        VGA_MEMORY[i] = VGA_MEMORY[i + VGA_WIDTH];
    }

    /* Clear the last row */
    for (uint16_t i = VGA_WIDTH * (VGA_HEIGHT - 1);
         i < VGA_WIDTH * VGA_HEIGHT; i++)
    {
        VGA_MEMORY[i] = vga_entry(' ', vga_color);
    }

    cursor_position = VGA_WIDTH * (VGA_HEIGHT - 1);
}

void vga_initialize(void)
{
    cursor_position = 0;
    vga_color = 0x0F;
    vga_clear();
}

void vga_put_char(char c)
{
    if (c == '\n')
    {
        cursor_position =
            ((cursor_position / VGA_WIDTH) + 1) * VGA_WIDTH;
    }
    else
    {
        VGA_MEMORY[cursor_position] = vga_entry(c, vga_color);
        cursor_position++;
    }

    while (cursor_position >= VGA_WIDTH * VGA_HEIGHT)
    {
        vga_scroll();
    }
}

void vga_write(const char* str)
{
    while (*str)
    {
        vga_put_char(*str);
        str++;
    }
}

/* Remove the previous character */
void vga_backspace(void)
{
    if (cursor_position > 0)
    {
        cursor_position--;

        VGA_MEMORY[cursor_position] = vga_entry(' ', vga_color);
    }
}
