# Operating Systems - Worksheet 2

UWE Operating Systems Coursework 2026/27

This worksheet involved creating a small operating system from scratch, starting with a basic assembly kernel and eventually implementing keyboard input, hardware interrupts and an interactive terminal.

# Quick Demonstration Guide

## Accessing the Repository

```bash
cd ~/Operating-Systems-Worksheet2
```

## Building the Operating System

```bash
make clean
make
```

If the driver object files have not been removed:

```bash
rm -f drivers/*.o
make
```

## Running the Operating System

```bash
make run-curses MONITOR_PORT=46782
```

Make sure the terminal window is large enough to display the full 80x25 VGA framebuffer.

If the monitor port is already in use, use a different port:

```bash
make run-curses MONITOR_PORT=46783
```

## Terminal Commands to Demonstrate

```text
help
echo hello world
version
invalidcommand
clear
help
```

Other things to demonstrate:

- Typing letters and numbers.
- Using Backspace to correct input.
- Pressing Enter without entering a command.
- Entering commands with arguments.
- Handling unknown commands.
- Clearing the screen and continuing to use the terminal.
- Screen scrolling when reaching the bottom.

## CPU Logging

```bash
make run
```

The following command was used during Part 1 Task 1 to verify the original assembly kernel:

```bash
grep -im 5 "EAX=cafebabe" logQ.txt
```

The kernel has since been extended, so the original result is provided in the Task 1 screenshot.

## Stopping QEMU

From another terminal:

```bash
telnet 127.0.0.1 46782
```

Then enter:

```text
quit
```

Alternatively, find the running QEMU process:

```bash
pgrep -u "$USER" -af qemu-system-i386
```

And stop the relevant process:

```bash
kill PID
```

Replace PID with the relevant process ID.

## Git Commands

```bash
git status
git add .
git commit -m "Describe changes"
git push
```

---

# Worksheet 2 Part 1 - Starting a Tiny OS

## Task 1 - Booting a Basic Operating System

The first task involved creating a very basic operating system capable of booting through GRUB and executing assembly instructions.

This was quite different from Worksheet 1, as previously the programs were running within Linux. In this worksheet, I had to create the kernel and organise how it would be loaded into memory myself.

### Assembly Loader

The assembly loader contains a Multiboot header, which allows GRUB to recognise the kernel.

```asm
MAGIC_NUMBER equ 0x1BADB002
FLAGS equ 0x0
CHECKSUM equ -MAGIC_NUMBER
```

The magic number identifies the kernel as Multiboot compatible. The checksum ensures that the three values add together to zero within 32 bits.

Initially, the kernel was very simple and only stored a value inside the EAX register.

```asm
loader:
    mov eax, 0xCAFEBABE

.loop:
    jmp .loop
```

The infinite loop is necessary because there is no operating system to return control to once the instructions have finished executing.

### Linker Script

I created a linker script to determine where the kernel is placed in memory.

```ld
ENTRY(loader)

SECTIONS {
    . = 0x00100000;
```

`ENTRY(loader)` tells the linker where execution of the kernel begins.

The kernel starts at memory address `0x00100000`, which is 1 MiB. This avoids lower areas of memory that may already be used by the BIOS and other hardware.

The linker script also separates the code, read-only data, initialised data and uninitialised data into their respective sections.

### GRUB and ISO Image

GRUB Legacy was used to boot the operating system.

I copied the `stage2_eltorito` file from the university server and created a `menu.lst` configuration file.

```text
default=0
timeout=0

title os
kernel /boot/kernel.elf
```

The kernel was then packaged into a bootable ISO using `genisoimage`.

### Makefile

Rather than manually assembling, linking and generating the ISO every time I made a change, I created a Makefile to automate the process.

```makefile
kernel.elf: $(OBJECTS) source/link.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@
```

I also added a target to run the operating system using QEMU.

QEMU allows me to test the operating system without needing to boot it on an actual computer.

### Testing

I enabled CPU logging in QEMU to check whether the assembly instructions had actually been executed.

```bash
grep -im 5 "EAX=cafebabe" logQ.txt
```

| Test | Expected Result | Actual Result |
|---|---|---|
| Generate ISO | Bootable ISO created | Successful |
| GRUB | Load the kernel | Successful |
| Kernel execution | EAX contains CAFEBABE | EAX=cafebabe |
| Makefile | Build operating system | Successful |

