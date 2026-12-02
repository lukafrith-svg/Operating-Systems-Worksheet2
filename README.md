# Operating Systems - Worksheet 2

UWE Operating Systems Coursework 2026/27

## Worksheet 2 Part 1 - Starting a Tiny OS

### Git Commands

```bash
cd ~/Operating-Systems-Worksheet2
git add .
git commit -m "Describe what was completed"
git push
```

### Build and Run

Build the operating system:

```bash
make
```

Run the operating system with CPU logging:

```bash
make run
```

Run the operating system with framebuffer output:

```bash
make run-curses
```

Remove generated files:

```bash
make clean
```

## Task 1 - Booting a Basic Operating System

The purpose of this task was to create a basic operating system that boots using GRUB and executes assembly instructions without relying on an existing operating system.

Unlike Worksheet 1, where programs were executed within Linux, this worksheet requires a bootloader, kernel and custom linker script.

### Assembly Loader

The assembly loader contains a Multiboot header, which allows GRUB to recognise the kernel as a bootable operating system.

```asm
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER
```

The magic number identifies the kernel as Multiboot compatible. The checksum is calculated so that the magic number, flags and checksum add together to zero within 32 bits.

The initial kernel simply stores a hexadecimal value in the EAX register before entering an infinite loop.

```asm
loader:
    mov eax, 0xCAFEBABE

.loop:
    jmp .loop
```

The infinite loop prevents the processor from continuing into unintended instructions after completing the program.

### Linker Script

A custom linker script was created to define how the kernel is organised in memory.

```ld
ENTRY(loader)

SECTIONS {
    . = 0x00100000;
```

The `ENTRY(loader)` instruction defines the entry point of the kernel.

The starting memory address is set to `0x00100000`, which is equivalent to 1 MiB. This avoids lower memory regions used by the BIOS, bootloader and hardware.

The linker script also defines the `.text`, `.rodata`, `.data` and `.bss` sections and aligns them to 4 KiB boundaries.

### GRUB and ISO Image

GRUB Legacy was used to load the kernel. The `stage2_eltorito` file was copied from the university server into the GRUB directory.

A configuration file named `menu.lst` was created to specify which kernel should be loaded.

```text
default=0
timeout=0

title os
kernel /boot/kernel.elf
```

The kernel was then packaged into a bootable ISO image using `genisoimage`.

### Makefile

A Makefile was created to automate assembling the loader, linking the kernel, copying the kernel into the ISO directory and generating the ISO image.

```makefile
kernel.elf: $(OBJECTS) source/link.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@
```

The linker uses the custom linker script and combines the object files into an ELF executable.

A separate `run` target was created to launch the operating system using QEMU.

```makefile
run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt
```

QEMU allows the operating system to be tested inside an emulated computer rather than booting a physical machine.

#### Testing

The operating system was successfully booted using QEMU. CPU logging was enabled to confirm that the kernel executed the assembly instructions.

The following command was used to search the CPU log:

```bash
grep -im 5 "EAX=cafebabe" logQ.txt
```

| Test | Expected Result | Actual Result |
|---|---|---|
| Generate ISO | Bootable ISO created | Successful |
| GRUB | Load the kernel | Successful |
| Kernel execution | EAX contains CAFEBABE | EAX=cafebabe |
| Makefile | Build and run the operating system | Successful |

The CPU log confirmed that EAX contained `0xCAFEBABE`, demonstrating that the kernel had successfully booted and executed.

![Task 1 CPU Register Output](Screenshots/ptjer.png)

#### References

Gaster, B. R. Worksheet 2 Part 1 - Starting a Tiny OS, Task 1.


## Task 2 - Calling C from Assembly

The purpose of this task was to extend the operating system so that C functions could be called from assembly.

Unlike a normal C program, the kernel does not have an existing C runtime environment. Therefore, a stack must be allocated manually before calling C functions.

### Stack Allocation

```asm
STACK_SIZE equ 4096

section .bss
align 16

kernel_stack:
    resb STACK_SIZE
```

The `resb` instruction reserves 4096 bytes of memory for the stack.

The ESP register is then initialised to the upper address of the allocated stack.

```asm
mov esp, kernel_stack + STACK_SIZE
```

ESP is the stack pointer. The stack grows towards lower memory addresses as values are pushed onto it.

