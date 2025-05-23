NAME = kernel.bin

OUT_DIR = isofiles/boot

OUT_FILE = $(OUT_DIR)/$(NAME)

BOOT_SRC = 	src/multiboot_header.asm \
			src/boot.asm

BOOT_OBJ = $(patsubst src/%.asm,$(OUT_DIR)/%.o,$(BOOT_SRC))

NASM = nasm

NASM_FLAGS = -f elf64

LD_SCRIPT = linker.ld

all: $(OUT_FILE)

$(OUT_FILE): $(BOOT_OBJ)
	ld -n -nostdlib -static -T $(LD_SCRIPT) -o $(OUTFILE) $(BOOT_OBJ)
	cp $< $@ 

$(OUT_DIR)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(NASM) $(NASM_FLAGS) $< -o $@

clean:
	rm -rf $(BOOT_OBJ)

fclean: clean
	rm -rf $(OUT_FILE)

re: fclean all

.PHONY: all clean fclean re
