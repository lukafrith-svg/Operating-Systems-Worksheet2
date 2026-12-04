#include "../drivers/frame_buffer.h"
#include "../drivers/interrupts.h"
#include "../drivers/hardware_interrupt_enabler.h"
#include "../drivers/input_buffer.h"
#include "terminal.h"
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
    disable_hardware_interrupts();

    fb_set_colour(15, 0);
    fb_clear();

    interrupts_install_idt();
    enable_hardware_interrupts();

    terminal_run();
}