Seeing `EAX=cafebabe` in the log confirmed that the operating system had successfully booted and executed my assembly instructions.

![Task 1 CPU Register Output](Screenshots/ptjer.png)

### Difficulties Faced

One of the main differences with this task was that there was no immediate visual output.

Usually, when writing a program, I can print something to the console to check whether it is working. In this case, I had to inspect the CPU log instead.

This helped me understand how instructions can be verified directly through register values, even when there is no display driver available.

### References

Gaster, B. R. Worksheet 2 Part 1 - Starting a Tiny OS, Task 1.

---

## Task 2 - Calling C from Assembly

The next task involved extending the kernel so that functions written in C could be called from assembly.

This was useful because writing the entire operating system in assembly would become increasingly difficult as more functionality was added.

### Stack Allocation

Unlike a normal C program, the kernel does not have a runtime environment that automatically sets up a stack for it.

I therefore allocated a stack manually.

```asm
STACK_SIZE equ 4096

section .bss
align 16

kernel_stack:
    resb STACK_SIZE
```

This reserves 4096 bytes of memory for the stack.

```asm
mov esp, kernel_stack + STACK_SIZE
```

ESP is set to the upper end of the allocated memory because the stack grows downwards.

### Calling C Functions

I implemented three fairly simple C functions:

- `sum_of_three()`
- `multiply()`
- `maximum()`

For example:

```c
int sum_of_three(int a, int b, int c)
{
    return a + b + c;
}
```

These were made accessible to the assembly loader using `extern`.

```asm
extern sum_of_three
extern multiply
extern maximum
```

To call the sum function, the arguments are pushed onto the stack in reverse order.

```asm
push 30
push 20
push 10
call sum_of_three
add esp, 12
```

The `call` instruction transfers execution to the C function and stores the return address.

The result is returned through EAX.

Once the function finishes, ESP is increased by 12 bytes to remove the three arguments, since each integer occupies four bytes.

### Compiling C

I extended the Makefile to support compiling C alongside assembly.

```makefile
CFLAGS = -m32 -ffreestanding -fno-builtin -fno-stack-protector \
         -fno-pie -fno-pic -Wall -Wextra -c
```

Some important flags are:

| Flag | Purpose |
|---|---|
| -m32 | Generates 32-bit code |
| -ffreestanding | Indicates that there is no normal hosted C environment |
| -fno-builtin | Prevents reliance on compiler-provided library functions |
| -fno-stack-protector | Disables stack protection that requires additional runtime support |
| -Wall -Wextra | Enables additional compiler warnings |

Because this is a kernel, I cannot simply use standard library functions such as `printf()`.

### Testing

The arithmetic functions were later displayed using the framebuffer implemented in Task 3.

| Function | Input | Expected | Actual |
|---|---|---|---|
| sum_of_three | 10, 20, 30 | 60 | 60 |
| multiply | 5, 8 | 40 | 40 |
| maximum | 25, 50 | 50 | 50 |

The functions returned the expected values when tested from C.

The assembly loader also contains calls to these functions using the stack-based calling convention.

### Difficulties Faced

The main thing I had to get used to was manually passing arguments between assembly and C.

Normally, when calling a function in C, the compiler handles the arguments and stack automatically. Here, I had to understand where the arguments were being stored, why they were pushed in reverse order and why the stack needed to be cleaned afterwards.

### References

Gaster, B. R. Worksheet 2 Part 1 - Starting a Tiny OS, Task 2.

---

## Task 3 - Framebuffer Driver

This task involved creating a way for the operating system to display information on the screen.

Since I did not have access to functions such as `printf()`, I needed to implement my own way of displaying characters, strings and integers.

I separated the framebuffer into its own C source and header files so that it could be reused throughout the rest of the operating system.

### Memory-Mapped I/O

The VGA text framebuffer is located at memory address `0xB8000`.

```c
static volatile unsigned short* framebuffer =
    (volatile unsigned short*) 0xB8000;
```

Writing directly to this memory changes what appears on the screen.

The screen is 80 characters wide and 25 characters high. Each character occupies two bytes:

- One byte contains the ASCII character.
- One byte contains its colour attributes.

