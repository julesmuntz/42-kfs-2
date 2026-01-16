NAME = kfs.bin

ISO_NAME = kfs.iso

ISO_OUT_DIR = isofiles

GRUB_CONF = grub.cfg

GRUB_OUT_DIR = isofiles/boot/grub

OUT_DIR = isofiles/boot

OUT_FILE = $(OUT_DIR)/$(NAME)

BOOT_SRC = 	src/multiboot_header.asm \
			src/boot.asm

BOOT_OBJ = $(patsubst src/%.asm,$(OUT_DIR)/%.o,$(BOOT_SRC))

NASM = nasm

NASM_FLAGS = -f elf

C_SRC = src/kernel.c \
		src/lib/printk.c \
		src/lib/kfs_str.c \
		src/lib/kfs_mem.c \
		src/lib/kfs_ctype.c \
		src/lib/kfs_time.c \
		src/mouse/mouse.c \
		src/shell/shell.c

C_OBJ = $(patsubst src/%.c,$(OUT_DIR)/%.o,$(C_SRC))

CC = i386-elf-gcc

CPU_SPEED_RAW = $(shell awk -F': ' '/^cpu MHz/ {print $$2 * 1000; exit }' /proc/cpuinfo)

CPU_SPEED = $(shell printf "%.0fUL" $(CPU_SPEED_RAW))

C_FLAGS = -Wall -Werror -Wextra -g3 -DCPU_MHZ=$(CPU_SPEED) -iwithprefix include -ffreestanding -fno-pic -m32 -nostdlib -nostdinc -nodefaultlibs -fno-stack-protector -fno-builtin -c

LD = ld

LD_SCRIPT = linker.ld

LD_FLAGS = -n -nostdlib -static -m elf_i386 -T

all: $(OUT_FILE) iso

$(OUT_FILE): $(BOOT_OBJ) $(C_OBJ)
	$(LD) $(LD_FLAGS) $(LD_SCRIPT) -o $(OUT_FILE) $(BOOT_OBJ) $(C_OBJ)

$(OUT_DIR)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(NASM) $(NASM_FLAGS) $< -o $@

$(OUT_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(C_FLAGS) $< -o $@


iso: $(ISO_NAME)

$(ISO_NAME):
	mkdir -p $(GRUB_OUT_DIR)
	cp $(GRUB_CONF) $(GRUB_OUT_DIR)
	grub-mkrescue --compress=xz -o $(ISO_NAME) $(ISO_OUT_DIR) \
		--modules="multiboot normal"\
		--locales=""\
		--fonts=""

boot: $(ISO_NAME)
	qemu-system-i386 -cdrom $(ISO_NAME)

debug: $(ISO_NAME)
	qemu-system-i386 -cdrom $(ISO_NAME) -s -S &


clean:
	rm -rf $(BOOT_OBJ)
	rm -rf $(C_OBJ)

fclean: clean
	rm -rf $(GRUB_OUT_DIR)
	rm -rf $(OUT_FILE)
	rm -rf $(ISO_NAME)

re: fclean all

.PHONY: all clean fclean re iso boot debug
