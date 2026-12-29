#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <i2c/smbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <time.h>

#ifndef LTR303
#define LTR303

// I2C address
#define LTR303_ADDR 0x29

// Control registers
#define ALS_CONTR 0x80
#define ALS_MEAS_RATE 0x85
#define ALS_STATUS 0x8C

// Data registers
#define ALS_DATA_CH1_LOW 0x88
#define ALS_DATA_CH1_HIGH 0x89
#define ALS_DATA_CH0_LOW 0x8A
#define ALS_DATA_CH0_HIGH 0x8B

#define NS_PER_S 1000000000L
#define PERIOD_NS 10000000L // 10 ms

#define N 1000

#define producer_wait 100000000L
#define larm_wait 250000000L
#define consumer_wait 2000000000L

#define THRESHOLD 300

int32_t init(int adapter_nr);
int32_t set_active(void);
int32_t has_new_data(void);
uint16_t sample_data_ch1(void);
uint16_t sample_data_ch0(void);

uint32_t set_gain(uint8_t gain);
uint32_t get_gain(void);
uint32_t data_valid(void);

#endif