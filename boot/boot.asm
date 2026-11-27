; What this assembly code does
; 1. Multiboot header: Allows GRUB to recognize our kernel.
; 2. Stack setup: Reserves 16 KB of memory for function calls and local variables.
; 3. Kernel call: Transfers execution to kernel_main() in kernel.c.
; 4. CPU halt: Prevents the processor from continuing into unintended instructions if the kernel returns.

; ATM Teller OS - Kernel Entry Point
; Multiboot 1 header for GRUB

section .multiboot
align 4

    dd 0x1BADB002              ; Multiboot magic number
    dd 0x00000003              ; Flags
    dd -(0x1BADB002 + 0x00000003)

section .text
bits 32

global _start
extern kernel_main

_start:
    mov esp, stack_top         ; Set up stack
    call kernel_main           ; Call the C kernel

.hang:
    cli
    hlt
    jmp .hang

section .bss
align 16

stack_bottom:
    resb 16384                 ; 16 KB stack
stack_top:
