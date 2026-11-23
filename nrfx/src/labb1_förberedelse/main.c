#include "board_init.h"
#include <nrfx_rtc.h>
#include <nrfx_uarte.h>
#include <nrfx_gpiote.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char char_buffer[100];
 volatile bool rx_flag = false;
 volatile bool tx_flag = false;
int main(void)
{
    uarte_init();
    interupts();

    char msg[] = "Hello Pi\r\n";
    uarte_write(msg, strlen(msg), &uarte_instance_1);

    while (1)
    {
        if (rx_flag)
        {
            rx_flag = false;

            tx_buffer[0] = rx_buffer[0];
            tx_flag = false;
            nrfx_uarte_tx(&uarte_instance_1, tx_buffer, 1, 0);
        }
        if (tx_flag)
        {
            tx_flag = false;
            nrfx_uarte_rx(&uarte_instance_1, rx_buffer, 1);
        }
    }
}