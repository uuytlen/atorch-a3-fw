# A3 USB power meter open firmware

A3 power meter is based on CH573 chip

# Pinout

|No|Name | Function                                          |
|--|-----|---------------------------------------------------|
| 1|PA11 |BL Button                                          |
| 2|PA10 |Backlight Led drain (22Ohm resistor in series)     |
| 3|VDCID|N/A                                                |
| 4|VSW  |N/A                                                |
| 5|VCC  |N/A                                                |
| 6|PA8  |PR Button                                          |
| 7|PA9  |TR Button                                          |
| 8|PB15 |TCK                                                |
| 9|PB14 |TIO                                                |
|10|PB13 |UART1 TX (HLW8110)                                 |
|11|PB12 |UART1 RX (HLW8110)                                 |
|12|PB11 |USB D+                                             |
|13|PB10 |USB D-                                             |
|14|PB7  |UART0 TX (would be used for BLE)                   |
|15|PB4  |UART0 RX                                           |
|16|PB23 |RST, Wired to TFT RST                              |
|17|PB22 |TL Button                                          |
|18|X32MO|                                                   |
|19|X32MI|                                                   |
|20|VINTA|N/A                                                |
|21|ANT  |Grounded. BLE needs to be provided by external chip|
|22|VDCIA|N/A                                                |
|23|PA4  |AIN0, monitors USB D- through voltage divider      |
|24|PA5  |AIN1, monitors USB D+ through voltage divider      |
|25|PA15 |TFT RS                                             |
|26|PA14 |TFT SDA                                            |
|27|PA13 |TFT CLK                                            |
|28|PA12 |TFT CS                                             |
|--|-----|---------------------------------------------------|

# Periferals

* Power measurement IC: HLW8110
* Display TFT: GMT144-03
* Display driver: ST7735S



