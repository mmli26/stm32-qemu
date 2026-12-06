#include <stdint.h>
#include "semihost.h"
#include "board.h"
#include "core/cm4.h"

#define SYS_EXIT_EXTENDED            0x20u
#define ADP_Stopped_ApplicationExit  0x20026u

void semihost_exit(int code)
{
#if CONFIG_SEMIHOSTING
    /* volatile: the block is read by the host through r1, invisible to the compiler */
    volatile uint32_t args[2] = { ADP_Stopped_ApplicationExit, (uint32_t)code };
    register uint32_t r0 __asm__("r0") = SYS_EXIT_EXTENDED;
    register volatile uint32_t *r1 __asm__("r1") = args;
    __asm__ volatile ("bkpt 0xAB" : "+r"(r0) : "r"(r1) : "memory");
#else
    (void)code;
    SCB_AIRCR = SCB_AIRCR_VECTKEY | SCB_AIRCR_SYSRESETREQ;   /* request system reset */
#endif
    for (;;) { }
}
