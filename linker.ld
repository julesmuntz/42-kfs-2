ENTRY(_start)

SECTIONS {
    . = 0x00000800;
    .gdt : {
        *(.gdt)
    }

    . = 1M;
    .boot :
    {
        KEEP(*(.multiboot_header*))
    }
    .text ALIGN(4K) :
    {
        *(.text*)
    }
    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }
    .data ALIGN(4K) :
    {
        *(.data*)
    }
    .bss ALIGN(4K) (NOLOAD) :
    {
        *(.bss*)
        *(COMMON)
    }
}
