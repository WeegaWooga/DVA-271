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

nrfx_rtc_t rtc_instance = NRFX_RTC_INSTANCE(0);
nrfx_uarte_t uarte_instance = NRFX_UARTE_INSTANCE(0);
char uarte_buffer;

void uarte_write(char* data, int length)
{
    nrfx_uarte_tx(&uarte_instance, data, length, 0);
}

void uarte_init(void)
{
    const nrfx_uarte_config_t uarte_config = NRFX_UARTE_DEFAULT_CONFIG(PIN_TXD, PIN_RXD);
    nrfx_err_t errr = nrfx_uarte_init(&uarte_instance, &uarte_config, NULL);
    if (errr != 0)
    {
        //kaboom
    }
}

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

void LED_init(void)
{
    nrf_gpio_cfg_output(LED1);
    nrf_gpio_cfg_output(LED2);
    nrf_gpio_cfg_output(LED3);
    nrf_gpio_cfg_output(LED4);

    nrf_gpio_pin_write(LED1, 1);
    nrf_gpio_pin_write(LED2, 1);
    nrf_gpio_pin_write(LED3, 1);
    nrf_gpio_pin_write(LED4, 1);
}

void button_init(void)
{
    nrf_gpio_cfg_input(BUTTON1, NRF_GPIO_PIN_PULLUP);
    nrf_gpio_cfg_input(BUTTON2, NRF_GPIO_PIN_PULLUP);
    nrf_gpio_cfg_input(BUTTON3, NRF_GPIO_PIN_PULLUP);
    nrf_gpio_cfg_input(BUTTON4, NRF_GPIO_PIN_PULLUP);
}

void read_string(char *msg)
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

int read_int(char *msg)
{
    read_string(msg);
    return(atoi(msg));
}

void send_int(int sent_int)
{
    char char_buffer[10];
    sprintf(char_buffer, "%d", sent_int);
    uarte_write(char_buffer, strlen(char_buffer));
}

