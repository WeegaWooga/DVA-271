#include "board_init.h"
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

nrfx_rtc_t rtc_instance = NRFX_RTC_INSTANCE(0);
nrfx_uarte_t uarte_instance_0 = NRFX_UARTE_INSTANCE(0);
nrfx_uarte_t uarte_instance_1 = NRFX_UARTE_INSTANCE(1);
char uarte_buffer;


void uarte_write(char* data, int length, nrfx_uarte_t *uarte_instance)
{
    nrfx_uarte_tx(uarte_instance, data, length, 0);
}

void uarte_init(void)
{
    const nrfx_uarte_config_t uarte_config_0 = NRFX_UARTE_DEFAULT_CONFIG(PIN_TXD_0, PIN_RXD_0);
    nrfx_err_t errr = nrfx_uarte_init(&uarte_instance_0, &uarte_config_0, NULL);
    if (errr != 0)
    {
        //kaboom
    }

    const nrfx_uarte_config_t uarte_config_1 = NRFX_UARTE_DEFAULT_CONFIG(PIN_TXD_1, PIN_RXD_1);
    errr = nrfx_uarte_init(&uarte_instance_1, &uarte_config_1, uarte_handler);
    if (errr != 0)
    {
        //kaboom
    }

    nrfx_uarte_rx(&uarte_instance_0, rx_buffer, 1);
    nrfx_uarte_rx(&uarte_instance_1, tx_buffer, 1);
}

void uarte_handler(nrfx_uarte_event_t const *p_event, void *p_context)
{
    if (p_event->type == NRFX_UARTE_EVT_RX_DONE)
    {
        rx_flag = true;
    }
    if (p_event->type == NRFX_UARTE_EVT_TX_DONE)
    {
        tx_flag = true;
    }
}

void interupts(void)
{
    NVIC_ClearPendingIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(0)));
    NVIC_EnableIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(0)));
    NVIC_ClearPendingIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(1)));
    NVIC_EnableIRQ(NRFX_IRQ_NUMBER_GET(NRF_UARTE_INST_GET(1)));
}
/*void uarte_handler(nrfx_uarte_event_t const *p_event, nrfx_uarte_t uarte_instance)
{
    if (p_event->type == NRFX_UARTE_EVT_RX_DONE)    //Mottagning klar
    {
        char c = rx_byte;   //Kopiera mottaget tecken

        if (input_cb)   // Om callback finns
        {
            input_cb(c);    //Skicka vidare till spelet
        }

        tx_busy = 0;
        nrfx_uarte_rx(&uarte_instance, &rx_byte, 1);    //Återaktivera mottagning
    }
}*/

void rtc_init(void)
{
    const nrfx_rtc_config_t rtc_config = NRFX_RTC_DEFAULT_CONFIG;
    nrfx_err_t errr = nrfx_rtc_init(&rtc_instance, &rtc_config, NULL);
    if (errr != 0)
    {
        //kaboom
    }
    nrfx_rtc_enable(&rtc_instance);
}

void systick_init(void)
{
    nrfx_systick_init();
}

void read_string(char *msg, nrfx_uarte_t uarte_instance)
{
    int max_length = MAX_MSG_SIZE;
    for (int i = 0; i < max_length; i++)
    {
        nrfx_uarte_rx(&uarte_instance, &uarte_buffer, sizeof(uarte_buffer));
        if (uarte_buffer == '\r')
        {
            msg[i] = '\0';
            max_length = i;
            return;
        }
        else
        {
            msg[i] = uarte_buffer;
        }
    }

    msg[max_length] = '\0';
    return;
}

int read_int(char *msg, nrfx_uarte_t uarte_instance)
{
    read_string(msg, uarte_instance);
    return(atoi(msg));
}

void send_int(int sent_int, nrfx_uarte_t uarte_instance)
{
    char char_buffer[10];
    sprintf(char_buffer, "%d", sent_int);
    uarte_write(char_buffer, strlen(char_buffer), &uarte_instance);
}

