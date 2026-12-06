/* Clock tree bring-up (RM0090 section 6). Runs from Reset_Handler before main(). */
#include "board.h"
#include "stm32f405.h"

#if !CONFIG_SIM_QEMU
/* HSE 8 MHz -> PLL -> 168 MHz SYSCLK, 48 MHz USB clock. Real hardware only. */
static void clock_168mhz_from_hse(void)
{
    RCC_CR |= RCC_CR_HSEON;
    while (!(RCC_CR & RCC_CR_HSERDY)) { }

    /* PLLM=8, PLLN=336, PLLP=2 (encoded 0), PLLQ=7, source = HSE (bit 22) */
    RCC_PLLCFGR = (8u << 0) | (336u << 6) | (0u << 16) | (1u << 22) | (7u << 24);
    RCC_CR |= RCC_CR_PLLON;
    while (!(RCC_CR & RCC_CR_PLLRDY)) { }

    /* 168 MHz at 3.3 V needs 5 flash wait states; set them BEFORE switching. */
    FLASH_ACR = FLASH_ACR_LATENCY_5WS | FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN;

    /* AHB /1, APB1 /4 (PPRE1=101), APB2 /2 (PPRE2=100), then select PLL. */
    RCC_CFGR = (5u << 10) | (4u << 13) | RCC_CFGR_SW_PLL;
    while ((RCC_CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_PLL) { }
}
#endif

void system_init(void)
{
#if !CONFIG_SIM_QEMU
    clock_168mhz_from_hse();
#endif
    /* Peripheral clocks. Harmless no-ops in QEMU (RCC is an unimplemented device there),
     * mandatory on silicon: an unclocked peripheral ignores register writes. */
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC_APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC_APB2ENR |= RCC_APB2ENR_USART1EN;

    /* Trap divide-by-zero and enable the configurable fault handlers so faults are
     * reported precisely (UsageFault/BusFault) instead of escalating to HardFault. */
    SCB_CCR   |= SCB_CCR_DIV_0_TRP;
    SCB_SHCSR |= SCB_SHCSR_USGFAULTENA | SCB_SHCSR_BUSFAULTENA | SCB_SHCSR_MEMFAULTENA;
}
