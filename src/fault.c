/*
 * Fault handlers that report *where* and *why* the CPU faulted, over the UART.
 *
 * On exception entry the core pushes r0-r3, r12, lr, pc, xPSR onto the active stack.
 * EXC_RETURN bit 2 (in lr) says which stack (MSP or PSP); a naked trampoline picks the
 * right one and passes it to C, so we can print the faulting PC and decode CFSR.
 */
#include <stdint.h>
#include "core/cm4.h"
#include "core/compiler.h"
#include "semihost.h"
#include "uart.h"

/* Layout fixed by hardware; every member must exist even if not printed. */
typedef struct {
    /* cppcheck-suppress unusedStructMember */
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
} exc_frame_t;

enum { FAULT_HARD, FAULT_MEM, FAULT_BUS, FAULT_USAGE };
static const char *const k_fault_names[] = { "HardFault", "MemManage", "BusFault", "UsageFault" };

USED NORETURN void fault_report(const exc_frame_t *f, uint32_t type);

#define FAULT_TRAMPOLINE(handler, type)                 \
    NAKED void handler(void)                            \
    {                                                   \
        __asm__ volatile (                              \
            "tst   lr, #4          \n"                  \
            "ite   eq              \n"                  \
            "mrseq r0, msp         \n"                  \
            "mrsne r0, psp         \n"                  \
            "movs  r1, #" #type "  \n"                  \
            "b     fault_report    \n");                \
    }

FAULT_TRAMPOLINE(HardFault_Handler,  0)
FAULT_TRAMPOLINE(MemManage_Handler,  1)
FAULT_TRAMPOLINE(BusFault_Handler,   2)
FAULT_TRAMPOLINE(UsageFault_Handler, 3)

static void put_reg(const char *name, uint32_t v)
{
    uart_puts(name);
    uart_puts("=");
    uart_put_hex(v);
    uart_puts(" ");
}

void fault_report(const exc_frame_t *f, uint32_t type)
{
    uint32_t cfsr = SCB_CFSR;

    uart_puts("\r\n*** FAULT: ");
    uart_puts(type < 4 ? k_fault_names[type] : "?");
    uart_puts(" ***\r\n");
    put_reg("pc", f->pc);
    put_reg("lr", f->lr);
    put_reg("xpsr", f->xpsr);
    uart_puts("\r\n");
    put_reg("cfsr", cfsr);
    put_reg("hfsr", SCB_HFSR);
    if (cfsr & CFSR_BFARVALID) put_reg("bfar", SCB_BFAR);
    uart_puts("\r\ncause:");
    if (cfsr & CFSR_DIVBYZERO)  uart_puts(" DIVBYZERO");
    if (cfsr & CFSR_UNALIGNED)  uart_puts(" UNALIGNED");
    if (cfsr & CFSR_UNDEFINSTR) uart_puts(" UNDEFINSTR");
    if (cfsr & CFSR_INVSTATE)   uart_puts(" INVSTATE");
    if (cfsr & CFSR_PRECISERR)  uart_puts(" PRECISERR");
    uart_puts("\r\n");

    semihost_exit(2);   /* distinct exit code so the test harness can tell a fault from a pass */
}
