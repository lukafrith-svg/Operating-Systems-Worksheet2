#include "terminal.h"
#include "../drivers/frame_buffer.h"
#include "../drivers/input_buffer.h"

#define COMMAND_BUFFER_SIZE 128

// Help command
static void command_help(char* args)
{
    (void)args;

    fb_write("Available commands:\n");
    fb_write("help        - List commands\n");
    fb_write("echo [text] - Display text\n");
    fb_write("clear       - Clear the screen\n");
    fb_write("version     - Display OS version\n");
}

// Echo command
static void command_echo(char* args)
{
    fb_write(args);
    fb_write("\n");
}

// Clear command
static void command_clear(char* args)
{
    (void)args;
    fb_clear();
}
// Version command
static void command_version(char* args)
{
    (void)args;

    fb_write("Tiny OS Version 1.0\n");
}

// Command structure
struct command
{
    const char* name;
    void (*function)(char* args);
};

// Available commands
static struct command commands[] =
{
    {"help", command_help},
    {"echo", command_echo},
    {"clear", command_clear},
    {"version", command_version}
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

// Compare two strings
static int strings_equal(const char* a, const char* b)
{
    while (*a != '\0' && *b != '\0')
    {
        if (*a != *b)
        {
            return 0;
        }

        a++;
        b++;
    }

    return *a == *b;
}

// Process and execute a command
static void terminal_execute(char* input)
{
    // Ignore leading spaces
    while (*input == ' ')
    {
        input++;
    }

    // Ignore empty input
    if (*input == '\0')
    {
        return;
    }

    // Find the end of the command
    char* args = input;

    while (*args != '\0' && *args != ' ')
    {
        args++;
    }

    // Separate command from arguments
    if (*args == ' ')
    {
        *args = '\0';
        args++;

        while (*args == ' ')
        {
            args++;
        }
    }

    // Search the command table
    for (unsigned int i = 0; i < COMMAND_COUNT; i++)
    {
        if (strings_equal(input, commands[i].name))
        {
            commands[i].function(args);
            return;
        }
    }

    // Handle unknown commands
    fb_set_colour(12, 0);

    fb_write("Unknown command: ");
    fb_write(input);
    fb_write("\n");

    fb_set_colour(15, 0);
}

// Main terminal loop
void terminal_run(void)
{
    char buffer[COMMAND_BUFFER_SIZE];

    fb_set_colour(10, 0);
    fb_write("Welcome to Tiny OS!\n");

    fb_set_colour(15, 0);
    fb_write("Type help for available commands.\n\n");

    while (1)
    {
        // Display the prompt
        fb_set_colour(10, 0);
        fb_write("myos> ");

        fb_set_colour(15, 0);

        // Read user input
        readline(buffer, sizeof(buffer));

        // Execute the entered command
        terminal_execute(buffer);
    }
}