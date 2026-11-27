
#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdint.h>

/* CPU register state saved by the assembly handler */
struct exception_frame {
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp_dummy;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;

    uint32_t interrupt_number;
    uint32_t error_code;

    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
};

void exception_handler(struct exception_frame *frame);

#endif
