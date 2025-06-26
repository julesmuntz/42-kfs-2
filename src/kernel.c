#include "lib/lib.h"
#include "mouse/mouse.h"

//PIC definition
#define PIC1		    0x20		/* IO base address for master PIC */
#define PIC2		    0xA0		/* IO base address for slave PIC */
#define PIC1_COMMAND	PIC1
#define PIC1_DATA	    (PIC1+1)
#define PIC2_COMMAND	PIC2
#define PIC2_DATA	    (PIC2+1)

//Remapping PIC
#define ICW1_ICW4	    0x01		/* Indicates that ICW4 will be present */
#define ICW1_SINGLE	    0x02		/* Single (cascade) mode */
#define ICW1_INTERVAL4	0x04		/* Call address interval 4 (8) */
#define ICW1_LEVEL	    0x08		/* Level triggered (edge) mode */
#define ICW1_INIT	    0x10		/* Initialization - required! */

#define ICW4_8086	    0x01		/* 8086/88 (MCS-80/85) mode */
#define ICW4_AUTO	    0x02		/* Auto (normal) EOI */
#define ICW4_BUF_SLAVE	0x08		/* Buffered mode/slave */
#define ICW4_BUF_MASTER	0x0C		/* Buffered mode/master */
#define ICW4_SFNM	    0x10	

#define PIC1_OFFSET 0x20
#define PIC2_OFFSET 0x28

#define PIC_EOI 0x20

void    outb(uint16_t port, uint8_t value);
uint8_t inb(uint16_t port);

static inline void io_wait(void) {
    outb(0x80, 0);
}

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

#define VIDEO_MEMORY ((volatile uint16_t*) 0xB8000)
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define BUFFER_HEIGHT 200  // Support up to 200 lines in buffer
#define DEFAULT_ATTR 0x07 // White text

static uint16_t cursor_row = 0;
static uint16_t cursor_col = 0;
static uint16_t buffer_lines = 0;
static uint16_t viewport_top = 0;
static uint16_t text_buffer[BUFFER_HEIGHT][VGA_WIDTH];

static void	update_display(void)
{
	for (int row = 0; row < VGA_HEIGHT; row++)
	{
		int buffer_row = viewport_top + row;
		if (buffer_row < buffer_lines)
			kfs_memcpy((void *)&VIDEO_MEMORY[row * VGA_WIDTH],
				text_buffer[buffer_row], sizeof(uint16_t) * VGA_WIDTH);
	}
}

static void	shift_lines(void)
{
	kfs_memmove(text_buffer[0], text_buffer[1], sizeof(uint16_t) * VGA_WIDTH
		* (BUFFER_HEIGHT - 1));
	cursor_row = BUFFER_HEIGHT - 1;
	buffer_lines = BUFFER_HEIGHT;
	viewport_top = buffer_lines - VGA_HEIGHT;
	kfs_memset(text_buffer[cursor_row], 0, sizeof(uint16_t) * VGA_WIDTH);
}

int	kfs_write(char c)
{
	if (cursor_row >= BUFFER_HEIGHT)
		shift_lines();
	if (c == '\n' || cursor_col >= VGA_WIDTH)
	{
		cursor_row++;
		cursor_col = 0;
		if (cursor_row < BUFFER_HEIGHT)
			kfs_memset(text_buffer[cursor_row], 0, sizeof(uint16_t) * VGA_WIDTH);
		else
			shift_lines();
	}
	if (buffer_lines <= cursor_row)
		buffer_lines = cursor_row + 1;
	if (c != '\n')
		text_buffer[cursor_row][cursor_col++] = (DEFAULT_ATTR << 8) | c;
	if (buffer_lines > VGA_HEIGHT
			&& viewport_top <= buffer_lines - VGA_HEIGHT - 1)
		viewport_top = buffer_lines - VGA_HEIGHT;
	update_display();
	return (1);
}

static char scancode_to_ascii[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b', // 0x00 - 0x0F
   '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',     // 0x10 - 0x1C
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',         // 0x1D - 0x29
    0,  '\\','z','x','c','v','b','n','m',',','.','/', 0,          // 0x2A - 0x36
    '*', 0,  ' ', 0,                                              // 0x37 - 0x3A
    // Fill the rest with 0 or appropriate key codes as needed
};

void    interrupt_handler(void) {
    uint8_t scancode = inb(0x60);  // Read keyboard scan code
    char c = scancode_to_ascii[scancode];
    if (c)
        kfs_write(c);
    PIC_sendEOI(1);
}

void default_interrupt_handler(void) {
    kfs_write('!');
    PIC_sendEOI(0);  // Acknowledge interrupt (but we don't know which one)
}

void scroll_up(void) {
    if (viewport_top > 0) {
        viewport_top--;
        update_display();
    }
}

void scroll_down(void) {
    uint16_t max_viewport = (buffer_lines > VGA_HEIGHT) ? buffer_lines - VGA_HEIGHT : 0;
    if (viewport_top < max_viewport) {
        viewport_top++;
        update_display();
    }
}

void main () {
    PIC_remap();
    init_mouse();
    
    // Unmask IRQ1 (keyboard) and IRQ12 (mouse) and IRQ2 (cascade)
    // IRQ2 must be enabled for IRQ12 to work
    outb(PIC1_DATA, 0xF9);  // 1111 1001 - Enable IRQ1 and IRQ2
    outb(PIC2_DATA, 0xEF);  // 1110 1111 - Enable IRQ12

    // Small delay before enabling interrupts
    for (volatile int i = 0; i < 100000; i++);
    __asm__ __volatile__("sti"); // <---- ENABLE interrupts
    while (1) {
        asm volatile("hlt");  // Wait for interrupt
    }
}
