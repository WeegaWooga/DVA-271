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

void print_register(void);

int32_t init(int adapter_nr);
int32_t set_active(void);
int32_t has_new_data(void);
uint16_t sample_data_ch1(void);
uint16_t sample_data_ch0(void);

float calculate_lux(void);
uint16_t set_gain(uint8_t gain);
uint16_t set_integration_time(uint8_t time);
uint16_t set_measurement_rate(uint8_t rate);

#endif