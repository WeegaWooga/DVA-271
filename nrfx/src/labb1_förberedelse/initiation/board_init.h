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

#ifndef BOARD_INIT_H
#define BOARD_INIT_H

#define PIN_TXD_0 20
#define PIN_RXD_0 22
#define PIN_TXD_1 36
#define PIN_RXD_1 37

#define MAX_MSG_SIZE 100

extern nrfx_rtc_t rtc_instance;
extern nrfx_uarte_t uarte_instance_0;
extern nrfx_uarte_t uarte_instance_1;
extern char uarte_buffer;

extern volatile bool rx_flag;
extern volatile bool tx_flag;

extern uint8_t tx_buffer[1];
extern uint8_t rx_buffer[1];

void uart_set_input_callback(void (*cb)(char));
void uarte_handler(nrfx_uarte_event_t const *p_event, void *p_context);

void uarte_write(char* data, int length, nrfx_uarte_t *uarte_instance);
void uarte_init(void);
void rtc_init(void);
void systick_init(void);

void read_string(char *msg, nrfx_uarte_t uarte_instance);
int read_int(char *msg, nrfx_uarte_t uarte_instance);
void send_int(int sent_int, nrfx_uarte_t uarte_instance);

#endif