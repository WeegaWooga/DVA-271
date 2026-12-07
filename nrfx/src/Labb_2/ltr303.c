#include "ltr303.h"

int file;
char filename[20];


static int read_byte(uint8_t reg)
{
    return i2c_smbus_read_byte_data(file, reg);
}

static int write_byte(uint8_t reg, uint8_t value)
{
    return i2c_smbus_write_byte_data(file, reg, value);
}

static uint16_t combine_uint8_t(uint8_t low, uint8_t high)
{
    return ((uint16_t)high << 8) | low;
}

int32_t init(int adapter_nr)
{
    sprintf(filename, "/dev/i2c-%d", adapter_nr);
    if ((file = open(filename, O_RDWR)) < 0)
    {
        perror("open");
        return -1;
    }

    if (ioctl(file, I2C_SLAVE, LTR303_ADDR) < 0)
    {
        perror("ioctl");
        close(file);
        file = -1;
        return -1;
    }

    return 0;
}

int32_t set_active(void)
{
    if(write_byte(ALS_CONTR, 0x01) < 0)
    {
        perror("set_active");
        return -1;
    }

    usleep(10000); // Kort vänta för att sensorn ska aktiveras
    return 0;
}

int32_t has_new_data(void)
{
    int status = read_byte(ALS_STATUS);
    if (status < 0)
    {
        perror("read als_status");
        return -1;
    }

    if (status & 0x04)
    {
        return 1; // Ny data finns tillgänglig
    }
    else
    {
        return 0; // Ingen ny data
    }
}

uint16_t sample_data_ch1(void)
{
    int low = read_byte(ALS_DATA_CH1_LOW);
    if (low < 0)
    {
        return 0;
    }

    int high = read_byte(ALS_DATA_CH1_HIGH);
    if (high < 0)
    {
        return 0;
    }

    return combine_uint8_t((uint8_t)low, (uint8_t)high);
}

uint16_t sample_data_ch0(void)
{
    int low = read_byte(ALS_DATA_CH0_LOW);
    if (low < 0)
    {
        return 0;
    }

    int high = read_byte(ALS_DATA_CH0_HIGH);
    if (high < 0)
    {
        return 0;
    }

    return combine_uint8_t((uint8_t)low, (uint8_t)high);
}