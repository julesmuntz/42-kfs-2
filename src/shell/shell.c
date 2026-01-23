#include "../kernel.h"
#include "shell.h"

extern int		kfs_write(char c);

#define PS1 "$ "
#define PS1_LEN 2

static char		command_buffer[MAX_COMMAND_LENGTH];
static int		command_length = 0;
static int		cursor_pos = 0;
static int		line_ready = 0;

uint16_t		prompt_row = 0;
static uint16_t	prompt_col = 0;

static void	redraw_from_cursor(void)
{
	uint16_t	saved_row;
	uint16_t	saved_col;

	saved_row = current_tty->cursor_row;
	saved_col = current_tty->cursor_col;
	display_deferred = 1;
	for (int i = cursor_pos; i < command_length; i++)
	{
		kfs_write(command_buffer[i]);
	}
	current_tty->history_buffer[current_tty->cursor_row][current_tty->cursor_col] = (selected_color << 8);
	current_tty->cursor_row = saved_row;
	current_tty->cursor_col = saved_col;
	display_deferred = 0;
	update_display();
}

void	shell_init(void)
{
	kfs_memset(command_buffer, 0, MAX_COMMAND_LENGTH);
	command_length = 0;
	cursor_pos = 0;
	line_ready = 0;
	prompt_row = current_tty->cursor_row;
	prompt_col = current_tty->cursor_col;
	printk(PS1);
}

int	shell_cursor_at_prompt_start(void)
{
	if (current_tty->cursor_row < prompt_row)
		return (1);
	if (current_tty->cursor_row == prompt_row
		&& current_tty->cursor_col <= prompt_col + PS1_LEN)
		return (1);
	return (0);
}

uint16_t	shell_get_min_col(void)
{
	if (current_tty->cursor_row == prompt_row)
		return (prompt_col + PS1_LEN);
	return (0);
}

void	shell_move_cursor(int direction)
{
	if (direction < 0)
	{
		if (cursor_pos > 0)
			cursor_pos--;
	}
	else if (direction > 0)
	{
		if (cursor_pos < command_length)
			cursor_pos++;
	}
}

void	shell_input_char(char c)
{
	int	line_is_full;

	if (line_ready)
		return ;
	if (c == '\n')
	{
		while (cursor_pos < command_length)
		{
			cursor_pos++;
			line_is_full = (current_tty->history_buffer[current_tty->cursor_row][VGA_WIDTH
					- 1] & 0xFF) != 0;
			if (current_tty->cursor_col < VGA_WIDTH - 1)
				current_tty->cursor_col++;
			else if (line_is_full)
			{
				current_tty->cursor_row++;
				current_tty->cursor_col = 0;
			}
		}
		command_buffer[command_length] = '\0';
		line_ready = 1;
		kfs_write('\n');
	}
	else if (c == '\b')
	{
		if (cursor_pos > 0)
		{
			for (int i = cursor_pos - 1; i < command_length - 1; i++)
				command_buffer[i] = command_buffer[i + 1];
			command_buffer[command_length - 1] = '\0';
			command_length--;
			cursor_pos--;
			if (current_tty->cursor_col > shell_get_min_col())
				current_tty->cursor_col--;
			else if (current_tty->cursor_row > prompt_row)
			{
				current_tty->cursor_row--;
				current_tty->cursor_col = VGA_WIDTH - 1;
			}
			redraw_from_cursor();
		}
	}
	else if (command_length < MAX_COMMAND_LENGTH - 1)
	{
		if (c >= 32 && c <= 126)
		{
			if (cursor_pos == command_length)
			{
				command_buffer[command_length++] = c;
				cursor_pos++;
				kfs_write(c);
			}
			else
			{
				for (int i = command_length; i > cursor_pos; i--)
					command_buffer[i] = command_buffer[i - 1];
				command_buffer[cursor_pos] = c;
				command_length++;
				kfs_write(c);
				cursor_pos++;
				redraw_from_cursor();
			}
		}
	}
}

