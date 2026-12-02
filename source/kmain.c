#include "../drivers/frame_buffer.h"

int sum_of_three(int a, int b, int c)
{
    return a + b + c;
}

int multiply(int a, int b)
{
    return a * b;
}

int maximum(int a, int b)
{
    if (a > b)
    {
        return a;
    }

    return b;
}

void kmain(void)
{
    fb_clear();

    // Test string output
    fb_set_colour(15, 0);
    fb_write("Welcome to my Operating System!\n");

    fb_set_colour(10, 0);
    fb_write("Framebuffer driver successfully loaded!\n");

    // Test cursor positioning
    fb_move(10, 5);
    fb_set_colour(12, 0);
    fb_write("Testing cursor positioning.");

    // Test colours
    fb_set_colour(14, 0);
    fb_move(10, 7);
    fb_write("Testing text colours.");

    // Test integer output and C functions
    fb_set_colour(15, 0);
    fb_move(0, 10);

    fb_write("Sum of three: ");
    fb_write_int(sum_of_three(10, 20, 30));

    fb_write("\nMultiplication: ");
    fb_write_int(multiply(5, 8));

    fb_write("\nMaximum: ");
    fb_write_int(maximum(25, 50));

    fb_write("\nNegative number: ");
    fb_write_int(-123);

    fb_write("\nZero: ");
    fb_write_int(0);
}