The pointer is marked as `volatile` because the framebuffer represents hardware memory. Writes to this memory should not be optimised away by the compiler.

### Framebuffer API

| Function | Purpose |
|---|---|
| fb_clear() | Clears the screen |
| fb_write_char() | Displays a single character |
| fb_write() | Displays a string |
| fb_write_int() | Displays an integer |
| fb_move() | Moves the cursor |
| fb_set_colour() | Changes text and background colours |
| fb_newline() | Moves onto the next line |
| fb_backspace() | Removes the previous character |

The newline and Backspace functions were added during Part 2.

### Cursor Positioning

Although the screen is displayed as a two-dimensional grid, the framebuffer itself is a one-dimensional section of memory.

I therefore calculate the position using:

```c
int position = cursor_y * FB_WIDTH + cursor_x;
```

For example, coordinate (10, 5) would be:

```text
5 * 80 + 10 = 410
```

The cursor coordinates are checked when manually moving the cursor to prevent invalid positions.

### Displaying Characters and Colours

The background and foreground colours are combined into a single value.

```c
unsigned short colour = (background << 4) | foreground;

framebuffer[position] =
    (colour << 8) | (unsigned char)character;
```

The background colour occupies the upper four bits of the colour attribute, while the foreground occupies the lower four bits.

The colour is then shifted by eight bits so that the ASCII character can occupy the lower byte of the framebuffer entry.

After writing a character, the cursor moves forward.

If it reaches the end of the row, it moves onto the next one.

### Displaying Strings

Displaying a string is essentially just displaying individual characters repeatedly.

```c
for (int i = 0; text[i] != '\0'; i++)
{
    fb_write_char(text[i]);
}
```

This allowed me to reuse the existing character function rather than rewriting the framebuffer logic.

### Clearing the Screen

To clear the framebuffer, I replace every character with a space.

```c
for (int i = 0; i < FB_WIDTH * FB_HEIGHT; i++)
{
    framebuffer[i] = (colour << 8) | ' ';
}
```

The cursor coordinates are then reset to zero.

This was initially useful for removing the text left behind by GRUB when the operating system started.

It was later reused for the terminal's `clear` command.

### Displaying Integers

Since there is no `printf()`, I had to manually convert integers into ASCII characters.

```c
do
{
    buffer[index++] = '0' + (value % 10);
    value /= 10;
}
while (value > 0);
```

The modulo operator gets the final digit of the number, and dividing by 10 removes that digit.

For example, 123 would produce 3, 2 and then 1.

The digits are therefore stored backwards, so I display them in reverse order.

```c
while (index > 0)
{
    fb_write_char(buffer[--index]);
}
```

The function also supports negative numbers and zero.

### Hardware Cursor

Initially, the text was being displayed at the correct position, but the blinking hardware cursor was not following it.

To fix this, I implemented the `outb` function in assembly.

```asm
outb:
    mov dx, [esp + 4]
    mov al, [esp + 8]
    out dx, al
    ret
```

This allows C functions to send a byte of data to an I/O port.

The VGA cursor position is updated using:

```c
outb(0x3D4, 14);
outb(0x3D5, (position >> 8) & 0xFF);

outb(0x3D4, 15);
outb(0x3D5, position & 0xFF);
```

The position is separated into its upper and lower bytes before being sent to the VGA controller.

### Testing

I created a temporary test kernel to demonstrate the framebuffer functionality alongside the arithmetic functions from Task 2.

| Feature | Expected Result | Actual Result |
|---|---|---|
| Character output | Display a character | Successful |
| String output | Display text | Successful |
| Screen clearing | Remove GRUB text | Successful |
| Colours | Display different text colours | Successful |
| Cursor positioning | Display text at specific coordinates | Successful |
| Positive integers | Display 60 | 60 |
| Negative integers | Display -123 | -123 |
| Zero | Display 0 | 0 |
| Hardware cursor | Follow current position | Successful |

![Task 3 Framebuffer Output](Screenshots/Part1_Task3.png)

### Difficulties Faced

One of the issues I encountered was that the GRUB boot text was still visible when the operating system started. This was resolved by clearing the framebuffer before displaying anything.

Another issue was the hardware cursor not following the text. Initially, I was only updating the software cursor coordinates, which did not affect the actual blinking cursor. This required communicating with the VGA controller through I/O ports.

