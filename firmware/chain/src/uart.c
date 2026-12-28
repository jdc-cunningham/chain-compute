#include "main.h"

void uart_init(uint32_t baud)
{
    LL_APB1_GRP2_EnableClock(LL_APB1_GRP2_PERIPH_USART1);

    // Hand PA2 (TX) and PA3 (RX) to USART1 (alternate function 1).
    // The pull-up keeps RX quiet if the wire is unplugged: an idle UART line is high.
    LL_GPIO_InitTypeDef pins = {
        .Pin = LL_GPIO_PIN_2 | LL_GPIO_PIN_3,
        .Mode = LL_GPIO_MODE_ALTERNATE,
        .Speed = LL_GPIO_SPEED_FREQ_HIGH,
        .OutputType = LL_GPIO_OUTPUT_PUSHPULL,
        .Pull = LL_GPIO_PULL_UP,
        .Alternate = LL_GPIO_AF_1,
    };
    LL_GPIO_Init(GPIOA, &pins);

    // 8 data bits, no parity, 1 stop bit are the reset defaults.
    LL_USART_SetBaudRate(USART1, SystemCoreClock, LL_USART_OVERSAMPLING_16, baud);
    LL_USART_SetTransferDirection(USART1, LL_USART_DIRECTION_TX_RX);
    LL_USART_Enable(USART1);
    LL_USART_EnableIT_RXNE(USART1);
    NVIC_EnableIRQ(USART1_IRQn);
}

void uart_send(uint8_t byte)
{
    while (!LL_USART_IsActiveFlag_TXE(USART1)) {}
    LL_USART_TransmitData8(USART1, byte);
}

// Bytes can arrive while the main loop is busy drawing, so an interrupt stores each one here.
static volatile uint8_t rx_buffer[64];
static volatile uint8_t rx_in, rx_out;

void USART1_IRQHandler(void)
{
    uint32_t status = USART1->SR;
    uint8_t data = LL_USART_ReceiveData8(USART1); // reading SR then DR also clears the errors
    if (!(status & USART_SR_RXNE) || (status & (USART_SR_FE | USART_SR_NE))) return; // garbled
    uint8_t next = (rx_in + 1) % sizeof rx_buffer;
    if (next == rx_out) return; // full: drop it
    rx_buffer[rx_in] = data;
    rx_in = next;
}

int uart_receive(uint8_t *byte)
{
    if (rx_in == rx_out) return 0;
    *byte = rx_buffer[rx_out];
    rx_out = (rx_out + 1) % sizeof rx_buffer;
    return 1;
}
