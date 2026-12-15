#pragma once
#include <stdint.h>
#include "ff.h"

extern uint8_t registers[8];
extern uint32_t ip;

extern void sys_uart_write(uint8_t arg);
extern void sys_uart_print(const char* text);

extern bool vm_check_file(FIL* file, const char* filename);
extern void vm_execute(FIL* file);
uint8_t vm_read_byte(FIL* file, uint32_t position);

extern bool vm_read_error;
extern bool vm_running;
bool vm_is_running();