### Calling C Functions

Three C functions were implemented in `kmain.c`:

- `sum_of_three()` - Adds three integers.
- `multiply()` - Multiplies two integers.
- `maximum()` - Returns the larger of two integers.

```c
int sum_of_three(int a, int b, int c)
{
    return a + b + c;
}
```

The assembly loader uses `extern` to access functions defined within the C source file.

```asm
extern sum_of_three
extern multiply
extern maximum
```

Arguments are pushed onto the stack in reverse order according to the 32-bit C calling convention.

```asm
push 30
push 20
push 10
call sum_of_three
add esp, 12
```

The `call` instruction transfers execution to the C function while saving the return address on the stack.

The result of the function is returned through EAX.

After the function returns, ESP is increased by 12 bytes to remove the three arguments from the stack. Each argument occupies four bytes.

The same method is used to call the multiplication and maximum functions.

### Compiling C

The Makefile was extended to compile C source files and link them with the assembly loader.

```makefile
CFLAGS = -m32 -ffreestanding -fno-builtin -fno-stack-protector \
         -fno-pie -fno-pic -Wall -Wextra -c
```

The `-m32` flag generates 32-bit code, while `-ffreestanding` indicates that the program is not running in a normal hosted C environment.

The kernel does not have access to the standard C runtime or library functions such as `printf()`.

#### Testing

The functions were also tested visually using the framebuffer driver developed in Task 3.

| Function | Input | Expected Result | Actual Result |
|---|---|---|---|
| sum_of_three | 10, 20, 30 | 60 | 60 |
| multiply | 5, 8 | 40 | 40 |
| maximum | 25, 50 | 50 | 50 |

All three functions produced the expected results when called from the C kernel.



#### References

Gaster, B. R. Worksheet 2 Part 1 - Starting a Tiny OS, Task 2.


## Task 3 - Framebuffer Driver

The purpose of this task was to implement a framebuffer driver that allows the operating system to display characters, strings and integers without relying on an existing operating system or standard C library.

The framebuffer driver was separated into `frame_buffer.c` and `frame_buffer.h` so that its functions can be reused throughout the operating system.

### Memory-Mapped I/O

The VGA text framebuffer is located at memory address `0xB8000`.

```c
static volatile unsigned short* framebuffer =
    (volatile unsigned short*) 0xB8000;
```

Writing to this memory directly changes the characters displayed on the screen.

The VGA text display contains 80 columns and 25 rows. Each character occupies two bytes, with one byte containing the ASCII character and the other containing its colour attributes.

The `volatile` keyword is used because the framebuffer represents hardware memory and writes to it must not be removed by compiler optimisation.

### Framebuffer API

The driver provides the following functions:

| Function | Purpose |
|---|---|
| fb_clear() | Clears the framebuffer |
| fb_write_char() | Displays an individual character |
| fb_write() | Displays a string |
| fb_write_int() | Displays an integer |
| fb_move() | Moves the cursor to an X and Y coordinate |
| fb_set_colour() | Changes foreground and background colours |

These functions are declared in the framebuffer header file, allowing other parts of the operating system to access them.

### Cursor Positioning

The framebuffer is a one-dimensional region of memory, despite the display being two-dimensional.

The current position is calculated using the following expression:

```c
int position = cursor_y * FB_WIDTH + cursor_x;
```

For example, moving to coordinate (10, 5) calculates the framebuffer position as:

```text
5 * 80 + 10 = 410
```

This allows characters to be displayed at specific locations on the screen.

The cursor coordinates are validated to prevent writing outside the framebuffer.

### Displaying Characters and Colours

The character and colour information are combined before being written into the framebuffer.

```c
unsigned short colour = (background << 4) | foreground;

framebuffer[position] =
    (colour << 8) | (unsigned char)character;
```

The background colour is shifted by four bits to make space for the foreground colour.

The combined colour is then shifted by eight bits, allowing the ASCII character to occupy the lower byte.

After writing a character, the cursor is moved forward. If the cursor reaches the end of a row, it moves to the beginning of the next row.

The driver also recognises newline characters and moves the cursor to the next row.

### Displaying Strings

Strings are displayed by iterating through each character until the null terminator is reached.

```c
for (int i = 0; text[i] != '\0'; i++)
{
    fb_write_char(text[i]);
}
```

