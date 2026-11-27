
ASM = nasm
CC = gcc
LD = ld

BUILD_DIR = build
ISO_DIR = iso

ASM_FLAGS = -f elf32

C_FLAGS = -m32 -std=gnu11 -ffreestanding \
          -fno-pie -fno-stack-protector \
          -fno-asynchronous-unwind-tables \
          -fno-unwind-tables -O2 -Wall -Wextra \
          -Ikernel

LD_FLAGS = -m elf_i386 -T linker.ld -nostdlib

KERNEL = $(ISO_DIR)/boot/kernel.bin
ISO = $(BUILD_DIR)/atm-teller-os.iso

# Automatically find source files
ASM_SOURCES = boot/boot.asm $(shell find kernel -name '*.asm')
C_SOURCES = $(shell find kernel -name '*.c')

# Convert source files into object files
ASM_OBJECTS = $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SOURCES))
C_OBJECTS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(C_SOURCES))

OBJECTS = $(ASM_OBJECTS) $(C_OBJECTS)

.PHONY: all clean run check

all: $(ISO)

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Compile Assembly files
$(BUILD_DIR)/%.o: %.asm
	mkdir -p $(dir $@)
	$(ASM) $(ASM_FLAGS) $< -o $@

# Compile C files
$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(C_FLAGS) -c $< -o $@

# Link kernel
$(KERNEL): $(OBJECTS) linker.ld
	$(LD) $(LD_FLAGS) -o $@ $(OBJECTS)

# Verify Multiboot header
check: $(KERNEL)
	grub-file --is-x86-multiboot $(KERNEL)
	@echo "Multiboot verification successful!"

# Create bootable ISO
$(ISO): $(KERNEL) iso/boot/grub/grub.cfg | $(BUILD_DIR)
	grub-mkrescue -o $@ $(ISO_DIR)

# Run in QEMU
run: $(ISO)
	qemu-system-i386 -cdrom $(ISO)

# Remove generated files
clean:
	rm -rf $(BUILD_DIR) $(KERNEL)
