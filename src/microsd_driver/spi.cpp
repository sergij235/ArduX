#include "spi.h"
#include <avr/io.h>

uint8_t spi_transfer(uint8_t data) {
    SPDR = data;

    while (!(SPSR & (1 << SPIF)));

    return SPDR;
}

void spi_end() {
    SPCR &= ~(1 << SPE);
}

//PB1 is D9
//PB2 is D10

void spi_cs_low() {
    PORTB &= ~(1 << PB1);
}

void spi_cs_high() {
    PORTB |= (1 << PB1);
}

void spi_init() {
    DDRB |= (1 << PB3) | (1 << PB5) | (1 << PB1);
    DDRB &= ~(1 << PB4);

    PORTB |= (1 << PB1);

    SPCR = (1 << SPE) | (1 << MSTR) |
           (1 << SPR1) | (1 << SPR0);
}