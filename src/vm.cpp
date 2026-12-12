#include "vm.h"
#include <avr/io.h>

uint8_t registers[8] = {};

void sys_uart_write(uint8_t byte_data) {
    while (!(UCSR0A & (1 << UDRE0)));

    UDR0 = byte_data;
}