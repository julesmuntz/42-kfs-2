#ifndef KFS_MOUSE_H
# define KFS_MOUSE_H

# include "../lib/lib.h"

// Mouse ports and commands
# define PS2_DATA_PORT 0x60
# define PS2_STATUS_PORT 0x64
# define PS2_COMMAND_PORT 0x64

# define PS2_ACK 0xFA
# define PS2_MOUSE_ENABLE 0xA8
# define PS2_MOUSE_WRITE 0xD4
# define MOUSE_SET_DEFAULTS 0xF6
# define MOUSE_ENABLE_DATA 0xF4
# define PS2_DISABLE_PORT2 0xA7
# define PS2_ENABLE_PORT2 0xA8
# define PS2_READ_CONFIG 0x20
# define PS2_WRITE_CONFIG 0x60

// Mouse packet bits
# define MOUSE_LEFT_BUTTON 0x01
# define MOUSE_RIGHT_BUTTON 0x02
# define MOUSE_MIDDLE_BUTTON 0x04
# define MOUSE_ALWAYS_ONE 0x08
# define MOUSE_X_SIGN 0x10
# define MOUSE_Y_SIGN 0x20
# define MOUSE_X_OVERFLOW 0x40
# define MOUSE_Y_OVERFLOW 0x80

// Mouse commands
# define MOUSE_SET_SAMPLE_RATE 0xF3
# define MOUSE_GET_ID 0xF2
# define MOUSE_ENABLE_SCROLL 0xF3

void		init_mouse(void);
void		mouse_interrupt_handler(void);
extern void	scroll_up(void);
extern void	scroll_down(void);

#endif