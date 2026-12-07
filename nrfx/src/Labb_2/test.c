#include "ltr303.h"

int adapter_nr = 1;

int main(void)
{   
    uint16_t ch0;
    uint16_t ch1;
    int choice;

    if(init(adapter_nr) < 0)
    {
        printf("init kaboom :\n");
        return -1;
    }

    if(set_active() < 0)
    {
        printf("set_active kaboom :\n");
        return -1;
    }

    printf("LTR303 active\n");

    //Default värden
    set_gain(1);
    set_integration_time(0);
    set_measurement_rate(4);

    while(1)
    {
        // Avkommentera om det slutar funka, idk det löser alla problem på nått magiskt sätt :(
        //printf("Lux: %f\n", calculate_lux());

        print_register();

        /*sleep(1);
        int status = has_new_data();
        printf("Status: %d\n", status);
        usleep(100000); */
        
        printf("Gör ett val \n");
        printf("1: Visa sensordata\n");
        printf("2: Ändra gain\n");
        printf("3: Ändra integration time\n");
        printf("4: Ändra measurement rate\n");
        printf("5: Avsluta\n\n");
        printf("Val: ");

        scanf("%d", &choice);
        printf("\n");

        switch(choice)
        {
            case 1:
            {
                //char break_choice;
                
                while(1)
                {
                    if(has_new_data() == 1)
                    {
                        printf("Lux: %f\n", calculate_lux());
                    }

                    //printf("Tryck C för att avsluta!\n");
                    //scanf("%c", &break_choice);

                    //if (break_choice == 'c')
                    //{
                    //    break;
                    //}

                    sleep(1); // Vänta 100 ms innan nästa mätning
                }
                break;
            }   

            case 2:
            {
                uint8_t gain;
                printf("Skriv in nummer (0-6) för önskad gain: ");
                scanf("%u", &gain);
                set_gain(gain);
                break;
            }

            case 3:
            {
                uint8_t time;
                printf("Skriv in nummer (0-6) för önskad interation time: ");
                scanf("%u", &time);
                set_integration_time(time);
                break;
            }

            case 4:
            {
                uint8_t rate;
                printf("Skriv in nummer (0-7) för önskad measurement rate: ");
                scanf("%u", &rate);
                set_measurement_rate(rate);
                break;
            }
            case 5:
                return 0;
            
            default:
                printf("Ogiltig data\n");
                break;
        }
        
    }
    return 0;
}