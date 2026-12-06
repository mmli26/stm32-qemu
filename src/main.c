/*
 * Boot self-test followed by an interactive UART shell.
 *
 *   BOOT OK / DATA OK / BSS OK    startup code copied .data and zeroed .bss
 *   TICK 1..5                     SysTick interrupt (1 kHz), printed every 100 ms
 *   TIM2 OK                       TIM2 update interrupt routed through the NVIC
 *   DONE, READY                   self-test finished, shell accepting commands
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "board.h"
#include "cli.h"
#include "core/compiler.h"
#include "fmt.h"
#include "semihost.h"
#include "systick.h"
#include "timer.h"
#include "uart.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

/* Exercises startup code: .data must be copied from flash, .bss zeroed. */
static volatile uint32_t initialized_global = 0xCAFEF00Du;
static volatile uint32_t zeroed_global;

/* ---------------- shell commands ---------------- */

static int cmd_info(int argc, char **argv)
{
    (void)argc; (void)argv;
    uart_puts("fw " FW_VERSION " toolchain=" TOOLCHAIN_NAME
#if CONFIG_SIM_QEMU
              " target=qemu-netduinoplus2"
#else
              " target=stm32f405"
#endif
              " sysclk=");
    uart_put_uint(SYSCLK_HZ);
    uart_puts("\r\n");
    return 0;
}

static int cmd_uptime(int argc, char **argv)
{
    (void)argc; (void)argv;
    uart_puts("uptime_ms=");
    uart_put_uint(millis());
    uart_puts(" tim2_irqs=");
    uart_put_uint(g_tim2_count);
    uart_puts(" rx_dropped=");
    uart_put_uint(uart_rx_dropped());
    uart_puts("\r\n");
    return 0;
}

static int cmd_peek(int argc, char **argv)
{
    uint32_t addr;
    if (argc != 2 || parse_u32(argv[1], &addr) != 0 || (addr & 3u)) {
        uart_puts("usage: peek <word-aligned addr>\r\n");
        return 1;
    }
    uart_put_hex(addr);
    uart_puts(": ");
    uart_put_hex(*(volatile uint32_t *)addr);
    uart_puts("\r\n");
    return 0;
}

static int cmd_poke(int argc, char **argv)
{
    uint32_t addr, val;
    if (argc != 3 || parse_u32(argv[1], &addr) != 0 || parse_u32(argv[2], &val) != 0 || (addr & 3u)) {
        uart_puts("usage: poke <addr> <value>\r\n");
        return 1;
    }
    *(volatile uint32_t *)addr = val;
    uart_puts("ok\r\n");
    return 0;
}

static int cmd_fault(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "div0") == 0) {
        volatile uint32_t zero = 0;
        /* cppcheck-suppress zerodiv ; deliberate, demonstrates the fault handler */
        volatile uint32_t r = 100u / zero;          /* UsageFault (CCR.DIV_0_TRP set) */
        (void)r;
    } else if (argc == 2 && strcmp(argv[1], "udf") == 0) {
        __asm__ volatile ("udf #0");                /* UsageFault: undefined instruction */
    } else {
        uart_puts("usage: fault div0|udf\r\n");
        return 1;
    }
    return 0;
}

static int cmd_quit(int argc, char **argv)
{
    uint32_t code = 0;
    if (argc == 2) (void)parse_u32(argv[1], &code);
    uart_puts("BYE\r\n");
    semihost_exit((int)code);
}

static const cli_cmd_t k_cmds[] = {
    { "info",   "firmware / toolchain / clock info", cmd_info   },
    { "uptime", "ms since boot and IRQ counters",    cmd_uptime },
    { "peek",   "peek <addr>: read a 32-bit word",   cmd_peek   },
    { "poke",   "poke <addr> <val>: write a word",   cmd_poke   },
    { "fault",  "fault div0|udf: trigger a fault",   cmd_fault  },
    { "quit",   "quit [code]: exit QEMU (semihosting)", cmd_quit },
};

/* ---------------- boot ---------------- */

static void self_test(void)
{
    uart_puts("BOOT OK\r\n");
    /* cppcheck-suppress knownConditionTrueFalse ; deliberately checks startup copied .data */
    uart_puts(initialized_global == 0xCAFEF00Du ? "DATA OK\r\n" : "DATA FAIL\r\n");
    /* cppcheck-suppress knownConditionTrueFalse ; deliberately checks startup zeroed .bss */
    uart_puts(zeroed_global == 0 ? "BSS OK\r\n" : "BSS FAIL\r\n");

    for (uint32_t n = 1; n <= 5; n++) {
        delay_ms(100);                      /* sleeps in WFI between SysTick interrupts */
        uart_puts("TICK ");
        uart_put_uint(n);
        uart_puts("\r\n");
    }

    uint32_t start = millis();
    while (g_tim2_count == 0 && (uint32_t)(millis() - start) < 1000u)
        cpu_wfi();
    uart_puts(g_tim2_count ? "TIM2 OK\r\n" : "TIM2 FAIL\r\n");
    uart_puts("DONE\r\n");
}

int main(void)
{
    uart_init();
    systick_init(SYSCLK_HZ, SYSTICK_HZ);
    tim2_init(TIM2CLK_HZ, TIM2_HZ);
    cpu_irq_enable();

    self_test();

    static cli_t cli;
    cli_init(&cli, uart_puts, k_cmds, sizeof k_cmds / sizeof k_cmds[0], true);
    uart_puts("READY (type 'help')\r\n");
    cli_prompt(&cli);

    for (;;) {
        char c;
        /* Check-then-sleep with IRQs masked: if a byte arrives between the check and
         * WFI, the pending interrupt still wakes WFI, so no input is left waiting. */
        cpu_irq_disable();
        bool got = uart_getc(&c);
        if (!got)
            cpu_wfi();
        cpu_irq_enable();                   /* pending ISR runs here */
        if (got)
            cli_input(&cli, c);
    }
}