void	shell_handle_delete(void)
{
	if (line_ready)
		return ;
	if (cursor_pos < command_length)
	{
		for (int i = cursor_pos; i < command_length - 1; i++)
		{
			command_buffer[i] = command_buffer[i + 1];
		}
		command_buffer[command_length - 1] = '\0';
		command_length--;
		redraw_from_cursor();
	}
}

static void	command_reboot(void)
{
	uint8_t	good;

	printk("Rebooting...\n");
	//CPU's RESET pin
	good = 0x02;
	while (good & 0x02)
		good = inb(0x64);
	outb(0x64, 0xFE);
}

static void	command_halt(void)
{
	printk("System Halted.\n");
	__asm__ __volatile__("cli; hlt");
}

static void command_stackdump() {
    uint32_t current_esp = get_esp();
    uint32_t current_ebp = get_ebp();
    uint32_t stack_base = 0x90000;
    
    printk("=== Kernel Stack Dump ===\n");
    printk("ESP: 0x%x | EBP: 0x%x | Used: %d bytes\n\n", 
           current_esp, current_ebp, stack_base - current_esp);

    printk("Stack frame size: %d bytes\n", current_ebp - current_esp);

    printk("\nLooking for return addresses...\n");
    for (uint32_t* ptr = (uint32_t*)current_esp; 
         ptr < (uint32_t*)stack_base && ptr < (uint32_t*)(current_esp + 64); 
         ptr++) {
        if (*ptr >= 0x00100000 && *ptr < 0x00200000) {
            printk("Possible return address at 0x%x: 0x%x\n", 
                   (uint32_t)ptr, *ptr);
        }
    }
    
    printk("\n=== Detailed Stack Contents (with ASCII) ===\n");
    printk("Addr       Hex Value     ASCII           Notes\n");
    printk("---------- ------------  --------------  ----------\n");
    
    uint8_t* byte_ptr = (uint8_t*)current_esp;
    uint32_t bytes_to_dump = 256;
    
    for (uint32_t offset = 0; offset < bytes_to_dump; offset += 16) {
        uint32_t addr = (uint32_t)(byte_ptr + offset);
        
        if (addr >= stack_base) break;
        printk("0x%08x  ", addr);
        
        // Print hex
        for (int i = 0; i < 16; i++) {
            if (offset + i < bytes_to_dump && addr + i < stack_base) {
                printk("%02x ", byte_ptr[offset + i]);
            } else {
                printk("   ");
            }
            if (i == 7) printk(" ");
        }
        
        printk(" ");
        
        // Print ASCII
        for (int i = 0; i < 16; i++) {
            if (offset + i < bytes_to_dump && addr + i < stack_base) {
                uint8_t c = byte_ptr[offset + i];
                if (c >= 32 && c <= 126) {
                    printk("%c", c);
                } else {
                    printk(".");
                }
            } else {
                printk(" ");
            }
        }
        
        // Add notes 
        printk("  ");
        if (addr == current_esp) printk("[ESP] ");
        if (addr == current_ebp) printk("[EBP] ");
        if (addr == current_ebp + 4) printk("[Ret Addr] ");
        
        // String check
        uint8_t* str_start = (uint8_t*)addr;
        int str_len = 0;
        while (str_len < 16 && str_start[str_len] >= 32 && 
               str_start[str_len] <= 126 && str_len < 64) {
            str_len++;
        }
        if (str_len >= 4 && str_start[str_len] == 0) {
            printk("\"%.*s\" ", str_len, str_start);
        }
        
        printk("\n");
    }
    
    printk("\n=== Word View (for stack frames) ===\n");
    printk("Addr       Value        Notes\n");
    printk("---------- -----------  --------------------\n");
    
    uint32_t* word_ptr = (uint32_t*)current_esp;
    for (int i = 0; i < 16 && (uint32_t)word_ptr < stack_base; i++) {
        uint32_t addr = (uint32_t)word_ptr;
        uint32_t value = *word_ptr;
        
        char ascii_repr[5];
        for (int j = 0; j < 4; j++) {
            uint8_t c = (value >> (j * 8)) & 0xFF;
            ascii_repr[j] = (c >= 32 && c <= 126) ? c : '.';
        }
        ascii_repr[4] = '\0';
        
        printk("0x%08x  0x%08x  ", addr, value);
        
        if (addr == current_esp) {
            printk("[ESP] ");
        } else if (addr == current_ebp) {
            printk("[EBP] ");
        } else if (value == current_ebp) {
            printk("[Saved EBP from 0x%x] ", addr - 4);
        } else if (value >= 0x00100000 && value < 0x00200000) {
            printk("[Code ~0x%x] ", value);
        }
        
        printk("'%s'\n", ascii_repr);
        
        word_ptr++;
    }
}

