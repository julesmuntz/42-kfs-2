#include "kernel.h"

s_tty    tty_array[10];
s_tty    *current_tty;
char     scancode_to_ascii[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
   '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/', 0,
    '*', 0,  ' ', 0,
};
uint8_t  colors_map[10] = {
    0x07, 0x1F, 0x1E, 0x02, 0x05, 0x0C, 0x0E, 0x0F, 0xF4, 0x09
};
uint8_t  selected_color;
uint8_t  display_deferred = 0;

void    PIC_remap() {
	outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);  // starts the initialization sequence (in cascade mode)
	io_wait();
	outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
	io_wait();
	outb(PIC1_DATA, PIC1_OFFSET);                 // ICW2: Master PIC vector offset
	io_wait();
	outb(PIC2_DATA, PIC2_OFFSET);                 // ICW2: Slave PIC vector offset
	io_wait();
	outb(PIC1_DATA, 4);                       // ICW3: tell Master PIC that there is a slave PIC at IRQ2 (0000 0100)
	io_wait();
	outb(PIC2_DATA, 2);                       // ICW3: tell Slave PIC its cascade identity (0000 0010)
	io_wait();
	
	outb(PIC1_DATA, ICW4_8086);               // ICW4: have the PICs use 8086 mode (and not 8080 mode)
	io_wait();
	outb(PIC2_DATA, ICW4_8086);
	io_wait();

	// Unmask both PICs.
	outb(PIC1_DATA, 0xFF);
	outb(PIC2_DATA, 0xFF);
}

void    PIC_sendEOI(uint8_t irq) {
    if (irq >= 8)
        outb(PIC2_COMMAND, PIC_EOI);
    outb(PIC1_COMMAND, PIC_EOI);
}

static void color_screen() {
    for (uint16_t y = 0; y < VGA_HEIGHT; y++) {
        for (uint16_t x = 0; x < VGA_WIDTH; x++) {
            current_tty->video_buffer[y][x] = (selected_color << 8); 
        }
    }
    kfs_memmove((void*)VIDEO_MEMORY, current_tty->video_buffer, sizeof(current_tty->video_buffer));
}

void update_display(void)
{
	int			buffer_row;
	uint16_t	char_at_cursor;
	uint8_t		character;
	uint8_t		attr;
	uint8_t		new_attr;

	if (display_deferred)
		return;

	for (int row = 0; row < VGA_HEIGHT; row++)
	{
		buffer_row = current_tty->viewport_top + row;
		if (buffer_row < current_tty->buffer_lines)
		{
			kfs_memcpy((void *)&VIDEO_MEMORY[row * VGA_WIDTH],
				current_tty->history_buffer[buffer_row], sizeof(uint16_t)
				* VGA_WIDTH);
			if (buffer_row == current_tty->cursor_row
				&& current_tty->cursor_col <= VGA_WIDTH)
			{
				char_at_cursor = VIDEO_MEMORY[row * VGA_WIDTH
					+ current_tty->cursor_col];
				character = char_at_cursor & 0xFF;
				attr = (char_at_cursor >> 8) & 0xFF;
				if (character == 0)
				{
					attr = selected_color;
					character = ' ';
				}
				new_attr = ((attr & 0x0F) << 4) | ((attr & 0xF0) >> 4);
				VIDEO_MEMORY[row * VGA_WIDTH
					+ current_tty->cursor_col] = (new_attr << 8) | character;
			}
		}
		else
		{
			// Clear rows beyond buffer content to remove visual remnants
			for (int col = 0; col < VGA_WIDTH; col++)
				VIDEO_MEMORY[row * VGA_WIDTH + col] = (selected_color << 8);
		}
	}
}

static void switch_tty(uint8_t selected_tty) {
    if (selected_tty > 9)
        return;
    uint16_t bytes = sizeof(current_tty->video_buffer);
    kfs_memmove(current_tty->video_buffer, (const void*)VIDEO_MEMORY, bytes);
    current_tty = &tty_array[selected_tty];
    selected_color = colors_map[selected_tty];
    color_screen();
    kfs_memmove((void*)VIDEO_MEMORY, current_tty->video_buffer, bytes);
    if (!current_tty->shell_initialized) {
        shell_init();
        current_tty->shell_initialized = 1;
    }
    update_display();
}

