#include "lib.h"

extern int	kfs_write(char c);

static void	print_num_padded(unsigned int num, int base, int width, char pad_char)
{
	static const char	digits[] = "0123456789abcdef";
	char				buf[32];
	int					i;
	int					len;
	
	i = 0;
	if (num == 0)
	{
		if (width > 0)
		{
			while (width-- > 1)
				kfs_write(pad_char);
		}
		kfs_write('0');
		return ;
	}
	while (num != 0)
	{
		buf[i++] = digits[num % base];
		num /= base;
	}
	len = i;
	if (width > len)
	{
		while (width-- > len)
			kfs_write(pad_char);
	}
	while (--i >= 0)
		kfs_write(buf[i]);
}

static void	print_num(unsigned int num, int base)
{
	print_num_padded(num, base, 0, '0');
}

static void	print_int_padded(int num, int width, char pad_char)
{
	if (num < 0)
	{
		kfs_write('-');
		if (width > 0) width--;
		print_num_padded(-num, 10, width, pad_char);
	}
	else
	{
		print_num_padded(num, 10, width, pad_char);
	}
}

static void	print_int(int num)
{
	print_int_padded(num, 0, '0');
}

static int	parse_width(const char **format)
{
	int width = 0;
	
	while (**format >= '0' && **format <= '9')
	{
		width = width * 10 + (**format - '0');
		(*format)++;
	}
	return width;
}

int	printk(const char *format, ...)
{
	va_list		args;
	int			chars_written;
	const char	*str;
	int			width;
	char		pad_char;
	
	va_start(args, format);
	chars_written = 0;
	while (*format)
	{
		if (*format != '%')
		{
			kfs_write(*format);
			chars_written++;
		}
		else
		{
			format++;
			pad_char = ' ';
			if (*format == '0')
			{
				pad_char = '0';
				format++;
			}
			width = 0;
			if (*format >= '1' && *format <= '9')
			{
				width = parse_width(&format);
			}
			
			switch (*format)
			{
			case 'd':
			case 'i':
				if (width > 0)
					print_int_padded(va_arg(args, int), width, pad_char);
				else
					print_int(va_arg(args, int));
				break ;
			case 'u':
				if (width > 0)
					print_num_padded(va_arg(args, unsigned int), 10, width, pad_char);
				else
					print_num(va_arg(args, unsigned int), 10);
				break ;
			case 'x':
				if (width > 0)
					print_num_padded(va_arg(args, unsigned int), 16, width, pad_char);
				else
					print_num(va_arg(args, unsigned int), 16);
				break ;
			case 'c':
				kfs_write((char)va_arg(args, int));
				break ;
			case 's':
			{
				str = va_arg(args, const char *);
				if (!str)
					str = "(null)";
				while (*str)
				{
					kfs_write(*str++);
					chars_written++;
				}
				break ;
			}
			case 'p':
			{
				void *ptr = va_arg(args, void *);
				kfs_write('0');
				kfs_write('x');
				print_num_padded((unsigned int)ptr, 16, 8, '0');
				break ;
			}
			case '%':
				kfs_write('%');
				break ;
			default:
				kfs_write('%');
				if (pad_char == '0')
					kfs_write('0');
				if (width > 0)
				{
					char width_buf[10];
					int i = 0;
					while (width > 0)
					{
						width_buf[i++] = (width % 10) + '0';
						width /= 10;
					}
					while (--i >= 0)
						kfs_write(width_buf[i]);
				}
				kfs_write(*format);
				chars_written += 2 + (pad_char == '0' ? 1 : 0);
				break ;
			}
		}
		format++;
	}
	va_end(args);
	return (chars_written);
}
