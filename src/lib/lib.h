#ifndef KFS_LIB_H
# define KFS_LIB_H

# include <stdarg.h>
# include <stddef.h>
# include <stdint.h>
# define FALSE 0
# define TRUE 1


int		kfs_printf(const char *format, ...);

int		kfs_strcmp(const char *s1, const char *s2);
size_t	kfs_strlen(const char *s);
char	*kfs_strcpy(char *dest, const char *src);
char	*kfs_strncpy(char *dest, const char *src, size_t n);
char	*kfs_strcat(char *dest, const char *src);
char	*kfs_strchr(const char *s, int c);

void	*kfs_memcpy(void *dest, const void *src, size_t n);
void	*kfs_memset(void *s, int c, size_t n);
void	*kfs_memmove(void *dest, const void *src, size_t n);
int		kfs_memcmp(const void *s1, const void *s2, size_t n);

int		kfs_isdigit(int c);
int		kfs_isalpha(int c);
int		kfs_isspace(int c);
int		kfs_toupper(int c);
int		kfs_tolower(int c);

void	kfs_sleep(uint32_t ms);

#endif
