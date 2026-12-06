/* Cortex-M SysTick timer: periodic interrupt that increments g_ticks. */
#include "systick.h"
#include "core/cm4.h"
#include "core/compiler.h"

volatile uint32_t g_ticks;   /* shared with the ISR, so volatile */

void systick_init(uint32_t core_hz, uint32_t tick_hz)
{
    uint32_t reload = core_hz / tick_hz;   /* 168 MHz / 1 kHz = 168000 < 2^24 */
    SYST_RVR = reload - 1u;
    SYST_CVR = 0;
    SYST_CSR = SYST_CSR_ENABLE | SYST_CSR_TICKINT | SYST_CSR_CLKSOURCE;
}

void SysTick_Handler(void)
{
    g_ticks++;
}

uint32_t millis(void)
{
    return g_ticks;           /* single aligned 32-bit read: atomic on Cortex-M */
}

void delay_ms(uint32_t ms)
{
    uint32_t start = millis();
    while ((uint32_t)(millis() - start) < ms)   /* wraparound-safe */
        cpu_wfi();
}