static void find_strings_on_stack(uint32_t start, uint32_t end) {
    printk("\n=== Searching for strings on stack ===\n");
    
    uint8_t* ptr = (uint8_t*)start;
    int in_string = 0;
    int str_len = 0;
    uint32_t str_start = 0;
    
    while ((uint32_t)ptr < end) {
        uint8_t c = *ptr;
        
        if (c >= 32 && c <= 126) {
            if (!in_string) {
                in_string = 1;
                str_start = (uint32_t)ptr;
                str_len = 1;
            } else {
                str_len++;
            }
        } else if (c == 0 && in_string && str_len >= 4) {
            printk("0x%08x: \"", str_start);
            for (int i = 0; i < str_len; i++) {
                printk("%c", *((char*)(str_start + i)));
            }
            printk("\" (len=%d)\n", str_len);
            in_string = 0;
        } else {
            in_string = 0;
        }
        ptr++;
    }
}

static void command_test_stack() {
    char str1[] = "Hello Kernel Stack!";
    char str2[] = "Test String 123";
    int magic1 = 0xDEADBEEF;
    int magic2 = 0xCAFEBABE;
    char small[15];
    kfs_strcpy(small, "Small Array!");
    
    printk("Testing stack with recognizable patterns...\n");
    printk("str1 @ ~0x%x: \"%s\"\n", (uint32_t)str1, str1);
    printk("str2 @ ~0x%x: \"%s\"\n", (uint32_t)str2, str2);
    printk("small @ ~0x%x: \"%s\"\n", (uint32_t)small, small);
    
    command_stackdump();
    
    find_strings_on_stack(get_esp(), 0x90000);
    (void)magic1;
    (void)magic2;
}

static void	command_help(void)
{
	printk("Available commands:\n");
	printk("  help              - Show this help message\n");
    printk("  stackdump         - Prints the stack\n");
    printk("  test-stack        - Tests the stack\n");
	printk("  reboot            - Reboot the system\n");
	printk("  halt              - Halt the system\n");
	printk("  clear             - Clear the screen\n");
}

static void	command_clear(void)
{
	for (uint16_t y = 0; y < BUFFER_HEIGHT; y++)
		for (uint16_t x = 0; x < VGA_WIDTH; x++)
			current_tty->history_buffer[y][x] = (selected_color << 8);
	current_tty->cursor_row = 0;
	current_tty->cursor_col = 0;
	current_tty->buffer_lines = 1;
	current_tty->viewport_top = 0;
	update_display();
}

void	shell_loop(void)
{
	if (line_ready)
	{
		if (kfs_strcmp(command_buffer, "reboot") == 0)
			command_reboot();
		else if (kfs_strcmp(command_buffer, "test-stack") == 0)
			command_test_stack();
		else if (kfs_strcmp(command_buffer, "stackdump") == 0)
			command_stackdump();
		else if (kfs_strcmp(command_buffer, "halt") == 0)
			command_halt();
		else if (kfs_strcmp(command_buffer, "help") == 0)
			command_help();
		else if (kfs_strcmp(command_buffer, "clear") == 0)
			command_clear();
		else if (command_length > 0)
			printk("%s: command not found\n", command_buffer);
		command_length = 0;
		cursor_pos = 0;
		kfs_memset(command_buffer, 0, MAX_COMMAND_LENGTH);
		line_ready = 0;
		prompt_row = current_tty->cursor_row;
		prompt_col = current_tty->cursor_col;
		printk(PS1);
	}
}
