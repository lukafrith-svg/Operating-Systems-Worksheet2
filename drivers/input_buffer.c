#include "input_buffer.h"

static char input_buffer[INPUT_BUFFER_SIZE];

static volatile unsigned int head = 0;
static volatile unsigned int tail = 0;

void input_buffer_add(char character)
{
    unsigned int next = (head + 1) % INPUT_BUFFER_SIZE;

    // Do not overwrite unread characters
    if (next == tail)
    {
        return;
    }

    input_buffer[head] = character;
    head = next;
}
int getc(void)
{
    // Return -1 if the buffer is empty
    if (head == tail)
    {
        return -1;
    }

    unsigned char character = input_buffer[tail];

    tail = (tail + 1) % INPUT_BUFFER_SIZE;

    return character;
}
void readline(char* buffer, unsigned int size)
{
    unsigned int index = 0;

    if (size == 0)
    {
        return;
    }

    while (1)
    {
        int character = getc();

        if (character == -1)
        {
            continue;
        }

        if (character == '\n')
        {
            fb_newline();
            break;
        }

        if (character == '\b')
        {
            if (index > 0)
            {
                index--;
                fb_backspace();
            }

            continue;
        }

        if (index < size - 1)
        {
            buffer[index++] = (char)character;
            fb_write_char((char)character);
        }
    }

    buffer[index] = '\0';
}