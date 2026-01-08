#ifndef KFS_LIB_H
# define KFS_LIB_H

# define FALSE 0
# define TRUE 1
# define NULL ((void*)0)

typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;
typedef signed long long int64_t;

typedef unsigned int size_t;
typedef unsigned int uint32_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned long long uint64_t;


typedef __builtin_va_list va_list;

#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type)   __builtin_va_arg(ap, type)
#define va_end(ap)         __builtin_va_end(ap)
#define va_copy(dest, src) __builtin_va_copy(dest, src)

int		printk(const char *format, ...);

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
