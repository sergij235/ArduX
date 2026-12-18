#!/bin/bash
set -e

MCU="atmega328p"
PORT="/dev/ttyACM0"
BAUD="115200"

echo "[1/3] Compiling..."

avr-gcc -mmcu=$MCU -Os -Isrc/FatFs -c src/FatFs/ff.c -o /tmp/ff.o

avr-g++ -mmcu=$MCU -Os -fno-exceptions -fno-rtti -DF_CPU=16000000UL \
    -Isrc -Isrc/FatFs -Isrc/vm\
    main.cpp \
    src/instructions.cpp \
    src/vm.cpp \
    src/bdincoms.cpp \
    src/shell.cpp \
    src/microsd_driver/sd.cpp \
    src/microsd_driver/spi.cpp \
    src/microsd_driver/diskio.cpp \
    /tmp/ff.o \
    -o main.elf

echo "[2/3] Creating HEX..."
avr-objcopy -O ihex -R .eeprom main.elf main.hex

echo "[3/3] Uploading..."
avrdude -p m328p -c arduino -P "$PORT" -b "$BAUD" \
    -U flash:w:main.hex:i

avr-size -C --mcu=$MCU main.elf

echo "Done!"
