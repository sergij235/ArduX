#pragma once
#include <stdint.h>

extern uint8_t registers[8];
extern void sys_uart_write(uint8_t arg);
void sys_uart_print(const char* text);