
section .text
bits 32

global context_switch

context_switch:

    ; Save callee-saved CPU registers
    push ebp
    push ebx
    push esi
    push edi

    ; Retrieve function arguments
    mov eax, [esp + 20]
    mov edx, [esp + 24]

    ; Save the current stack pointer
    mov [eax], esp

    ; Load the next task's stack pointer
    mov esp, edx

    ; Restore saved CPU registers
    pop edi
    pop esi
    pop ebx
    pop ebp

    ; Resume execution
    ret

section .note.GNU-stack noalloc noexec nowrite progbits
