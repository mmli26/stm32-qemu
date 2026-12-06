/* TIM2 (32-bit general-purpose timer) as a periodic interrupt source via the NVIC. */
#include "timer.h"
#include "stm32f405.h"

volatile uint32_t g_tim2_count;

void tim2_init(uint32_t timer_clk_hz, uint32_t irq_hz)
{
    /* Prescale to a 100 kHz counter clock, then count ARR+1 of those per interrupt.
     * PSC is only 16 bits: 84 MHz -> 839, QEMU's 1 GHz -> 9999, both fit. */
    const uint32_t cnt_hz = 100000u;
    TIM2_CR1 = 0;
    TIM2_PSC = timer_clk_hz / cnt_hz - 1u;
    TIM2_ARR = cnt_hz / irq_hz - 1u;
    TIM2_EGR = TIM_EGR_UG;        /* load PSC/ARR shadow registers now */
    TIM2_SR  = 0;                 /* UG sets UIF; clear it so we don't fire immediately */
    TIM2_DIER = TIM_DIER_UIE;
    nvic_set_priority(TIM2_IRQn, 2);
    nvic_enable_irq(TIM2_IRQn);
    TIM2_CR1 = TIM_CR1_CEN;
}

void TIM2_IRQHandler(void)
{
    if (TIM2_SR & TIM_SR_UIF) {
        TIM2_SR = ~TIM_SR_UIF;    /* rc_w0: write 0 to clear, 1 leaves other flags alone */
        g_tim2_count++;
    }
}
