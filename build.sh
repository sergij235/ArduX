#!/bin/bash
set -e

MCU="atmega328p"
PORT="/dev/ttyACM0"
BAUD="115200"

echo "[1/3] Compiling..."
avr-g++ -mmcu=$MCU -Os -fno-exceptions -fno-rtti \
    main.cpp \
    src/instructions.cpp \
    src/vm.cpp \
    -o main.elf

echo "[2/3] Creating HEX..."
avr-objcopy -O ihex -R .eeprom main.elf main.hex

echo "[3/3] Uploading..."
avrdude -p m328p -c arduino -P "$PORT" -b "$BAUD" \
    -U flash:w:main.hex:i

echo "Done!"