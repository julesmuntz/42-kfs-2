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

NASM_FLAGS = -f elf64

LD_SCRIPT = linker.ld

all: $(OUT_FILE) iso

$(OUT_FILE): $(BOOT_OBJ)
	ld -n -nostdlib -static -T $(LD_SCRIPT) -o $(OUT_FILE) $(BOOT_OBJ)

$(OUT_DIR)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(NASM) $(NASM_FLAGS) $< -o $@

iso: $(ISO_NAME)

$(ISO_NAME):
	mkdir -p $(GRUB_OUT_DIR)
	cp $(GRUB_CONF) $(GRUB_OUT_DIR)
	grub-mkrescue -o $(ISO_NAME) $(ISO_OUT_DIR)

boot: $(ISO_NAME)
	qemu-system-x86_64 -cdrom $(ISO_NAME)

clean:
	rm -rf $(BOOT_OBJ)

fclean: clean
	rm -rf $(GRUB_OUT_DIR)
	rm -rf $(OUT_FILE)
	rm -rf $(ISO_NAME)

re: fclean all

.PHONY: all clean fclean re iso boot
