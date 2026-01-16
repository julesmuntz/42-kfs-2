#include "../kernel.h"
#include "shell.h"

extern int		kfs_write(char c);

#define PS1 "$ "
#define PS1_LEN 2

static char		command_buffer[MAX_COMMAND_LENGTH];
static int		command_length = 0; // Total length of command
static int		cursor_pos = 0;     // Cursor position within command buffer
static int		line_ready = 0;

// Track prompt start position
uint16_t		prompt_row = 0;
static uint16_t	prompt_col = 0;

// Helper: redraw command from current cursor position to end
static void	redraw_from_cursor(void)
{
	uint16_t	saved_row;
	uint16_t	saved_col;

	// Save current cursor position
	saved_row = current_tty->cursor_row;
	saved_col = current_tty->cursor_col;
	display_deferred = 1; // Defer display updates during batch write
	// Write from cursor_pos to end of command
	for (int i = cursor_pos; i < command_length; i++)
	{
		kfs_write(command_buffer[i]);
	}
	// Clear the position after the last character (in case of deletion)
	current_tty->history_buffer[current_tty->cursor_row][current_tty->cursor_col] = (selected_color << 8);
	// Restore cursor position
	current_tty->cursor_row = saved_row;
	current_tty->cursor_col = saved_col;
	display_deferred = 0; // Resume display updates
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

// Check if current cursor position is at or before prompt end
int	shell_cursor_at_prompt_start(void)
{
	if (current_tty->cursor_row < prompt_row)
		return (1);
	if (current_tty->cursor_row == prompt_row
		&& current_tty->cursor_col <= prompt_col + PS1_LEN)
		return (1);
	return (0);
}

// Get minimum column for current row (PS1_LEN on prompt row, 0 on others)
uint16_t	shell_get_min_col(void)
{
	if (current_tty->cursor_row == prompt_row)
		return (prompt_col + PS1_LEN);
	return (0);
}

// Move cursor within command buffer (-1 = left, +1 = right)
void	shell_move_cursor(int direction)
{
	if (direction < 0)
	{
		// Move left
		if (cursor_pos > 0)
			cursor_pos--;
	}
	else if (direction > 0)
	{
		// Move right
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
		// Move cursor to end of command before submitting
		while (cursor_pos < command_length)
		{
			cursor_pos++;
			// Move display cursor right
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
		// Backspace - delete character BEFORE cursor
		if (cursor_pos > 0)
		{
			// Shift all characters after cursor_pos one position left in buffer
			for (int i = cursor_pos - 1; i < command_length - 1; i++)
				command_buffer[i] = command_buffer[i + 1];
			command_buffer[command_length - 1] = '\0';
			command_length--;
			cursor_pos--;
			// Move display cursor back
			if (current_tty->cursor_col > shell_get_min_col())
				current_tty->cursor_col--;
			else if (current_tty->cursor_row > prompt_row)
			{
				current_tty->cursor_row--;
				current_tty->cursor_col = VGA_WIDTH - 1;
			}
			// Redraw from new cursor position
			redraw_from_cursor();
		}
	}
	else if (command_length < MAX_COMMAND_LENGTH - 1)
	{
		if (c >= 32 && c <= 126)
		{
			if (cursor_pos == command_length)
			{
				// Appending at end - simple case
				command_buffer[command_length++] = c;
				cursor_pos++;
				kfs_write(c);
			}
			else
			{
				// Inserting in middle - shift characters right
				for (int i = command_length; i > cursor_pos; i--)
					command_buffer[i] = command_buffer[i - 1];
				command_buffer[cursor_pos] = c;
				command_length++;
				// Write the character and advance cursor
				kfs_write(c);
				cursor_pos++;
				// Redraw rest of the line
				redraw_from_cursor();
			}
		}
	}
}

// Handle Delete key - delete character AT cursor position
void	shell_handle_delete(void)
{
	if (line_ready)
		return ;
	if (cursor_pos < command_length)
	{
		// Shift all characters after cursor_pos one position left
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
	// Use the keyboard controller to pulse the CPU's RESET pin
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

static void	command_help(void)
{
	printk("Available commands:\n");
	printk("  help   - Show this help message\n");
	printk("  reboot - Reboot the system\n");
	printk("  halt   - Halt the system\n");
	printk("  clear  - Clear the screen\n");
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

// Shell task that polls for input
void	shell_loop(void)
{
	if (line_ready)
	{
		if (kfs_strcmp(command_buffer, "reboot") == 0)
			command_reboot();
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
