#include "pic.h"
#include "../source/io.h"

void pic_remap(s32int offset1, s32int offset2)
{
    // Begin initialisation
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);

    // Set interrupt offsets
    outb(PIC_1_DATA, offset1);
    outb(PIC_2_DATA, offset2);

    // Configure the connection between both controllers
    outb(PIC_1_DATA, 4);
    outb(PIC_2_DATA, 2);

    // Enable 8086 mode
    outb(PIC_1_DATA, PIC_ICW4_8086);
    outb(PIC_2_DATA, PIC_ICW4_8086);

    // Disable all hardware interrupts initially
    outb(PIC_1_DATA, 0xFF);
    outb(PIC_2_DATA, 0xFF);
}

void pic_acknowledge(u32int interrupt)
{
    if (interrupt >= PIC_2_OFFSET &&
        interrupt < PIC_2_OFFSET + 8)
    {
        outb(PIC_2_COMMAND, PIC_ACKNOWLEDGE);
    }

    outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);
}