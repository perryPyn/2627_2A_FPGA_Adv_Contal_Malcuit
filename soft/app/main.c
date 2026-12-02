#include <stdio.h>
#include <unistd.h> // for usleep

#include "system.h"
#include "altera_avalon_pio_regs.h"

//#include "altera_avalon_i2c.h" // I2C

#define LOOP_WAIT 500000 // en us

int main (void)
{
	printf("Starting Chenillard...\n");

	int led = 0b0000000001;

	while(1){
		if (led >= 0b1000000000){
			led = 0b0000000001;
		}else {
			led <<= 1;
		}

		IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, led);
		printf("LED[%d]\n", led);

		usleep(LOOP_WAIT);
	}


	return 0;
}