This allows the existing character output function to be reused rather than implementing a separate method of writing strings to memory.

### Clearing the Screen

The framebuffer is cleared by replacing every character with a space.

```c
for (int i = 0; i < FB_WIDTH * FB_HEIGHT; i++)
{
    framebuffer[i] = (colour << 8) | ' ';
}
```

The cursor coordinates are then reset to zero.

This removes any remaining text from the GRUB boot screen and provides a clean display for the operating system.

### Displaying Integers

Since the operating system does not have access to `printf()`, integers must be converted into individual ASCII characters manually.

```c
do
{
    buffer[index++] = '0' + (value % 10);
    value /= 10;
}
while (value > 0);
```

The modulo operator retrieves the final digit of the number, while integer division removes that digit.

For example, the number 123 produces the digits 3, 2 and 1.

These digits are stored in a temporary buffer and then displayed in reverse order.

```c
while (index > 0)
{
    fb_write_char(buffer[--index]);
}
```

The function also supports negative integers and zero.

### Hardware Cursor

Initially, the software cursor correctly controlled where characters were displayed, but the blinking hardware cursor remained in its original position.

To fix this, an assembly function named `outb` was implemented.

```asm
outb:
    mov dx, [esp + 4]
    mov al, [esp + 8]
    out dx, al
    ret
```

The function receives an I/O port address and a byte of data through the stack.

The `out` instruction sends the byte to the specified hardware port.

The framebuffer driver uses this function to update the VGA hardware cursor.

```c
outb(0x3D4, 14);
outb(0x3D5, (position >> 8) & 0xFF);

outb(0x3D4, 15);
outb(0x3D5, position & 0xFF);
```

The cursor position is split into its upper and lower bytes before being sent to the VGA controller.

The hardware cursor is updated when characters are displayed, the framebuffer is cleared or the cursor is moved.

### QEMU Curses Mode

QEMU was configured to run in curses mode so that the framebuffer output could be viewed directly within the terminal.

The Makefile was extended with a `run-curses` target.

```makefile
run-curses: os.iso
	qemu-system-i386 -display curses \
		-monitor telnet:127.0.0.1:45454,server,nowait \
		-boot d \
		-cdrom os.iso \
		-m 32
```

The QEMU monitor allows the emulator to be controlled from a second terminal.

#### Testing

A test kernel was created to demonstrate the framebuffer API and the C functions implemented in Task 2.

| Feature | Expected Result | Actual Result |
|---|---|---|
| Character output | Display a character | Successful |
| String output | Display welcome message | Successful |
| Screen clearing | Remove previous GRUB text | Successful |
| Foreground colours | Display differently coloured text | Successful |
| Cursor positioning | Display text at specified coordinates | Successful |
| Positive integer | Display 60 | 60 |
| Negative integer | Display -123 | -123 |
| Zero | Display 0 | 0 |
| Hardware cursor | Follow the current output position | Successful |

The framebuffer successfully displayed strings in multiple colours and positions, along with the results of the C functions.

![Task 3 Framebuffer Output](Screenshots/Part1_Task3.png)

#### Issues Encountered

During initial testing, the framebuffer contained text left behind by GRUB. This was resolved by implementing a function to clear the framebuffer before displaying new content.

The hardware cursor initially remained in its previous position. This was resolved by implementing the `outb` function and updating the VGA cursor position through its I/O ports.

Another issue occurred when launching QEMU because the monitor port was already in use. This was resolved by closing the previous QEMU instance before launching another.

Some linker warnings regarding the executable stack were produced during compilation, but these did not prevent the operating system from running.

#### Current Limitations

The framebuffer currently wraps back to the top of the screen when the bottom is reached rather than scrolling the existing content.

Keyboard input and command processing have not yet been implemented, as these are covered in Worksheet 2 Part 2.

#### References

Gaster, B. R. Worksheet 2 Part 1 - Starting a Tiny OS, Task 3.


## Part 1 Conclusion

Part 1 establishes the foundations of a basic operating system capable of booting through GRUB, executing assembly instructions, calling C functions and displaying information through a custom framebuffer driver.

The framebuffer API provides reusable functionality that will be used in Part 2 when keyboard input, interrupts and a basic terminal are implemented.