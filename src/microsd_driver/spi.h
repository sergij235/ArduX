#pragma once
#include <stdint.h>

void spi_init();
uint8_t spi_transfer(uint8_t data);
void spi_end();

void spi_cs_low();
void spi_cs_high();