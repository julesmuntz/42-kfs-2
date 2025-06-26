#include "mouse.h"

extern void			outb(uint16_t port, uint8_t value);
extern uint8_t		inb(uint16_t port);
extern void			PIC_sendEOI(uint8_t irq);
extern void			scroll_up(void);
extern void			scroll_down(void);

static inline void	io_wait(void)
{
	outb(0x80, 0);
}

// Send a command to the mouse and wait for acknowledgment
static int	mouse_write(uint8_t data)
{
	for (int retry = 0; retry < 3; retry++)
	{
		// Wait for input buffer to be empty
		for (int i = 0; i < 100000 && (inb(PS2_STATUS_PORT) & 0x02); i++)
			io_wait();
		outb(PS2_COMMAND_PORT, PS2_MOUSE_WRITE);
		outb(PS2_DATA_PORT, data);
		// Wait for response
		for (int i = 0; i < 100000 && !(inb(PS2_STATUS_PORT) & 0x01); i++)
			io_wait();
		if (inb(PS2_DATA_PORT) == PS2_ACK)
			return (1);
	}
	return (0);
}

static int			has_scroll_wheel = 0;

// Initialize the PS/2 mouse
void	init_mouse(void)
{
	uint8_t	status;

	// Disable ports and flush buffer
	outb(PS2_COMMAND_PORT, PS2_DISABLE_PORT2);
	outb(PS2_COMMAND_PORT, 0xAD);
	inb(PS2_DATA_PORT);
	// Configure PS/2 controller
	outb(PS2_COMMAND_PORT, PS2_READ_CONFIG);
	status = inb(PS2_DATA_PORT);
	status |= 0x02 | 0x20; // Enable IRQ12 and mouse clock
	outb(PS2_COMMAND_PORT, PS2_WRITE_CONFIG);
	outb(PS2_DATA_PORT, status);
	// Enable ports
	outb(PS2_COMMAND_PORT, 0xAE);
	outb(PS2_COMMAND_PORT, PS2_ENABLE_PORT2);
	// Initialize mouse
	if (!mouse_write(MOUSE_SET_DEFAULTS))
		return ;
	// Try to enable scroll wheel
	mouse_write(MOUSE_SET_SAMPLE_RATE);
	mouse_write(200);
	mouse_write(MOUSE_SET_SAMPLE_RATE);
	mouse_write(100);
	mouse_write(MOUSE_SET_SAMPLE_RATE);
	mouse_write(80);
	mouse_write(MOUSE_GET_ID);
	has_scroll_wheel = (inb(PS2_DATA_PORT) == 3);
	mouse_write(MOUSE_ENABLE_DATA);
}

void	mouse_interrupt_handler(void)
{
	static uint8_t	cycle = 0;
	static uint8_t	packet[4];

	packet[cycle] = inb(PS2_DATA_PORT);
	if (cycle == 0 && !(packet[0] & MOUSE_ALWAYS_ONE))
	{
		PIC_sendEOI(12);
		return ;
	}
	if (++cycle == (has_scroll_wheel ? 4 : 3))
	{
		cycle = 0;
		if (has_scroll_wheel)
		{
			if ((int8_t)packet[3] < 0)
				scroll_up();
			else if ((int8_t)packet[3] > 0)
				scroll_down();
		}
	}
	PIC_sendEOI(12);
}
