/* USART1 driver: polled transmit, interrupt-driven receive into a ring buffer. */
#include "uart.h"
#include "board.h"
#include "fmt.h"
#include "ringbuf.h"
#include "stm32f405.h"

/* USARTDIV = f_PCLK / baud with OVER8=0; BRR holds it as 12.4 fixed point, which is
 * numerically the same as rounding f_PCLK / baud to an integer. 84 MHz/115200 -> 0x2D9 */
#define USART1_BRR_VALUE ((PCLK2_HZ + UART_BAUD / 2u) / UART_BAUD)

static ringbuf_t s_rx;

static void uart_gpio_init(void)
{
    /* PA9/PA10 -> alternate function 7 (USART1), high speed, pull-up on RX.
     * Ignored by QEMU (GPIO is unimplemented there); required on silicon. */
    GPIOA_MODER   = (GPIOA_MODER   & ~(0xFu << 18)) | (0xAu << 18);  /* MODER9/10 = 10 (AF) */
    GPIOA_OSPEEDR = (GPIOA_OSPEEDR & ~(0xFu << 18)) | (0xAu << 18);
    GPIOA_PUPDR   = (GPIOA_PUPDR   & ~(0x3u << 20)) | (0x1u << 20);  /* PA10 pull-up */
    GPIOA_AFRH    = (GPIOA_AFRH    & ~(0xFFu << 4)) | (0x77u << 4);  /* AFRH9/10 = AF7 */
}

void uart_init(void)
{
    ringbuf_init(&s_rx);
    uart_gpio_init();
    USART1_BRR = USART1_BRR_VALUE;
    USART1_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    nvic_set_priority(USART1_IRQn, 1);     /* above TIM2, so RX bytes are not lost */
    nvic_enable_irq(USART1_IRQn);
}

void USART1_IRQHandler(void)
{
    uint32_t sr = USART1_SR;
    if (sr & (USART_SR_RXNE | USART_SR_ORE)) {
        /* Reading DR clears RXNE (and ORE after the SR read above). */
        uint8_t byte = (uint8_t)USART1_DR;
        (void)ringbuf_put(&s_rx, byte);
    }
}

bool uart_getc(char *c)
{
    uint8_t b;
    if (!ringbuf_get(&s_rx, &b))
        return false;
    *c = (char)b;
    return true;
}

uint32_t uart_rx_dropped(void) { return s_rx.dropped; }

void uart_putc(char c)
{
    while (!(USART1_SR & USART_SR_TXE)) { }
    USART1_DR = (uint32_t)(uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s) uart_putc(*s++);
}

void uart_put_uint(uint32_t v)
{
    char buf[11];
    fmt_u32(buf, v);
    uart_puts(buf);
}

void uart_put_hex(uint32_t v)
{
    char buf[11];
    fmt_hex32(buf, v);
    uart_puts(buf);
}
