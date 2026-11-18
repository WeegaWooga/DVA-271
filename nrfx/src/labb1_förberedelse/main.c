#include "board_init.h"
 
int main(void)
{ 
    uarte_init();

    while (1)
    {
        sprintf(char_buffer, "Test, bing bong\r\n");
        uarte_write(char_buffer, strlen(char_buffer), &uarte_instance_1);
    }
    
} 