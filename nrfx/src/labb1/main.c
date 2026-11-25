#include <nrfx.h>
#include <nrf5340_application.h>
#include <nrf.h>
#include <nrfx_rtc.h>
#include <nrfx_config.h>
#include <nrfx_uarte.h>
#include <nrf_gpio.h>
#include <nrfx_systick.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dwt.h"
 
#define PIN_TXD_0 20
#define PIN_RXD_0 22
#define PIN_TXD_1 36
#define PIN_RXD_1 37

#define PIN_BB_TX 38

#define BUF_SIZE 4

nrfx_uarte_t uarte_instance_0 = NRFX_UARTE_INSTANCE(0);
nrfx_uarte_t uarte_instance_1 = NRFX_UARTE_INSTANCE(1);

static uint8_t rxByte0;
static uint8_t rxByte1;
static volatile char rx_buffer0[BUF_SIZE];
static volatile char rx_buffer1[BUF_SIZE];

static volatile uint8_t head0;
static volatile uint8_t tail0;
static volatile uint8_t head1;
static volatile uint8_t tail1;


void uarte_handler_0(nrfx_uarte_event_t const *p_event, void *p_context)
{
    (void)p_context;
    if (p_event->type == NRFX_UARTE_EVT_RX_DONE)
    {
        //Lägg in mottagen byte i buffer och flytta head
        rx_buffer0[head0] = rxByte0;
        head0 = (head0 + 1) % BUF_SIZE;
        nrfx_uarte_rx(&uarte_instance_0, &rxByte0, 1);
    }
}

void uarte_handler_1(nrfx_uarte_event_t const *p_event, void *p_context)
{
    (void)p_context;
    if (p_event->type == NRFX_UARTE_EVT_RX_DONE)
    {
        //Lägg in mottagen byte i buffer och flytta head
        rx_buffer1[head1] = rxByte1;
        head1 = (head1 + 1) % BUF_SIZE;
        nrfx_uarte_rx(&uarte_instance_1, &rxByte1, 1);
    }
}

void uarte_init(void)
{
    const nrfx_uarte_config_t uarte_config_0 = NRFX_UARTE_DEFAULT_CONFIG(PIN_TXD_0, PIN_RXD_0);
    nrfx_err_t errr = nrfx_uarte_init(&uarte_instance_0, &uarte_config_0, uarte_handler_0);
    if (errr != 0)
    {
        //kaboom
    }

    const nrfx_uarte_config_t uarte_config_1 = NRFX_UARTE_DEFAULT_CONFIG(PIN_TXD_1, PIN_RXD_1);
    errr = nrfx_uarte_init(&uarte_instance_1, &uarte_config_1, uarte_handler_1);
    if (errr != 0)
    {
        //kaboom
    }

    NVIC_ClearPendingIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(0)));
    NVIC_EnableIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(0)));
    nrfx_uarte_rx(&uarte_instance_0, &rxByte0, 1);

    NVIC_ClearPendingIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(1)));
    NVIC_EnableIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(1)));
    nrfx_uarte_rx(&uarte_instance_1, &rxByte1, 1);
}

//Bit bang
void uart_bb_tx(uint32_t pin, uint8_t data, float baudrate)
{
    uint32_t cycles_per_bit = (uint32_t)((SystemCoreClock / baudrate) + 0.5f);
    if (cycles_per_bit == 0)
    {
        return;
    }

    nrf_gpio_cfg_output(pin);
    nrf_gpio_pin_write(pin, 1); // Idle level

    // Absolut tidpunkt i cyckler då nuvarande bit ska ta slut
    uint32_t target = dwt_get_cycle() + cycles_per_bit;

    // Startbit
    nrf_gpio_pin_write(pin, 0);
    dwt_delay_until_cycle(target);

    // Data (LSB first)
    for (uint32_t i = 0; i < 8; i++)
    {
        if ((data & (uint8_t)(1U << i)) != 0)
        {
            nrf_gpio_pin_write(pin, 1);
        }
        else
        {
            nrf_gpio_pin_write(pin, 0);
        }

        target += cycles_per_bit;
        dwt_delay_until_cycle(target);
    }

    // Stopbit
    nrf_gpio_pin_write(pin, 1);
    target += cycles_per_bit;
    dwt_delay_until_cycle(target);  // Busy tills biten skickats klart
}

// Konvertera en sträng till bit-bang och skicka den med angiven baudrate
static void bb_send_string(const char *s, float baud)
{
    while (*s)
    {
        uart_bb_tx(PIN_BB_TX, (uint8_t)*s++, baud);
    }
}

// Blockerande skrivning. Datat kopieras till en statisk buffer så att DMA:n
// har stabilt minne (måste ligga i RAM, inte t.ex. flash).
static void uarte_write_blocking(int uart, const uint8_t *data, size_t len)
{
    static uint8_t tx_buffer0[BUF_SIZE];    //Static då buffert måste finnas kvar
    static uint8_t tx_buffer1[BUF_SIZE];
    uint8_t *tx_buffer;
    nrfx_uarte_t *inst;

    //nrfx_uarte_t *inst = (uart == 0) ? &uarte_instance_0 : &uarte_instance_1;
    //uint8_t *txbuf     = (uart == 0) ? txbuf0 : txbuf1;
    if (uart == 0)  // UARTE0 (PC)
    {
        inst = &uarte_instance_0;
        tx_buffer = tx_buffer0;
    }
    else    // UARTE1 (Pi)
    {
        inst = &uarte_instance_1;
        tx_buffer = tx_buffer1;
    }

    if (len > BUF_SIZE) len = BUF_SIZE; // begränsa om buffert går över max size

    while (nrfx_uarte_tx_in_progress(inst)) {}   // vänta på ev. tidigare TX
    memcpy(tx_buffer, data, len);   // kopiera data till statisk buffer
    //nrfx_err_t err = nrfx_uarte_tx(inst, tx_buffer, len, 0);
    bb_send_string((const char *)tx_buffer, 115200.0f); // Skicka via bit-bang
    //(void)err; // Ingen error check för jag lat
    while (nrfx_uarte_tx_in_progress(inst)) {}  // Vänta tills sändningen är klar
}

int main(void)
{
    uarte_init();
    dwt_init();
    nrfx_systick_init();

    // Initiera bit-bang-pinnen en gång och låt linjen vara hög en stund
    nrf_gpio_cfg_output(PIN_BB_TX);
    nrf_gpio_pin_set(PIN_BB_TX);
    nrfx_systick_delay_ms(10);

    // while (1)
    // {
    //     bb_send_string("Hello Pi\r\n", 115200.0f);
    //     nrfx_systick_delay_ms(500);
    // }

    while (1)
    {
        // Pi (UARTE1) -> Skicka vidare till PC (UARTE0)
        while (tail1 != head1)
        {
            uint8_t c = (uint8_t)rx_buffer1[tail1];
            tail1 = (tail1 + 1) % BUF_SIZE;
            uarte_write_blocking(0, &c, 1);   // skicka till dator
        }

        // // PC (UARTE0) -> skicka vidare till Pi
        // while (tail0 != head0)
        // {
        //     uint8_t c = (uint8_t)rx_buffer0[tail0];
        //     tail0 = (tail0 + 1) % BUF_SIZE;
        //     uarte_write_blocking(1, &c, 1);  // skicka till pi

        // }
    }
}