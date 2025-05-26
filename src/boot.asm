bits 32
global start

section .bss

struc Idt32
    .offset_1           resw 1
    .selector           resw 1
    .zero               resb 1
    .type_attribute     resb 1
    .offset_2           resw 1
endstruc

idt_entry resb Idt32_size

section .text

start:
    mov word [0xb8000], 0x0234 
    mov word [0xb8002], 0x0232
    hlt