I also encountered several issues with QEMU's monitor port already being in use. This usually happened when a previous QEMU instance had not been properly closed.

I made the monitor port configurable in the Makefile so that I could use another port when necessary.

Some linker warnings regarding the executable stack were also produced. These did not prevent the operating system from compiling or running.

### References

Gaster, B. R. Worksheet 2 Part 1 - Starting a Tiny OS, Task 3.

---

# Worksheet 2 Part 2 - Interrupts and Keyboard Input

Part 2 involved extending the operating system from something that could only display information into something that the user could actually interact with.

This required implementing hardware interrupts, keyboard input, an input buffer and eventually a basic command-line terminal.

## Task 1 - Hardware Interrupts and Keyboard Input

### I/O Ports

Part 1 already included the `outb()` function, which allowed the operating system to write to hardware ports.

For Part 2, I also needed to read from hardware ports, so I implemented `inb()`.

```asm
inb:
    mov dx, [esp + 4]
    in al, dx
    ret
```

The port address is passed through the stack, and the value read from that port is returned through AL.

This is used by the keyboard driver to retrieve keyboard scan codes.

### Programmable Interrupt Controller

I implemented a driver for the Programmable Interrupt Controller (PIC).

The PIC is responsible for receiving hardware interrupt requests and forwarding them to the CPU.

I remapped the PIC interrupts so that they would not conflict with the interrupt vectors reserved for CPU exceptions.

The master PIC starts at interrupt 32, and the slave PIC starts at interrupt 40.

The keyboard uses IRQ1, which becomes interrupt 33 after remapping.

Initially, all hardware interrupts are masked. The keyboard interrupt is then unmasked when the interrupt system is initialised.

Once a keyboard interrupt has been handled, an acknowledgement is sent back to the PIC.

Without acknowledging the interrupt, the PIC may not deliver further interrupts correctly.

### Interrupt Descriptor Table

The Interrupt Descriptor Table (IDT) tells the CPU which function to execute when a particular interrupt occurs.

I allocated space for 256 interrupt descriptors.

The keyboard interrupt was registered at index 33.

```c
interrupts_init_descriptor(
    INTERRUPTS_KEYBOARD,
    (u32int)interrupt_handler_33
);
```

Each descriptor contains the address of its interrupt handler, along with information about the code segment and descriptor attributes.

The IDT is loaded using the assembly instruction `lidt`.

```asm
load_idt:
    mov eax, [esp + 4]
    lidt [eax]
    ret
```

### Assembly Interrupt Handler

When an interrupt occurs, the CPU needs to temporarily stop what it is currently doing and execute the interrupt handler.

The assembly interrupt handler saves the CPU registers before calling the C interrupt handler.

Once the C function has finished, the registers are restored.

The `iret` instruction is used to return from the interrupt.

This allows the original program to continue executing after the keyboard input has been handled.

### Enabling Hardware Interrupts

I implemented two assembly functions for enabling and disabling hardware interrupts.

```asm
enable_hardware_interrupts:
    sti
    ret

disable_hardware_interrupts:
    cli
    ret
```

Interrupts are disabled while the operating system is being initialised.

Once the IDT and PIC have been configured, interrupts can safely be enabled.

### Keyboard Driver

The keyboard sends scan codes rather than ASCII characters.

The scan code is retrieved from port `0x60`.

```c
u8int keyboard_read_scan_code(void)
{
    return inb(0x60);
}
```

I implemented a function that converts supported scan codes into ASCII characters.

For example:

| Scan Code | Character |
|---|---|
| 0x02 | 1 |
| 0x10 | q |
| 0x1E | a |
| 0x39 | Space |
| 0x1C | Enter |
| 0x0E | Backspace |

Key release codes are ignored, as I only want to process the initial key press.

### Handling Keyboard Interrupts

When interrupt 33 occurs, the interrupt handler reads the keyboard scan code and converts it into ASCII.

Initially, the characters were displayed directly through the framebuffer.

This allowed me to test whether the interrupt system and keyboard driver were working before implementing anything more complicated.

The final version of the interrupt handler instead adds characters to an input buffer. Displaying the characters is handled separately.

### Backspace and Enter

I extended the framebuffer API to support Backspace and Enter.

Backspace moves the cursor backwards and replaces the previous character with a space.

