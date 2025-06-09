#include "lib.h"

#ifndef CPU_MHZ
# define CPU_MHZ 2207992UL
#endif

static inline uint64_t	read_tsc(void)
{
	uint32_t low, high;
	__asm__ __volatile__("rdtsc" : "=a"(low), "=d"(high));
	return (((uint64_t)high << 32) | low);
}

void	kfs_sleep(uint32_t ms)
{
	uint64_t cycles_to_wait, start_tsc, current_tsc;
	cycles_to_wait = (uint64_t)CPU_MHZ * ms;
	start_tsc = read_tsc();
	current_tsc = start_tsc;
	while (current_tsc - start_tsc < cycles_to_wait)
		current_tsc = read_tsc();
}
