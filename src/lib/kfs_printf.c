#include "lib.h"

extern int	kfs_write(char c);


//For kfs-2 and onwards :)

//static void	print_num(unsigned int num, int base)
//{
//	static const char	digits[] = "0123456789abcdef";
//	char				buf[32];
//	int					i;
//
//	i = 0;
//	if (num == 0)
//	{
//		kfs_write('0');
//		return ;
//	}
//	while (num != 0)
//	{
//		buf[i++] = digits[num % base];
//		num /= base;
//	}
//	while (--i >= 0)
//		kfs_write(buf[i]);
//}
//
//static void	print_int(int num)
//{
//	if (num < 0)
//	{
//		kfs_write('-');
//		print_num(-num, 10);
//	}
//	else
//	{
//		print_num(num, 10);
//	}
//}

//int	kfs_printf(const char *format, ...)
//{
//	va_list		args;
//	int			chars_written;
//	const char	*str = va_arg(args, const char *);
//
//	va_start(args, format);
//	chars_written = 0;
//	while (*format)
//	{
//		if (*format != '%')
//		{
//			kfs_write(*format);
//			chars_written++;
//		}
//		else
//		{
//			format++;
//			switch (*format)
//			{
//			case 'd':
//			case 'i':
//				print_int(va_arg(args, int));
//				break ;
//			case 'u':
//				print_num(va_arg(args, unsigned int), 10);
//				break ;
//			case 'x':
//				print_num(va_arg(args, unsigned int), 16);
//				break ;
//			case 'c':
//				kfs_write((char)va_arg(args, int));
//				break ;
//			case 's':
//			{
//				while (*str)
//				{
//					kfs_write(*str++);
//					chars_written++;
//				}
//				break ;
//			}
//			case '%':
//				kfs_write('%');
//				break ;
//			default:
//				kfs_write('%');
//				kfs_write(*format);
//				chars_written += 2;
//				break ;
//			}
//		}
//		format++;
//	}
//	va_end(args);
//	return (chars_written);
//}
