#include <stdio.h>
#include <unistd.h> // for usleep

#include "altera_avalon_pio_regs.h"
#include "system.h"

#include "altera_avalon_i2c.h" // I2C

#define LOOP_WAIT 500000 // en us
#define DEVID 0x00
#define I2C_ADRR 0x53

int main(void) {
  printf("Starting Chenillard...\n");

  int led = 0b0000000001;
  uint8_t txbuffer[2];
  uint8_t rxbuffer[6];
  ALT_AVALON_I2C_STATUS_CODE status;

  while (1) {
    if (led >= 0b1000000000) {
      led = 0b0000000001;
    } else {
      led <<= 1;
    }

    IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, led);

    printf("Opening Device\n");
    ALT_AVALON_I2C_DEV_t *dev = alt_avalon_i2c_open("/dev/i2c_0");
    if (NULL==dev)
    {
        printf("Error: Cannot find /dev/i2c_0\n");
        return 1;
    }

    printf("Setting i2c address to 0x%x\n", I2C_ADRR);
    alt_avalon_i2c_master_target_set(dev, I2C_ADRR);

    printf("Reading DEVID\n");
    txbuffer[0] = DEVID;
    status = alt_avalon_i2c_master_tx_rx(dev, txbuffer, 1, rxbuffer, 1,
                                         ALT_AVALON_I2C_NO_INTERRUPTS);
    if (status!=ALT_AVALON_I2C_SUCCESS) return 1;
    printf("DEVID = 0x%x\n", rxbuffer[0]);

    //    usleep(LOOP_WAIT);
  }

  return 0;
}
