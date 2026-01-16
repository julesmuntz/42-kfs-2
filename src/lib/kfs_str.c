#include "lib.h"

int	kfs_strcmp(const char *s1, const char *s2)
{
	while (*s1 && (*s1 == *s2))
	{
		s1++;
		s2++;
	}
	return (*(const unsigned char *)s1 - *(const unsigned char *)s2);
}

size_t	kfs_strlen(const char *s)
{
	const char	*p = s;

	while (*p)
	{
		p++;
	}
	return (p - s);
}

char	*kfs_strcpy(char *dest, const char *src)
{
	char	*d;

	d = dest;
	while ((*d++ = *src++))
		;
	return (dest);
}

char	*kfs_strncpy(char *dest, const char *src, size_t n)
{
	size_t	i;

	for (i = 0; i < n && src[i] != '\0'; i++)
	{
		dest[i] = src[i];
	}
	for (; i < n; i++)
	{
		dest[i] = '\0';
	}
	return (dest);
}

char	*kfs_strcat(char *dest, const char *src)
{
	char	*d;

	d = dest;
	while (*d)
	{
		d++;
	}
	while ((*d++ = *src++))
		;
	return (dest);
}

char	*kfs_strchr(const char *s, int c)
{
	while (*s)
	{
		if (*s == (char)c)
		{
			return ((char *)s);
		}
		s++;
	}
	return ((c == '\0') ? (char *)s : NULL);
}
