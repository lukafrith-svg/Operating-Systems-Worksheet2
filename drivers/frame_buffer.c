#include "frame_buffer.h"
#include "../source/io.h"

#define FB_WIDTH 80
#define FB_HEIGHT 25

static volatile unsigned short* framebuffer =
    (volatile unsigned short*) 0xB8000;

static unsigned short cursor_x = 0;
static unsigned short cursor_y = 0;

static unsigned char foreground = 15;
static unsigned char background = 0;

// Update the hardware cursor
static void fb_update_cursor(void)
{
    unsigned short position = cursor_y * FB_WIDTH + cursor_x;

    outb(0x3D4, 14);
    outb(0x3D5, (position >> 8) & 0xFF);

    outb(0x3D4, 15);
    outb(0x3D5, position & 0xFF);
}

// Scroll the screen upwards by one row
static void fb_scroll(void)
{
    unsigned short colour = (background << 4) | foreground;

    // Move all rows upwards
    for (int i = 0; i < FB_WIDTH * (FB_HEIGHT - 1); i++)
    {
        framebuffer[i] = framebuffer[i + FB_WIDTH];
    }

    // Clear the bottom row
    for (int i = FB_WIDTH * (FB_HEIGHT - 1);
         i < FB_WIDTH * FB_HEIGHT;
         i++)
    {
        framebuffer[i] = (colour << 8) | ' ';
    }

    cursor_y = FB_HEIGHT - 1;
}

// Set foreground and background colours
void fb_set_colour(unsigned char fg, unsigned char bg)
{
    foreground = fg & 0x0F;
    background = bg & 0x0F;
}

// Clear the framebuffer
void fb_clear(void)
{
    unsigned short colour = (background << 4) | foreground;

    for (int i = 0; i < FB_WIDTH * FB_HEIGHT; i++)
    {
        framebuffer[i] = (colour << 8) | ' ';
    }

    cursor_x = 0;
    cursor_y = 0;

    fb_update_cursor();
}

// Move the cursor
void fb_move(unsigned short x, unsigned short y)
{
    if (x < FB_WIDTH && y < FB_HEIGHT)
    {
        cursor_x = x;
        cursor_y = y;
    }

    fb_update_cursor();
}

// Write a single character
void fb_write_char(char character)
{
    if (character == '\n')
    {
        cursor_x = 0;
        cursor_y++;
    }
    else
    {
        unsigned short colour = (background << 4) | foreground;

        int position = cursor_y * FB_WIDTH + cursor_x;

        framebuffer[position] =
            (colour << 8) | (unsigned char)character;

        cursor_x++;

        if (cursor_x >= FB_WIDTH)
        {
            cursor_x = 0;
            cursor_y++;
        }
    }

    // Scroll instead of wrapping back to the top
    if (cursor_y >= FB_HEIGHT)
    {
        fb_scroll();
    }

    fb_update_cursor();
}

// Write a string
void fb_write(const char* text)
{
    for (int i = 0; text[i] != '\0'; i++)
    {
        fb_write_char(text[i]);
    }
}

// Write an integer
void fb_write_int(int number)
{
    char buffer[10];
    int index = 0;
    unsigned int value;

    if (number < 0)
    {
        fb_write_char('-');
        value = 0u - (unsigned int)number;
    }
    else
    {
        value = (unsigned int)number;
    }

    do
    {
        buffer[index++] = '0' + (value % 10);
        value /= 10;
    }
    while (value > 0);

    while (index > 0)
    {
        fb_write_char(buffer[--index]);
    }
}

// Move onto a new line
void fb_newline(void)
{
    fb_write_char('\n');
}

// Delete the previous character
void fb_backspace(void)
{
    if (cursor_x > 0)
    {
        cursor_x--;
    }
    else if (cursor_y > 0)
    {
        cursor_y--;
        cursor_x = FB_WIDTH - 1;
    }
    else
    {
        return;
    }

    unsigned short colour = (background << 4) | foreground;

    int position = cursor_y * FB_WIDTH + cursor_x;

    framebuffer[position] = (colour << 8) | ' ';

    fb_update_cursor();
}