#include <stdio.h>
#include <unistd.h> // For usleep
#include <stdint.h>

#include "system.h"
#include "altera_avalon_pio_regs.h"
#include "altera_avalon_i2c.h"

#define DEBUG 0

#define ADXL_I2C_ADDR 0x53

#define ADXL_DEVID 0x00
#define ADXL_POWER_CTL 0x2D
#define ADXL_DATA_X0 0x32

#define ADXL_POWER_CTL_MEASURE_Mask 0x08

int main (void)
{
	printf("\n==== Bubble level ====\n");

    ALT_AVALON_I2C_STATUS_CODE status;

    uint8_t txbuffer[2];
    uint8_t rxbuffer[6];

    printf("Opening /dev/i2c_0\n");
	ALT_AVALON_I2C_DEV_t *i2c_dev = alt_avalon_i2c_open("/dev/i2c_0");
    if (NULL==i2c_dev)
    {
        printf("Error: Cannot find /dev/i2c_0\n");
        return 1;
    }

    printf("Setting i2c address to 0x%02X\n", ADXL_I2C_ADDR);
    alt_avalon_i2c_master_target_set(i2c_dev,ADXL_I2C_ADDR);

    printf("Reading DEVID register\n");
    txbuffer[0] = ADXL_DEVID;
    status=alt_avalon_i2c_master_tx_rx(i2c_dev, txbuffer, 1, rxbuffer, 1, ALT_AVALON_I2C_NO_INTERRUPTS);
    if (status!=ALT_AVALON_I2C_SUCCESS) return 1;

    printf("DEVID = 0x%02X\n", rxbuffer[0]);

    printf("Writing POWER_CTL register\n");
    txbuffer[0] = ADXL_POWER_CTL;
    txbuffer[1] = ADXL_POWER_CTL_MEASURE_Mask;
    status=alt_avalon_i2c_master_tx(i2c_dev, txbuffer, 2, ALT_AVALON_I2C_NO_INTERRUPTS);
    if (status!=ALT_AVALON_I2C_SUCCESS) return 1;

    printf("Reading POWER_CTL register\n");
    txbuffer[0] = ADXL_POWER_CTL;
    status=alt_avalon_i2c_master_tx_rx(i2c_dev, txbuffer, 1, rxbuffer, 1, ALT_AVALON_I2C_NO_INTERRUPTS);
    if (status!=ALT_AVALON_I2C_SUCCESS) return 1; //FAIL

    printf("POWER_CTL = 0x%02X\n", rxbuffer[0]);

	for(;;)
	{
		for(int i = 0 ; i < 10 ; i++)
		{
	        txbuffer[0] = ADXL_DATA_X0;
	        status=alt_avalon_i2c_master_tx_rx(i2c_dev, txbuffer, 1, rxbuffer, 6, ALT_AVALON_I2C_NO_INTERRUPTS);
	        if (status!=ALT_AVALON_I2C_SUCCESS) return 1; //FAIL

#if DEBUG == 1
	        int16_t x, y, z;

	        x = (rxbuffer[1] << 8) + rxbuffer[0];
	        y = (rxbuffer[3] << 8) + rxbuffer[2];
	        z = (rxbuffer[5] << 8) + rxbuffer[4];

	        printf("x=%5d, y=%5d, z=%5d\n", x, y, z);
#else
	        int16_t y = (rxbuffer[3] << 8) + rxbuffer[2];
#endif // DEBUG == 1

	        // +/- 256 -> +/- 4 => /64
	        int16_t shift = (y / 64) + 4;

			IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, 3 << shift);
			usleep(100000);
		}
	}

	return 0;
}
