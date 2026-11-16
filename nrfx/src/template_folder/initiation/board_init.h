#include <nrfx_rtc.h>
#include <nrfx_uarte.h>

#ifndef BOARD_INIT_H
#define BOARD_INIT_H

#define PIN_TXD 20
#define PIN_RXD 22

#define BUTTON1 23
#define BUTTON2 24
#define BUTTON3 8
#define BUTTON4 9

#define LED1 28
#define LED2 29
#define LED3 30
#define LED4 31

#define MAX_MSG_SIZE 100

extern nrfx_rtc_t rtc_instance;
extern nrfx_uarte_t uarte_instance;
extern char uarte_buffer;

void uarte_write(char* data, int length);
void uarte_init(void);
void rtc_init(void);
void systick_init(void);
void LED_init(void);
void button_init(void);

void read_string(char *msg);
int read_int(char *msg);
void send_int(int sent_int);

#endif