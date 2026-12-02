AS = nasm
LD = ld

ASFLAGS = -f elf
LDFLAGS = -T source/link.ld -melf_i386

OBJECTS = source/loader.o

# Default target
all: os.iso

# Assemble the loader
source/loader.o: source/loader.asm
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

# Remove generated files
clean:
	rm -f source/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run clean