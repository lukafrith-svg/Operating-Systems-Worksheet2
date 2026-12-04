CC = gcc

CFLAGS = -m32 -ffreestanding -fno-builtin -fno-stack-protector \
         -fno-pie -fno-pic -Wall -Wextra -c
AS = nasm
LD = ld

ASFLAGS = -f elf
LDFLAGS = -T source/link.ld -melf_i386
MONITOR_PORT ?= 45455
OBJECTS = source/loader.o \
          source/kmain.o \
          source/io.o \
          source/terminal.o \
          drivers/frame_buffer.o \
          drivers/pic.o \
          drivers/interrupts.o \
          drivers/keyboard.o \
          drivers/interrupt_asm.o \
          drivers/interrupt_handlers.o \
          drivers/hardware_interrupt_enabler.o \
          drivers/input_buffer.o
# Default target
all: os.iso

# Assemble the loader
source/loader.o: source/loader.asm
	$(AS) $(ASFLAGS) $< -o $@
# Compile the C kernel
source/kmain.o: source/kmain.c
	$(CC) $(CFLAGS) $< -o $@
drivers/pic.o: drivers/pic.c drivers/pic.h drivers/types.h source/io.h
	$(CC) $(CFLAGS) $< -o $@
drivers/frame_buffer.o: drivers/frame_buffer.c drivers/frame_buffer.h
	$(CC) $(CFLAGS) $< -o $@

# Compile interrupt handler
drivers/interrupts.o: drivers/interrupts.c
	$(CC) $(CFLAGS) $< -o $@
drivers/input_buffer.o: drivers/input_buffer.c drivers/input_buffer.h
	$(CC) $(CFLAGS) $< -o $@
source/terminal.o: source/terminal.c source/terminal.h
	$(CC) $(CFLAGS) $< -o $@
# Compile keyboard driver
drivers/keyboard.o: drivers/keyboard.c
	$(CC) $(CFLAGS) $< -o $@

# Assemble interrupt routines
drivers/interrupt_asm.o: drivers/interrupt_asm.asm
	$(AS) $(ASFLAGS) $< -o $@

drivers/interrupt_handlers.o: drivers/interrupt_handlers.asm
	$(AS) $(ASFLAGS) $< -o $@

drivers/hardware_interrupt_enabler.o: drivers/hardware_interrupt_enabler.asm
	$(AS) $(ASFLAGS) $< -o $@
source/io.o: source/io.asm
	$(AS) $(ASFLAGS) $< -o $@
# Link the kernel
kernel.elf: $(OBJECTS) source/link.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $@

# Create the bootable ISO
os.iso: kernel.elf iso/boot/grub/menu.lst iso/boot/grub/stage2_eltorito
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R \
		-b boot/grub/stage2_eltorito \
		-no-emul-boot \
		-boot-load-size 4 \
		-A os \
		-input-charset utf8 \
		-quiet \
		-boot-info-table \
		-o os.iso iso

# Run the operating system
run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt
run-curses: os.iso
	qemu-system-i386 -display curses \
		-monitor telnet:127.0.0.1:$(MONITOR_PORT),server,nowait \
		-boot d \
		-cdrom os.iso \
		-m 32
# Remove generated files
clean:
	rm -f source/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run run-curses clean