Enter moves the cursor onto the next line.

These were necessary to make the keyboard input behave more like a normal terminal.

### Testing

The initial keyboard test involved typing directly into the operating system.

| Test | Expected Behaviour |
|---|---|
| Letter keys | Display corresponding letters |
| Number keys | Display corresponding numbers |
| Space | Insert a space |
| Enter | Move onto the next line |
| Backspace | Remove previous character |
| Key release | Ignore release scan codes |

![Part 2 Keyboard Input](Screenshots/Part2_Task1.png)

### Difficulties Faced

This was probably one of the more complicated parts of the worksheet because there were several components that needed to work together.

The PIC, IDT, assembly interrupt handlers and keyboard driver all needed to be configured before keyboard input could work.

I also encountered compilation errors caused by missing header includes and incorrectly named assembly files.

The Makefile needed to be updated whenever a new source file was introduced, otherwise the relevant functions would not be linked into the kernel.

Breaking the implementation down into smaller sections helped make it easier to identify where problems were occurring.

### References

Gaster, B. R. Worksheet 2 Part 2, Task 1.

---

## Task 2 - Input Buffer API

Initially, the keyboard interrupt handler displayed characters directly onto the screen.

Although this worked for displaying keyboard input, the operating system did not have a proper way of storing and retrieving the text entered by the user.

I therefore implemented an input buffer.

### Circular Buffer

I used a circular buffer with 256 allocated character slots.

```c
#define INPUT_BUFFER_SIZE 256

static char input_buffer[INPUT_BUFFER_SIZE];

static volatile unsigned int head = 0;
static volatile unsigned int tail = 0;
```

The head represents where the next character will be inserted, while the tail represents where the next character will be retrieved.

When either index reaches the end of the buffer, it wraps back around to the beginning.

```c
unsigned int next = (head + 1) % INPUT_BUFFER_SIZE;
```

This allows the same section of memory to be reused without moving every character whenever one is removed.

One slot is reserved to distinguish a full buffer from an empty one, meaning the buffer can hold up to 255 unread characters.

### Adding Characters

When a keyboard interrupt occurs, the converted character is added to the buffer.

```c
void input_buffer_add(char character)
{
    unsigned int next = (head + 1) % INPUT_BUFFER_SIZE;

    if (next == tail)
    {
        return;
    }

    input_buffer[head] = character;
    head = next;
}
```

If the buffer is full, the new character is discarded rather than overwriting existing unread input.

### getc()

The `getc()` function retrieves the oldest available character from the buffer.

```c
int getc(void)
{
    if (head == tail)
    {
        return -1;
    }

    unsigned char character = input_buffer[tail];

    tail = (tail + 1) % INPUT_BUFFER_SIZE;

    return character;
}
```

If the buffer is empty, the function returns -1.

Otherwise, it retrieves the character and moves the tail forward.

This means that characters are read in the same order that they were entered.

### readline()

The `readline()` function repeatedly calls `getc()` until the user presses Enter.

It stores the characters inside a supplied character array.

Backspace decreases the current index, allowing the user to correct their input before submitting it.

```c
if (character == '\b')
{
    if (index > 0)
    {
        index--;
        fb_backspace();
    }

    continue;
}
```

The function also checks that there is enough space remaining before storing another character.

```c
if (index < size - 1)
{
    buffer[index++] = (char)character;
    fb_write_char((char)character);
}
```

One byte is reserved for the null terminator.

```c
buffer[index] = '\0';
```

This prevents the function from writing outside the supplied buffer and allows the resulting input to be treated as a C string.

### Synchronisation

Keyboard input is added by the interrupt handler, while characters are retrieved by the main kernel.

The head and tail variables are marked as volatile so that the compiler does not assume their values remain unchanged.

There is a single producer and a single consumer.

The interrupt handler updates the head, while `getc()` updates the tail.

This is suitable for the current simple single-CPU implementation, although a more complicated operating system would require more consideration of synchronisation and memory ordering.

### Testing

I created a temporary test kernel that repeatedly asked the user to enter some text.

The entered text was then displayed back to the user.

```text
Enter some text: hello world
You entered: hello world
```

This was used to test the input buffer independently before implementing command processing.

