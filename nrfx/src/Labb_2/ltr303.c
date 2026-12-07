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

static float get_gain(void)
{
    int reg = read_byte(ALS_CONTR);
    if (reg < 0)
    {
        perror("read als_contr");
        return -1.0f;
    }

    uint8_t gain_bits = (reg >> 2) & 0x07;  // Bit 4:2 för gain
    switch (gain_bits)
    {
        case 0:
            return 1.0f;
            break;
        case 1:
            return 2.0f;
            break;
        case 2:
            return 4.0f;
            break;
        case 3:
            return 8.0f;
            break;
        case 6:
            return 48.0f;
            break;
        case 7:
            return 96.0f;
            break;
        default:
            return -1.0f;
            break;
    }
}

static float get_integration_time(void)
{
    int reg = read_byte(ALS_MEAS_RATE);
    if (reg < 0)
    {
        perror("read als_meas_rate");
        return -1.0f;
    }

    uint8_t integration_bits = (reg >> 3) & 0x07;  // Bit 5:3 för integration time
    switch (integration_bits)
    {
        case 0:
            return 100.0f;
            break;
        case 1:
            return 50.0f;
            break;
        case 2:
            return 200.0f;
            break;
        case 3:
            return 400.0f;
            break;
        case 4:
            return 150.0f;
            break;
        case 5:
            return 250.0f;
            break;
        case 6:
            return 300.0f;
            break;
        case 7:
            return 350.0f;
            break;
        default:
            return -1.0f;
            break;
    }
}

void print_register(void)
{
    printf("\nGain bits: %u\n", (read_byte(ALS_CONTR) >> 2) & 0x07);
    printf("Integration bits: %u\n", (read_byte(ALS_MEAS_RATE) >> 3) & 0x07);
    printf("Measurement bits: %u\n\n", read_byte(ALS_MEAS_RATE) & 0x07);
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

// Lux formel från Appendix A i LTR-303 datablad
/* 
RATIO = CH1/(CH0+CH1) 
IF (RATIO < 0.45) 
ALS_LUX = (1.7743 * CH0 + 1.1059 * CH1) / ALS_GAIN / ALS_INT  
ELSEIF (RATIO < 0.64 && RATIO >= 0.45) 
ALS_LUX = (4.2785 * CH0 – 1.9548 * CH1) / ALS_GAIN / ALS_INT  
ELSEIF (RATIO < 0.85 && RATIO >= 0.64) 
ALS_LUX = (0.5926 * CH0 + 0.1185 * CH1) / ALS_GAIN / ALS_INT  
ELSE 
ALS_LUX = 0
 */

float calculate_lux(void)
{
    uint16_t ch0 = sample_data_ch0();
    uint16_t ch1 = sample_data_ch1();

    if ((ch0 + ch1) == 0)
    {
        return 0.0f; // Undvik division med noll
    }

    float gain = get_gain();
    float integration_time = get_integration_time();

    float ratio = (float)ch1 / (ch0 + ch1);
    float lux = 0.0f;

    // Läskiga formler från databladet
    if (ratio < 0.45f)
    {
        lux = (1.7743f * ch0 + 1.1059f * ch1) / gain / integration_time;
    }
    else if (ratio < 0.64f)
    {
        lux = (4.2785f * ch0 - 1.9548f * ch1) / gain / integration_time;
    }
    else if (ratio < 0.85f)
    {
        lux = (0.5926f * ch0 + 0.1185f * ch1) / gain / integration_time;
    }
    else
    {
        lux = 0.0f;
    }

    return lux;
}





uint16_t set_gain(uint8_t gain)
{
    uint8_t reg_value;

    switch (gain)
    {
        case 0:
            reg_value = 0x00; // Avstängd
            printf("Sensor avstängd");
            break;
        case 1:
            reg_value = 0x01; // Gain 1x
            break;
        case 2:
            reg_value = 0x05; // Gain 2x
            break;
        case 3:
            reg_value = 0x09; // Gain 4x
            break;
        case 4:
            reg_value = 0x0D; // Gain 8x
            break;
        case 5:
            reg_value = 0x19; // Gain 48x
            break;
        case 6:
            reg_value = 0x1D; // Gain 96x
            break;
        default:
            printf("Invalid gain value: %d\n", gain);
            return -1;
    }

    if(write_byte(ALS_CONTR, reg_value) < 0)
    {
        perror("set_gain");
        return -1;
    }
    return 0;
}

uint16_t set_measurement_rate(uint8_t rate)
{
    uint8_t bits;
    switch (rate)
    {
        case 0:
            bits = 0x00; // 50 ms
            break;
        case 1:
            bits = 0x01; // 100 ms
            break;
        case 2:
            bits = 0x02; // 200 ms
            break;
        case 3:
            bits = 0x03; // 500 ms  default
            break;
        case 4:
            bits = 0x04; // 1000 ms
            break;
        case 5:
            bits = 0x05; // 2000 ms
            break;
        default:
            printf("Invalid measurement rate: %d\n", rate);
            return -1;
    }

    int reg = read_byte(ALS_MEAS_RATE); // Läs det nuvarande värdet i ALS_MEAS_RATE-registret
    if (reg < 0)
    {
        perror("read als_meas_rate");
        return -1;
    }

    reg = reg & (~0x07); // Rensa de tre lägsta bitarna, 2:0 (bitarna för measurement rate)     (~0x07) = 1111 1000
    reg = reg | bits;   // Sätt de nya bitarna

    if(write_byte(ALS_MEAS_RATE, reg) < 0)
    {
        perror("set_measurement_rate");
        return -1;
    }
    return 0;
}

uint16_t set_integration_time(uint8_t time)
{
    uint8_t bits;
    switch (time)
    {
        case 0:
            bits = 0x00; // 100 ms  default
            break;
        case 1:
            bits = 0x01; // 50 ms
            break;
        case 2:
            bits = 0x02; // 200 ms
            break;
        case 3:
            bits = 0x03; // 400 ms
            break;
        case 4:
            bits = 0x04; // 150 ms
            break;
        case 5:
            bits = 0x05; // 250 ms
            break;
        case 6:
            bits = 0x06; // 300 ms
            break;
        case 7:
            bits = 0x07; // 350 ms
            break;
        default:
            printf("Invalid integration time: %d\n", time);
            return -1;
    }

    int reg = read_byte(ALS_MEAS_RATE); // Läs det nuvarande värdet i ALS_MEAS_RATE-registret
    if (reg < 0)
    {
        perror("read als_meas_rate");
        return -1;
    }

    reg = reg & ~(0x07 << 3); // Rensa bit 5:3 (bitarna för integration time)     ~(0x07 << 3) = 1100 0111
    reg = reg | (bits << 3);   // Sätt de nya bitarna

    if(write_byte(ALS_MEAS_RATE, reg) < 0)
    {
        perror("set_integration_time");
        return -1;
    }
    return 0;
}