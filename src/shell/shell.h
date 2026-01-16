#ifndef SHELL_H
# define SHELL_H

# include "../lib/lib.h"

# define MAX_COMMAND_LENGTH 16384

extern uint16_t	prompt_row;

void			shell_init(void);
void			shell_loop(void);
void			shell_input_char(char c);
void			shell_handle_delete(void);
void			shell_move_cursor(int direction);
int				shell_cursor_at_prompt_start(void);
uint16_t		shell_get_min_col(void);

#endif