| Test | Expected Behaviour |
|---|---|
| Normal input | Returns entered text |
| Numerical input | Returns entered numbers |
| Backspace | Removes characters from input |
| Empty input | Returns an empty string |
| Multiple lines | Continues accepting new input |
| Long input | Does not exceed supplied buffer |

![Input Buffer Test](Screenshots/Part2_Task2.png)

### Difficulties Faced

One issue with the initial implementation was that both the keyboard interrupt handler and the main kernel could modify the framebuffer.

I later changed this so that the interrupt handler only collects keyboard input, while `readline()` is responsible for displaying it.

This also made it easier to prevent Backspace from deleting the terminal prompt, since `readline()` knows how many characters the user has entered.

Another issue was making sure the input could not exceed the size of the supplied character array.

I addressed this by checking the current index and reserving space for the null terminator.

### Current Limitations

The `readline()` function currently polls `getc()` while waiting for input.

This works, but it is not particularly efficient because the CPU continues checking the buffer even when nothing is being typed.

A future improvement would be to allow the CPU to halt while waiting for input, using an interrupt-safe method of waking it when a character becomes available.

### References

Gaster, B. R. Worksheet 2 Part 2, Task 2.

---

## Task 3 - Interactive Terminal

The final task involved combining everything from the previous tasks into an interactive command-line terminal.

The terminal allows the user to enter commands, pass arguments to them and receive output from the operating system.

### Terminal Structure

I created two additional files:

```text
source/terminal.c
source/terminal.h
```

This keeps the terminal functionality separate from the kernel and hardware drivers.

The kernel now initialises the operating system and starts the terminal.

```c
void kmain(void)
{
    disable_hardware_interrupts();

    fb_set_colour(15, 0);
    fb_clear();

    interrupts_install_idt();
    enable_hardware_interrupts();

    terminal_run();
}
```

### Available Commands

I implemented four commands rather than only implementing the required minimum of two.

| Command | Purpose |
|---|---|
| help | Displays the available commands |
| echo [text] | Displays the supplied text |
| clear | Clears the framebuffer |
| version | Displays the operating system version |

### Command Table

Rather than having a large number of if statements checking every possible command, I used a structure containing a command name and a function pointer.

```c
struct command
{
    const char* name;
    void (*function)(char* args);
};
```

The commands are stored inside an array.

```c
static struct command commands[] =
{
    {"help", command_help},
    {"echo", command_echo},
    {"clear", command_clear},
    {"version", command_version}
};
```

This makes it fairly straightforward to add additional commands in the future.

A new command would only require its own function and another entry in the command table.

### Parsing Commands

The terminal first removes any leading spaces from the entered string.

It then searches for the first space after the command name.

For example:

```text
echo hello world
```

The first space is replaced with a null terminator.

```text
echo\0hello world\0
```

This separates the original string into the command and its arguments.

```text
Command: echo
Arguments: hello world
```

The terminal can then search for the command name without including the arguments.

### String Comparison

Since the operating system does not have access to the standard C library, I implemented a basic alternative to `strcmp()`.

```c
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
```

This compares both strings character by character.

If they are identical, the function returns 1.

Otherwise, it returns 0.

### Executing Commands

The terminal searches through the command table.

```c
for (unsigned int i = 0; i < COMMAND_COUNT; i++)
{
    if (strings_equal(input, commands[i].name))
    {
        commands[i].function(args);
        return;
    }
}
```

If a matching command is found, its associated function is executed.

If there is no matching command, an error message is displayed in red.

### Echo Command

The echo command takes the supplied arguments and displays them using the framebuffer.

```c
static void command_echo(char* args)
{
    fb_write(args);
    fb_write("\n");
}
```

This demonstrates that the terminal can separate a command from its arguments and pass the arguments into the appropriate function.

### Clear Command

The clear command reuses the framebuffer clearing function from Part 1.

```c
static void command_clear(char* args)
{
    (void)args;
    fb_clear();
}
```

The terminal loop then displays another prompt after the command has finished.

### Terminal Loop

The terminal runs inside an infinite loop.

```c
while (1)
{
    fb_set_colour(10, 0);
    fb_write("myos> ");

    fb_set_colour(15, 0);

    readline(buffer, sizeof(buffer));

    terminal_execute(buffer);
}
```

Each iteration displays a prompt, retrieves a line of input and attempts to execute the command.

