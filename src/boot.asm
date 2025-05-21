global start

section .text
bits 32
start:
    mov word [0xb8000], 0x0248 ; Apparently certain memory addresses correspond to areas of the screen??
    mov word [0xb8002], 0x0265
    mov word [0xb8004], 0x026C
    mov word [0xb8006], 0x026C
    mov word [0xb8008], 0x026F
    mov word [0xb800a], 0x0220
    mov word [0xb800c], 0x0257
    mov word [0xb800e], 0x026F
    mov word [0xb8010], 0x0272
    mov word [0xb8012], 0x026C
    mov word [0xb8014], 0x0264
    hlt
