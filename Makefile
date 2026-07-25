all : flash

TARGET:=a3_fw
TARGET_MCU:=CH573 # currently only tested on ch570, ch582 and ch59x
TARGET_MCU_PACKAGE:=CH573

ADDITIONAL_C_FILES+=./utils/debug.c \
					./clk/clk_ch573.c \
					./spi/spi.c \
					./lcd/st7735s.c \
					../../../extralibs/../../../extralibs/fsusb.c

include ../../../ch32fun/ch32fun.mk

flash : cv_flash
clean : cv_clean

