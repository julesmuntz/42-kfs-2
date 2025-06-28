global  _start
global  isr_wrapper
global  outb
global  inb

extern main
extern keyboard_interrupt_handler
extern mouse_interrupt_handler

%define CODESEG         0x08
%define DATASEG         0x10
%define IRQ1_VECTOR     0x21
%define IRQ12_VECTOR    0x2C

section .data

struc Idt32
    .offset_1           resw 1
    .selector           resw 1
    .zero               resb 1
    .type_attribute     resb 1
    .offset_2           resw 1
endstruc

idt_entry: times (256 * Idt32_size) db 0

idt_descriptor:
    dw  (Idt32_size * 256) - 1
    dd  idt_entry


section .gdt

gdt_start:
gdt_null:
    dq  0 ; Null descriptor

gdt_code: ;Entry 1
    dw  0xffff ; Limit 
    dw  0 ; Base 16 bits + 8 = 24
    db  0
    db  10011010b ; pres, priv, type, Type Flags
    db  11001111b ; Other + liomit (last four bits)
    db  0x00 ; Base (high 8 bits)

gdt_data:
    dw  0xffff
    dw  0x0000
    db  0x00
    db  10010010b 
    db  11001111b
    db  0x00
gdt_end:

gdt_descriptor:
    dw  gdt_end - gdt_start - 1 ;size
    dd  gdt_start ; base address


section .text

keyboard_isr_wrapper:
    pushad 
    push    ds
    push    es
    push    fs
    push    gs

    mov     ax, DATASEG
    mov     ds, ax
    mov     es, ax
    mov     fs, ax
    mov     gs, ax

    cld     ;clear DF before function entry
    call    keyboard_interrupt_handler
    pop     gs
    pop     fs
    pop     es
    pop     ds
    popad
    iret

mouse_isr_wrapper:
    pushad 
    push    ds
    push    es
    push    fs
    push    gs

    mov     ax, DATASEG
    mov     ds, ax
    mov     es, ax
    mov     fs, ax
    mov     gs, ax

    cld     ;clear DF before function entry
    call    mouse_interrupt_handler
    pop     gs
    pop     fs
    pop     es
    pop     ds
    popad
    iret

bits 32
_start:
    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    test eax, 1
    jnz already_in_protected_mode


    or  eax, 1
    mov cr0, eax
    jmp CODESEG:setup_segments

already_in_protected_mode:
    jmp CODESEG:setup_segments

setup_segments:
    mov     ax, DATASEG
    mov     ds, ax
    mov     es, ax
    mov     fs, ax
    mov     gs, ax
    mov     ss, ax


    mov     esp, 0x90000     ; Set up a stack (e.g., top of free memory)
    and     esp, 0xFFFFFFF0  ; Align stack to 16 bytes

    mov     edi, idt_entry
    mov     ecx, (256 * Idt32_size) / 4
    xor     eax, eax
    rep     stosd

    mov     ebx, 256


init_idt:
    dec         ebx

    mov         edi, idt_entry
    mov         ecx, ebx
    imul        ecx, Idt32_size
    add         edi, ecx

    ; Set up keyboard interrupt handler
    mov         eax, keyboard_isr_wrapper
    mov         edi, idt_entry
    mov         ecx, IRQ1_VECTOR
    imul        ecx, Idt32_size
    add         edi, ecx

    mov         word [edi + Idt32.offset_1], ax
    mov         word [edi + Idt32.selector], CODESEG
    mov         byte [edi + Idt32.zero], 0
    mov         byte [edi + Idt32.type_attribute], 0x8E
    shr         eax, 16
    mov         [edi + Idt32.offset_2], ax

    ; Set up mouse interrupt handler
    mov         eax, mouse_isr_wrapper
    mov         edi, idt_entry
    mov         ecx, IRQ12_VECTOR
    imul        ecx, Idt32_size
    add         edi, ecx

    mov         word [edi + Idt32.offset_1], ax
    mov         word [edi + Idt32.selector], CODESEG
    mov         byte [edi + Idt32.zero], 0
    mov         byte [edi + Idt32.type_attribute], 0x8E
    shr         eax, 16
    mov         [edi + Idt32.offset_2], ax

    lidt        [idt_descriptor]
    call        main

outb:
    push    ebp
    mov     ebp, esp
    mov     dx, [ebp + 8]   ; port
    mov     al, [ebp + 12]  ; value
    out     dx, al
    pop     ebp
    ret

inb:
    push    ebp
    mov     ebp, esp
    mov     dx, [ebp + 8]   ; port
    in      al, dx
    pop     ebp
    ret