Once the command has finished, the process repeats.

### Screen Scrolling

Originally, the framebuffer wrapped back to the top of the screen when the cursor reached the bottom.

This was not particularly useful for an interactive terminal because new output would begin overwriting old output.

I therefore implemented screen scrolling.

```c
for (int i = 0; i < FB_WIDTH * (FB_HEIGHT - 1); i++)
{
    framebuffer[i] = framebuffer[i + FB_WIDTH];
}
```

Every row is moved upwards by one row.

The final row is then cleared and the cursor is kept at the bottom of the screen.

This makes the terminal behave more like a normal command-line interface.

### Error Handling

The terminal handles unknown commands by displaying an error message.

For example:

```text
myos> hello
Unknown command: hello
```

Empty input is ignored, allowing the user to press Enter without causing an error.

### Testing

The following tests were used to demonstrate the terminal functionality.

| Input | Expected Result |
|---|---|
| help | List available commands |
| echo hello world | Display hello world |
| version | Display Tiny OS Version 1.0 |
| hello | Unknown command message |
| clear | Clear the screen |
| Empty input | Display another prompt |
| Backspace | Correct entered input |
| Multiple commands | Continue accepting commands |

![Terminal Commands](Screenshots/Part2_Task3.png)

![Unknown Command Handling](Screenshots/Part2_Task3_Error.png)

![Clear Command](Screenshots/Part2_Task3_Clear.png)

### Difficulties Faced

One of the problems I encountered was an undefined reference to `terminal_run()` when linking the kernel.

The terminal source file existed and the function was declared correctly, but I had forgotten to include `source/terminal.o` inside the Makefile's object list.

Once the object file was added, the kernel was able to link successfully.

Another particularly confusing issue occurred when implementing the `clear` command.

After clearing the screen, the terminal appeared to stop working. Neither the prompt nor the characters I was typing were visible.

However, the operating system was still receiving keyboard input.

Initially, I thought the issue was related to the framebuffer, cursor positioning or colour attributes. I reviewed and changed parts of the framebuffer driver while trying to identify the problem.

It eventually turned out that the size of the VS Code terminal was causing an issue with QEMU's curses display.

Resizing the terminal resolved the problem.

Although the issue itself was not caused by the kernel, investigating it resulted in a few useful improvements:

- Separating keyboard input collection from character display.
- Preventing Backspace from deleting the terminal prompt.
- Adding proper screen scrolling.
- Improving the handling of input that exceeds the supplied buffer.

This also showed me that not every issue encountered when testing an operating system is necessarily caused by the operating system itself.

### References

Gaster, B. R. Worksheet 2 Part 2, Task 3.

---

# Current Limitations and Future Improvements

Although the operating system can boot, display information, receive keyboard input and execute commands, it is still fairly basic.

Some limitations include:

- The keyboard driver does not fully support modifier keys such as Shift.
- Extended keyboard scan codes are not fully supported.
- The input buffer has a fixed size.
- New keyboard input is discarded if the buffer is full.
- The input API uses polling while waiting for characters.
- There is no command history.
- There is no filesystem.
- Only the keyboard interrupt has been implemented.
- There is no multitasking or process management.

Some possible future improvements would be adding command history using the arrow keys, supporting uppercase letters, implementing additional hardware interrupt handlers and improving how the CPU waits for keyboard input.

The command table also makes it relatively easy to add additional terminal commands.

# Conclusion

Overall, I found this worksheet considerably more interesting than simply writing normal C programs because I was able to see how some of the functionality that an operating system normally provides is actually implemented.

Part 1 involved setting up the foundations of the operating system, including the bootloader, kernel, stack and framebuffer.

Part 2 built on this by introducing hardware interrupts, keyboard input, an input buffer and eventually an interactive terminal.

One of the main things I learned was how much functionality is normally handled automatically by an existing operating system and the C runtime.

Even something as simple as displaying a string or receiving keyboard input requires several different components to work together.

There were a few difficulties throughout the implementation, particularly with linking source files, configuring QEMU and identifying display-related issues.

However, by implementing and testing each component separately, I was able to gradually build them into a functioning interactive operating system.

The final result is a small operating system that boots through GRUB, communicates with hardware through memory-mapped I/O and hardware ports, processes keyboard interrupts and allows the user to interact with a basic terminal.