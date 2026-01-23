#ifndef KERNEL_H
# define KERNEL_H
# include "lib/lib.h"
# include "mouse/mouse.h"
# include "shell/shell.h"

//PIC definition
# define PIC1		        0x20		/* IO base address for master PIC */
# define PIC2		        0xA0		/* IO base address for slave PIC */
# define PIC1_COMMAND	    PIC1
# define PIC1_DATA	        (PIC1+1)
# define PIC2_COMMAND	    PIC2
# define PIC2_DATA	        (PIC2+1)
 
//Remapping PIC
# define ICW1_ICW4	        0x01		/* Indicates that ICW4 will be present */
# define ICW1_SINGLE	    0x02		/* Single (cascade) mode */
# define ICW1_INTERVAL4	    0x04		/* Call address interval 4 (8) */
# define ICW1_LEVEL	        0x08		/* Level triggered (edge) mode */
# define ICW1_INIT	        0x10		/* Initialization - required! */
 
# define ICW4_8086	        0x01		/* 8086/88 (MCS-80/85) mode */
# define ICW4_AUTO	        0x02		/* Auto (normal) EOI */
# define ICW4_BUF_SLAVE	    0x08		/* Buffered mode/slave */
# define ICW4_BUF_MASTER	0x0C		/* Buffered mode/master */
# define ICW4_SFNM	        0x10	
 
# define PIC1_OFFSET        0x20
# define PIC2_OFFSET        0x28
 
# define PIC_EOI            0x20

//GDT
#define KERNEL_CODE_SEG     0x08
#define KERNEL_DATA_SEG     0x10
#define KERNEL_STACK_SEG    0x18
#define USER_CODE_SEG       0x20
#define USER_DATA_SEG       0x28
#define USER_STACK_SEG      0x30

void            outb(uint16_t port, uint8_t value);
uint8_t         inb(uint16_t port);
uint32_t        get_esp(void);
uint32_t        get_ebp(void);

static inline void io_wait(void) {
    outb(0x80, 0);
}

//VGA Text mode
# define VIDEO_MEMORY ((volatile uint16_t*) 0xB8000)
# define VGA_WIDTH 80
# define VGA_HEIGHT 25
# define BUFFER_HEIGHT 200  // Support up to 200 lines in buffer

typedef struct t_tty {
    uint16_t video_buffer[25][80];
    uint16_t history_buffer[BUFFER_HEIGHT][VGA_WIDTH];
    uint16_t cursor_row;
    uint16_t cursor_col;
    uint16_t buffer_lines;
    uint16_t viewport_top;
    uint8_t  shell_initialized;
} s_tty;

extern s_tty    tty_array[10];
extern s_tty    *current_tty;
extern char     scancode_to_ascii[128];
extern uint8_t  colors_map[10];
extern uint8_t  selected_color;
extern uint8_t  display_deferred;

void    update_display(void);
int     kfs_write(char c);
uint16_t find_last_char_in_line(uint16_t row);

#endif

