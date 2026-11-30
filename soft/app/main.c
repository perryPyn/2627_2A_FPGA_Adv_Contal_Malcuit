#include <stdio.h>
#include <unistd.h> // for usleep

#include "system.h"
#include "altera_avalon_pio_regs.h"

#define LOOP_WAIT 500000

int main (void)
{
	printf("Starting Chenillard...\n");

	int led = 0b000000001;

	while(1){
		if (led >= 0b100000000){
			led = 0b000000001;
		}else {
			led <<= 1;
		}

		printf("LED[%d]", led);


		usleep(LOOP_WAIT);
	}


	return 0;
}