static void shift_lines(void)
{
	kfs_memmove(current_tty->history_buffer[0], current_tty->history_buffer[1], sizeof(uint16_t) * VGA_WIDTH
		* (BUFFER_HEIGHT - 1));
	current_tty->cursor_row = BUFFER_HEIGHT - 1;
	current_tty->buffer_lines = BUFFER_HEIGHT;
	current_tty->viewport_top = current_tty->buffer_lines - VGA_HEIGHT;
    for (int i = 0; i < VGA_WIDTH; i++)
        current_tty->history_buffer[current_tty->cursor_row][i] = (selected_color << 8);

}

uint16_t	find_last_char_in_line(uint16_t row)
{
	for (int col = VGA_WIDTH - 1; col >= 0; col--)
		if ((current_tty->history_buffer[row][col] & 0xFF) != 0)
			return (col);
	return (0);
}

int kfs_write(char c)
{
	if (c == '\b')
	{
		if (current_tty->cursor_col > 0)
		{
			current_tty->cursor_col--;
			current_tty->history_buffer[current_tty->cursor_row][current_tty->cursor_col] = (selected_color << 8);
		}
		else if (current_tty->cursor_row > 0)
		{
			current_tty->cursor_row--;
			current_tty->cursor_col = find_last_char_in_line(current_tty->cursor_row);
			current_tty->history_buffer[current_tty->cursor_row][current_tty->cursor_col] = (selected_color << 8);
		}
		update_display();
		return (1);
	}
	if (current_tty->cursor_row >= BUFFER_HEIGHT)
		shift_lines();
	if (c == '\n')
	{
		current_tty->cursor_row++;
		current_tty->cursor_col = 0;
		if (current_tty->cursor_row < BUFFER_HEIGHT) {
			for (int i = 0; i < VGA_WIDTH; i++)
				current_tty->history_buffer[current_tty->cursor_row][i] = (selected_color << 8);
		}
		else
			shift_lines();
	}
	else
	{
		// Write character at current position
		current_tty->history_buffer[current_tty->cursor_row][current_tty->cursor_col] = (selected_color << 8) | c;
		current_tty->cursor_col++;
		
		// Immediately wrap if we hit the end of the line
		if (current_tty->cursor_col >= VGA_WIDTH)
		{
			current_tty->cursor_row++;
			current_tty->cursor_col = 0;
			if (current_tty->cursor_row >= BUFFER_HEIGHT)
				shift_lines();
			// Only clear the line if it's a NEW line (no content yet)
			else if (current_tty->cursor_row >= current_tty->buffer_lines) {
				for (int i = 0; i < VGA_WIDTH; i++)
					current_tty->history_buffer[current_tty->cursor_row][i] = (selected_color << 8);
			}
		}
	}
	if (current_tty->buffer_lines <= current_tty->cursor_row)
		current_tty->buffer_lines = current_tty->cursor_row + 1;
	if (current_tty->buffer_lines > VGA_HEIGHT
			&& current_tty->viewport_top <= current_tty->buffer_lines - VGA_HEIGHT - 1)
		current_tty->viewport_top = current_tty->buffer_lines - VGA_HEIGHT;
	update_display();
	return (1);
}


