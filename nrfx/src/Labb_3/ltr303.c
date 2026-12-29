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

//Labb redovisning
uint32_t set_gain(uint8_t gain)
{
    uint8_t reg_value;

    switch (gain)
    {
        case 1:
            reg_value = 0x01; // Gain 1x
            break;
        case 2:
            reg_value = 0x05; // Gain 2x
            break;
        case 4:
            reg_value = 0x09; // Gain 4x
            break;
        case 8:
            reg_value = 0x0D; // Gain 8x
            break;
        case 48:
            reg_value = 0x19; // Gain 48x
            break;
        case 96:
            reg_value = 0x1D; // Gain 96x
            break;
        default:
            printf("Ogiltigt gain value: %d\n", gain);
            return -1;
    }

    int reg = read_byte(ALS_CONTR);
    if (reg < 0)
    {
        perror("read als_contr");
        return -1;  //Error   
    }

    reg = reg & (~0x1c);    // Rensa de tre bitarna för gain, 4:2     (~0x1c) = 0001 1100
    reg = reg | reg_value;


    if(write_byte(ALS_CONTR, reg_value) < 0)
    {
        perror("set_gain");
        return -1;
    }
    return 0;
}

uint32_t get_gain(void)
{
    int reg = read_byte(ALS_CONTR);
    if (reg < 0)
    {
        perror("read als_contr");
        return -1;  //Error   
    }

    uint8_t gain_bits = (reg >> 2) & 0x07;  // Bit 4:2 för gain bitshiftad till 0000 0111
    switch (gain_bits)
    {
        case 0:
            return 1;   //1x
            break;
        case 1:
            return 2;   //2x
            break;
        case 2:
            return 4;   //4x
            break;
        case 3:
            return 8;   //8x
            break;
        case 6:
            return 48;  //48x
            break;
        case 7:
            return 96;  //96x
            break;
        default:
            return -1;  //Error
            break;
    }
}

uint32_t data_valid(void)
{
    int reg = read_byte(ALS_STATUS);
    if(reg < 0)
    {
        perror("data valid");
        return -1;  //Error  
    }

    uint8_t data_valid_bits = (reg << 7) & 0x80;    //10000000
    if (data_valid_bits)
    {
        return 0;
    }
    else
        return 1;
}