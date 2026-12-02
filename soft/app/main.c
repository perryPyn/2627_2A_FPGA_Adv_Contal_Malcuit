#include <stdio.h>
#include <unistd.h> // for usleep

#include "altera_avalon_pio_regs.h"
#include "system.h"

#include "altera_avalon_i2c.h" // I2C

// LED
#define LED_RESET 0b0000000001
#define LED_MAX 0b1000000000
#define LOOP_WAIT 100000 // en us

// ADXL345
#define DEVID 0x00
#define I2C_ADRR 0x53
#define POWER_CTL 0x2D
#define MEASURE_MASK 0x08 // 0b00001000
#define DATA_X0 0x32
#define DATA_Z1 0x37 #define LED_RESET 0b0000000001
#define LED_MAX 0b1000000000
#define LOOP_WAIT 100000 // en us

// ADXL345
#define DEVID 0x00
#define I2C_ADRR 0x53
#define POWER_CTL 0x2D
#define MEASURE_MASK 0x08 // 0b00001000
#define DATA_X0 0x32
#define DATA_Z1 0x37

int led = LED_RESET;
uint8_t txbuffer[2];
uint8_t rxbuffer[6];
ALT_AVALON_I2C_STATUS_CODE status;
ALT_AVALON_I2C_DEV_t *dev;

int setup() {
  IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, led);

  printf("Opening Device\n");
  dev = alt_avalon_i2c_open("/dev/i2c_0");
  if (NULL == dev) {
    printf("Error: Cannot find /dev/i2c_0\n");
    return 1;
  }

  printf("Setting i2c address to 0x%x\n", I2C_ADRR);
  alt_avalon_i2c_master_target_set(dev, I2C_ADRR);

  printf("Reading DEVID\n");
  txbuffer[0] = DEVID;
  status = alt_avalon_i2c_master_tx_rx(dev, txbuffer, 1, rxbuffer, 1,
                                       ALT_AVALON_I2C_NO_INTERRUPTS);
  if (status != ALT_AVALON_I2C_SUCCESS)
    return 1;
  printf("DEVID = 0x%x\n", rxbuffer[0]);

  printf("POWER CONTROL\n");
  txbuffer[0] = POWER_CTL;
  txbuffer[1] = MEASURE_MASK;
  status =
      alt_avalon_i2c_master_tx(dev, txbuffer, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

  txbuffer[0] = POWER_CTL;
  alt_avalon_i2c_master_tx_rx(dev, txbuffer, 1, rxbuffer, 6,
                              ALT_AVALON_I2C_NO_INTERRUPTS);
  if (status != ALT_AVALON_I2C_SUCCESS)
    return 1;
  printf("POWER_CTL is 0x%x\n", rxbuffer[0]);

  return 0;
}

int loop() {
  txbuffer[0] = DATA_X0;
  status = alt_avalon_i2c_master_tx_rx(dev, txbuffer, 1, rxbuffer, 6,
                                       ALT_AVALON_I2C_NO_INTERRUPTS);
  if (status != ALT_AVALON_I2C_SUCCESS)
    return 1; // FAIL

  int16_t x, y, z;

  x = (rxbuffer[1] << 8) + rxbuffer[0];
  y = (rxbuffer[3] << 8) + rxbuffer[2];
  z = (rxbuffer[5] << 8) + rxbuffer[4];

  printf("x=%d, y=%d, z=%d\n", x, y, z);
  int16_t shift = (y / 64) + 4;

  IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, 1 << shift);

  return 0;
}

int main(void) {
  printf("Starting Bubble...\n");

  setup();

  while (1) {
    loop();
    usleep(LOOP_WAIT);
  }

  return 0;
}
