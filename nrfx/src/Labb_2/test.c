#include "ltr303.h"

int adapter_nr = 1;

int main(void)
{
    uint16_t ch0;
    uint16_t ch1;

    if(init(adapter_nr) < 0)
    {
        printf("init kaboom :(\n");
        return -1;
    }

    if(set_active() < 0)
    {
        printf("set_active kaboom :(\n");
        return -1;
    }

    printf("LTR303 active\n");



    while(1)
    {

        uint16_t ch0 = sample_data_ch0();
        uint16_t ch1 = sample_data_ch1();

        /printf("CH0=%u CH1=%u\n", ch0, ch1);

        sleep(1);
        int status = has_new_data();
        printf("Status: %d\n", status);
        usleep(100000);

        if(has_new_data() == 1)
        {
            ch0 = sample_data_ch0();
            ch1 = sample_data_ch1();

            printf("CH0 = %-6u CH1 = %-6u\n", ch0, ch1);
        }

        sleep(1); // Vänta 100 ms innan nästa mätning
    }
    return 0;
}