void    keyboard_interrupt_handler(void) {
    uint8_t         scancode = inb(0x60);
    static uint8_t   ctrl_key_pressed = FALSE;
	char			c;
	uint16_t		last_char;

	if (scancode & 0x80)
	{
		if (scancode == 0x9D)
			ctrl_key_pressed = FALSE;
		else if (ctrl_key_pressed == TRUE)
			switch_tty(scancode - 0x82);
	}
	if (scancode == 0x4B)
	{
		// Left arrow - check if we're at prompt boundary
		if (shell_cursor_at_prompt_start()) {
			// Already at prompt start, don't move
		}
		else if (current_tty->cursor_col > shell_get_min_col()) {
			// Can move left within the line
			current_tty->cursor_col--;
			shell_move_cursor(-1);  // Sync shell cursor
		}
		else if (current_tty->cursor_col == 0 && current_tty->cursor_row > prompt_row) {
			// At start of wrapped line, move to last char of previous line (col 79 if full)
			current_tty->cursor_row--;
			current_tty->cursor_col = VGA_WIDTH - 1;  // Position at last column
			shell_move_cursor(-1);  // Sync shell cursor
		}
		update_display();
	}
	else if (scancode == 0x4D)
	{
		// Right arrow
		last_char = find_last_char_in_line(current_tty->cursor_row);
		int has_char_at_last = (current_tty->history_buffer[current_tty->cursor_row][last_char] & 0xFF) != 0;
		int line_is_full = (current_tty->history_buffer[current_tty->cursor_row][VGA_WIDTH - 1] & 0xFF) != 0;
		
		if (current_tty->cursor_col < last_char) {
			// Not at end of content, just move right
			current_tty->cursor_col++;
			shell_move_cursor(+1);  // Sync shell cursor
		}
		else if (current_tty->cursor_col == last_char && has_char_at_last) {
			// At last char position with content
			if (line_is_full) {
				// Line is full - wrap to next line (create if needed)
				current_tty->cursor_row++;
				current_tty->cursor_col = 0;
				shell_move_cursor(+1);  // Sync shell cursor
				// Create new line if needed
				if (current_tty->cursor_row >= current_tty->buffer_lines) {
					current_tty->buffer_lines = current_tty->cursor_row + 1;
					for (int i = 0; i < VGA_WIDTH; i++)
						current_tty->history_buffer[current_tty->cursor_row][i] = (selected_color << 8);
				}
			}
			else {
				// Line not full, allow moving one position past last char
				current_tty->cursor_col++;
				shell_move_cursor(+1);  // Sync shell cursor
			}
		}
		update_display();
	}
	else if (scancode == 0x53)
	{
		// Delete key - delete character at cursor
		shell_handle_delete();
	}
	else if (scancode < 128)
	{
		c = scancode_to_ascii[scancode];
		if (scancode == 0x1D)
		{
			ctrl_key_pressed = TRUE;
		}
		else if (ctrl_key_pressed == FALSE && c)
			shell_input_char(c);
	}
	PIC_sendEOI(1);
}


void    scroll_up(void) {
    if (current_tty->viewport_top > 0) {
        current_tty->viewport_top--;
        update_display();
    }
}

void    scroll_down(void) {
    uint16_t max_viewport = (current_tty->buffer_lines > VGA_HEIGHT) ? current_tty->buffer_lines - VGA_HEIGHT : 0;
    if (current_tty->viewport_top < max_viewport) {
        current_tty->viewport_top++;
        update_display();
    }
}

void    init_tty() {
    for (int y = 0; y < 10; y++) {
        uint8_t color = colors_map[y];
        s_tty   *temp_tty = &tty_array[y];
		temp_tty->cursor_row = 0;
		temp_tty->cursor_col = 0;
		temp_tty->buffer_lines = 1;
		temp_tty->viewport_top = 0;
		temp_tty->shell_initialized = 0;
        for (int i = 0; i < VGA_WIDTH; i++) {
            temp_tty->history_buffer[0][i] = (color << 8);
        }
    }
}

void    main () {
    current_tty = &tty_array[0];
    selected_color = colors_map[0];
    init_tty();
    color_screen();
	outb(0x3D4, 0x0A); // Select low cursor shape register
	outb(0x3D5, 0x20); // Bits 6-7 unused, bit 5 disables the cursor, bits 0-4 control the cursor shape
	PIC_remap();
    init_mouse();
    outb(PIC1_DATA, 0xF9);  // 1111 1001 - Enable IRQ1 and IRQ2
    outb(PIC2_DATA, 0xEF);  // 1110 1111 - Enable IRQ12
    __asm__ __volatile__("sti");
	update_display();
//    printk("Hello World!\n");
//    printk("This is a format test: %d!\n", 42);
    shell_init();
    current_tty->shell_initialized = 1;
    while (1) {
        shell_loop();
    }
}
