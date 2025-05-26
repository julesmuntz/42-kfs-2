The bible: http://wiki.osdev.org/Expanded_Main_Page
Cross-compiler: http://wiki.osdev.org/GCC_Cross-Compiler
Multiboot GRUB doc: https://www.gnu.org/software/grub/manual/multiboot/multiboot.html
Multiboot2 GRUB doc: https://www.gnu.org/software/grub/manual/multiboot2/multiboot.html
Linker scripts doc: http://www.math.utah.edu/docs/info/ld_3.html#SEC4

Guides:
https://intermezzos.github.io/book/first-edition/multiboot-headers.html

Steps to handle interrupts: http://wiki.osdev.org/Interrupts#So_how_do_I_program_this_stuff?
    - Make space for the interrupt descriptor table
    - Tell the CPU where that space is (see GDT Tutorial: lidt works the very same way as lgdt)
    - Tell the PIC that you no longer want to use the BIOS defaults (see Programming the PIC chips)
    - Write a couple of ISR handlers (see Interrupt Service Routines) for both IRQs and exceptions
    - Put the addresses of the ISR handlers in the appropriate descriptors (in Interrupt Descriptor Table)
    - Enable all supported interrupts in the IRQ mask (of the PIC)


Subject:
https://cdn.intra.42.fr/pdf/pdf/66157/en.subject.pdf

-- The i386 (x86) architecture is mandatory --

10 MB limit for the kernel image.

OBJECTIVES:
• A kernel you can boot via GRUB
• An ASM bootable base
• A basic kernel library, with basics functions and types
• Some basic code to print some stuff on the screen
• A basic "Hello world" kernel

TODO:
• Install GRUB on an virtual image

• Write an ASM boot code that handles multiboot header, and use GRUB to init and
call main function of the kernel itself.

• Write basic kernel code of the choosen language.

• Compile it with correct flags, and link it to make it bootable.

• Once all of those steps above are done, you can write some helpers like kernel types
or basic functions (strlen, strcmp, ...)

• Your work must not exceed 10 MB.

• Code the interface between your kernel and the screen.

• Display "42" on the screen.

For the link part, you must create a linker file with the GNU linker (ld).


MAKEFILE:
- Flags:
In order to boot your kernel without any dependencies, you must compile your code with
the following flags (Adapt the flags for your language, those ones are a C++ example):
• -fno-builtin
• -fno-exception
• -fno-stack-protector
• -fno-rtti
• -nostdlib
• -nodefaultlibs
Pay attention to -nodefaultlibs and -nostdlib. Your Kernel will be compiled on a
host system, yes, but cannot be linked to any existing library on that host, otherwise it
will not be executed.

- Linker:
You cannot use an existing linker in order to link your kernel. As written above, your
kernel will not boot. So, you must create a linker for your kernel.
Be carefull, you CAN use the ’ld’ binary available on your host, but you CANNOT use the
.ld file of your host.

- Instructions:
Your makefile must compile all your source files with the right flags and the right com-
piler.
Keep in mind that your kernel will use at least two different languages (ASM and
whatever-you-choose), so make (<- joke) your Makefile’s rules correctly.
After compilation, all the objects must be linked together in order to create the final
Kernel binary (Cf. Linker part).

BONUS:
• Add scroll and cursor support to your I/O interface.
• Add colors support to your I/O interface.
• Add helpers like printf / printk in order to print information / debug easily.
• Handle keyboard entries and print them.
• Handle different screens, and keyboard shortcuts to switch easily between then.
