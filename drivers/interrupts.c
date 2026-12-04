#include "interrupts.h"
#include "pic.h"
#include "../source/io.h"
#include "frame_buffer.h"
#include "keyboard.h"
#include "input_buffer.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD 33

static struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
static struct IDT idt;

void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high = (address >> 16) & 0xFFFF;
    idt_descriptors[index].offset_low = address & 0xFFFF;

    idt_descriptors[index].segment_selector = 0x08;
    idt_descriptors[index].reserved = 0;
    idt_descriptors[index].type_and_attr = 0x8E;
}

void interrupts_install_idt(void)
{
    interrupts_init_descriptor(
        INTERRUPTS_KEYBOARD,
        (u32int)interrupt_handler_33
    );

    idt.address = (u32int)&idt_descriptors;
    idt.size = sizeof(idt_descriptors) - 1;

    load_idt((u32int)&idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    // Enable keyboard IRQ1
    outb(0x21, inb(0x21) & ~(1 << 1));
}

void interrupt_handler(
    struct cpu_state cpu,
    u32int interrupt,
    struct stack_state stack
)
{
    (void)cpu;
    (void)stack;

    if (interrupt == INTERRUPTS_KEYBOARD)
    {
        while (inb(0x64) & 1)
        {
            u8int input = keyboard_read_scan_code();
            u8int ascii = keyboard_scan_code_to_ascii(input);

            if (ascii != 0)
            {
                input_buffer_add(ascii);
            }
        }

        pic_acknowledge(interrupt);
    }
}