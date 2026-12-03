# FPGA-adv

## Organisation

On commence par organiser notre répertoire :

``` bash tree -d -L 1
.
├── assets
├── rtl
├── sim
├── soft
├── sopc
└── synt
```

- assets : Contiens les ressources du README,
- rtl : Contiens les codes VHDL et Verilog,
- synt : Le projet Quartus pour la synthèse,
- sim : Les fichiers de simulation Modelsim,
- sopc : La configuration du soft-processeur,
- soft : Le code C exécuté par le soft-processeur.

## Création du SOPC

Nous allons configurer notre micro-contrôleur : ce sera un Nios-V avec un module jtag uart et un PIO

On obtient dans Platform Designer :
![Platform Designer](assets/platformdesigner.png)

On peut ensuite retourner dans Quartus, où on instantie notre micro-contrôleur :
```tp_nios_v.vhd
  nios0 : entity nios.nios
    port map (
        clk_clk                          => i_clk,
        reset_reset_n                    => i_rst_n,
        pio_0_external_connection_export => o_led,
    );
```

##  Création du projet soft

On doit ensuite créer le code c qui viendra dans notre micro-contrôleur.
Après avoir importé l'`app` et la `bsp` dans ==RiscFree==, nous pouvons coder un simple `Hello World` pour vérifier que tout fonctionne :

```main.c
#include <stdio.h>

int main (void)
{
	printf("Hello, world!\n");

	return 0;
}
```

Après avoir compilé et configurer le debugger, on se connecte avec le terminal ==juart== :
![Hello World](assets/helloworld.png)

On récupère le message de notre micro-contrôleur !

## Chenillard

On cherche maintenant à contrôller le bandeau de LEDs de notre carte.
Nous allons pour cela faire un chenillard.

Nous avons décider de représenter nos LEDs par un nombre binaire représentant l'état de chaques LED :
```main.c
#define LOOP_WAIT 500000
#define LED_RESET 0b0000000001
#define LED_MAX 0b1000000000
```

```main.c
  while (1) {
    if (led >= LED_MAX) {
      led = LED_RESET;
    } else {
      led <<= 1;
    }

    IOWR_ALTERA_AVALON_PIO_DATA(PIO_0_BASE, led);
    printf("LED[%d]\n", led);

    usleep(LOOP_WAIT);
  }
```

D'une part on récupère la led qui est actuellement sélectionnée dans le terminal :
![Debugger](assets/chenillardterm.png)

On peut aussi voir la led se déplacer de haut en bas :
| État | Temps |
| --- | --- |
| ![led1](assets/led1.png) | (a) T=0.0s |
| ![led2](assets/led2.png) | (b) T=0.5s |
| ![led3](assets/led3.png) | (c) T=1.0s |
| ![led4](assets/led4.png) | (d) T=1.5s |
| ![led5](assets/led5.png) | (e) T=2.0s |
| ![led6](assets/led6.png) | (f) T=2.5s |
| ![led7](assets/led7.png) | (g) T=3.0s |
| ![led8](assets/led8.png) | (h) T=3.5s |
| ![led9](assets/led9.png) | (i) T=4.0s |
| ![led10](assets/led10.png) | (j) T=4.5s |


## Petit projet

### Ajout de l'I²C

On commence par établir la liaison I²C entre notre micro-contrôleur et le capteur.
On ajoute le module sur Platform Designer :
![Ajout du module I²C](assets/plds-i2c.png)

Puis on ajoute les signaux `master` et `slave` au code vhdl :
```tp_nios_v.vhd
    io_i2c_scl  : inout  std_logic;
    io_i2c_sda : inout std_logic;

    o_i2c_ncs : out std_logic;
    o_i2c_sdo : out std_logic;
```

### Ajout de l'accéléromètre ADXL345

Afin de tester la bonne intégration de l'I²C, nous allons tenter de lire le registre `DEVID`.
On commence par récupérer l'adresse du capteur dans la documentation :
![Adresse du capteur](assets/0x53.png)
Ainsi que le device dans celle d'Altera :
![Device](assets/open.png)
![Communication avec l'accéléromètre](assets/adresse.png)

Puis on adapte de le code :
```main.c
#define DEVID 0x00
#define I2C_ADRR 0x53

int setup(){
      ...
	  printf("Opening Device\n");
	  dev = alt_avalon_i2c_open("/dev/i2c_0");

      ...
	  alt_avalon_i2c_master_target_set(dev, I2C_ADRR);

	  printf("Reading DEVID\n");
	  txbuffer[0] = DEVID;
	  status = alt_avalon_i2c_master_tx_rx(dev, txbuffer, 1, rxbuffer, 1,
	                                       ALT_AVALON_I2C_NO_INTERRUPTS);
	  if (status != ALT_AVALON_I2C_SUCCESS)
	    return 1;
	  printf("DEVID = 0x%x\n", rxbuffer[0]);

	  return 0;
}
```

On récupère dans le terminal juart :
![DEVID](assets/devid.png)

Il faut maintenant démarrer l'accéléromètre : on écrit `1` dans le bit `Measure` du registre `POWER_CTL` que nous retrouvons dans la documentation :
![Registre](assets/powercontrol.png)
```main.c
#define POWER_CTL 0x2D
#define MEASURE_MASK 0x08 // 0b00001000

uint8_t txbuffer[2];
uint8_t rxbuffer[6];

...
int setup(){
    ...
    printf("POWER CONTROL\n");
    txbuffer[0] = POWER_CTL;
    txbuffer[1] = MEASURE_MASK;
    status =
      alt_avalon_i2c_master_tx(dev, txbuffer, 2, ALT_AVALON_I2C_NO_INTERRUPTS);

    txbuffer[0] = POWER_CTL;
    alt_avalon_i2c_master_tx_rx(dev, txbuffer, 1, rxbuffer, 6,
                              ALT_AVALON_I2C_NO_INTERRUPTS);

    if (status != ALT_AVALON_I2C_SUCCESS) return 1;
    printf("POWER_CTL is 0x%x", rxbuffer[0]);

    return 0;
}
```

Avec un peu de mise en forme, on peut maintenant lire les données capturées par l'accéléromètre :
![Réception des données](assets/bubble.png)

En utilisant un `shift` valant la valeur normalisée de l'angle :
```main.c
int loop(){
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
```

On obtient notre niveau à bulle :
![Niveau à bulle](assets/niv-bul.gif)

## Retour à l'écran magique

Nous avons commencé l'intégration du controlleur HDMI dans le projet mais nous avons manqué de temps pour le mener à bout

## Conclusion

Ce TP nous a permis de prendre en main le soft-processeur Nios-V, de sa configuration matérielle sous Platform Designer jusqu'au pilotage de périphériques en C pour réaliser un niveau à bulle fonctionnel.

---
## Annexe

### Liens

- [datasheet ADXL345](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl345.pdf)
- [Documentation librairie Avalon](https://docs.altera.com/r/docs/683130/26.1.1/embedded-peripherals-ip-user-guide/programming-model?tocId=Kxfwd0LUVGpz_LcpJlVEYQ)
