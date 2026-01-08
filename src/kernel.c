#include "kernel.h"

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

static void update_display(void)
{
	int			buffer_row;
	uint16_t	char_at_cursor;
	uint8_t		character;
	uint8_t		attr;
	uint8_t		new_attr;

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

int kfs_write(char c)
{
	if (current_tty->cursor_row >= BUFFER_HEIGHT)
		shift_lines();
	if (c == '\n' || current_tty->cursor_col >= VGA_WIDTH)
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
	if (current_tty->buffer_lines <= current_tty->cursor_row)
		current_tty->buffer_lines = current_tty->cursor_row + 1;
	if (c != '\n')
		current_tty->history_buffer[current_tty->cursor_row][current_tty->cursor_col++] = (selected_color << 8) | c;
	if (current_tty->buffer_lines > VGA_HEIGHT
			&& current_tty->viewport_top <= current_tty->buffer_lines - VGA_HEIGHT - 1)
		current_tty->viewport_top = current_tty->buffer_lines - VGA_HEIGHT;
	update_display();
	return (1);
}

static uint16_t	find_last_char_in_line(uint16_t row)
{
	for (int col = VGA_WIDTH - 1; col >= 0; col--)
		if ((current_tty->history_buffer[row][col] & 0xFF) != 0)
			return (col);
	return (0);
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
        if (current_tty->cursor_col > 0)
            current_tty->cursor_col--;
        else if (current_tty->cursor_col == 0
            && current_tty->cursor_row > 0)
        {
            current_tty->cursor_row--;
            current_tty->cursor_col = find_last_char_in_line(current_tty->cursor_row);
        }
		update_display();
	}
	else if (scancode == 0x4D)
	{
		last_char = find_last_char_in_line(current_tty->cursor_row);
		if (current_tty->cursor_col == last_char
			&& current_tty->history_buffer[current_tty->cursor_row][current_tty->cursor_col] != 0)
			current_tty->cursor_col++;
		if (current_tty->cursor_col < last_char
			&& current_tty->cursor_row < current_tty->buffer_lines)
			current_tty->cursor_col++;
		else if (current_tty->cursor_col >= last_char
			&& current_tty->cursor_row < current_tty->buffer_lines - 1)
		{
			current_tty->cursor_col = 0;
			current_tty->cursor_row++;
		}
		update_display();
	}
	else if (scancode < 128)
	{
		c = scancode_to_ascii[scancode];
		if (scancode == 0x1D)
		{
			ctrl_key_pressed = TRUE;
		}
		else if (ctrl_key_pressed == FALSE && c)
			kfs_write(c);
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
    while (1) {
    }
}
