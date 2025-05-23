global start

section .text
bits 32
start:
    mov word [0xb8000], 0x0234 
    mov word [0xb8002], 0x0232
    hlt
