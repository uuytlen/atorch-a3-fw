# A3 USB power meter custom open firmware

atorch A3 power meter is based on CH573 chip. Its easy to flash it through USB
without any extra tools. The BOOT pin is wired to the *lower right* button on 
the device.

So after accidentaly wiping stock firmware on my unit, I decided to implement
my own firmware using ch32fun. No reverse engineering (flash is read protected
and I completely wiped it on my unit), no proprietary blobs, just pure open source!

![USB meter photo](./static/a3-meter-photo.jpg)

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

# Peripherals

* Power measurement IC: HLW8110
* Display TFT: GMT144-03
* Display driver: ST7735S

# HLW8110

### Regs of interest

* 0x00 SYSCON
    - ADC3ON = 1
    - ADC{2|3}ON = 1
    - PGAI{A|B} (max 800mV drop/PGA level!)
    - PGAU
* 0x01 EMUCON 
    - Pmode = 0b10
    - DC_MODE = 1
    - HPF{U,IA,IB}OFF = 1
* 0x13 EMUCON2
    - DOTPSEL - ???
    - DUPSEL - update freq (3.4 - 27.3 Hz)
    - PfactorEN = 0
    - WaveEn = 1
    - OverEN - overload detection. nedded?
    - PeakEN - peak detection
    - VrefSel = 1 for internal 1.25V ref
* 0x10 IBGain -> current measurement calibration
* 0x14-0x16 DCU/DCI{A,B} -> DC offset calibration
* 0x17-0x18 SAGCYC/SYSLVL -> voltage sag detection values
* 0x19-0x1c OVLVL... -> overload detection cfg
* 0x23 Ufreq -> u16 fundamental freq measure, bandwidth = 250Hz, repr: CLKI/8/Ufreq
* 0x28|0x29 E_P{A|B} -> active power u24
* 0x2c-0x2e Power{A,B,S} -> Average Power s32
* 0x2f EMUStatus
    - Channel_sel - 1 for B, def 0
    - REVP{A,B} - reverse power detection
* 0x30-0x32 Peak{A,B,U} -> peak register
* 0x33-0x35 Instant{IA,IB,U} -> instant reading, upd freq 6991Hz, 24bit
* 0x3c-0x3d Power{P,S} -> instant power 32bit
* 0x41 IE -> Interrupt Enable
* 0x41 IF -> interrupt flags, p54
* 0x42 RIF -> Other interrupt flag reg?
* 0x44 RDATA -> last read data buffer
* 0x45 WDATA -> last 2bytes written
* 0x70-0x77 Calibration coefficient registers, p57

