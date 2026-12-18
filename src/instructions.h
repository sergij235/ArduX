#pragma once
#include <stdint.h>
#include "vm.h"
#include <avr/pgmspace.h>
#include <string.h>
#include <avr/io.h>

const uint8_t pin_port[20] = {
    2, 2, 2, 2, 2, 2, 2, 2,
    1, 1, 1, 1, 1, 1,
    0, 0, 0, 0, 0, 0
};

const uint8_t pin_bit[20] = {
    0, 1, 2, 3, 4, 5, 6, 7,
    0, 1, 2, 3, 4, 5,
    0, 1, 2, 3, 4, 5
};

extern volatile uint8_t* ddr_registers[3];
extern volatile uint8_t* port_registers[3];
extern volatile uint8_t* pin_registers[3];

typedef void (*ExecuteFunction)(
    uint8_t, uint8_t, uint8_t, uint8_t, uint8_t
);

struct Instruction {
    uint8_t length;
    ExecuteFunction execute;
};

extern const Instruction instruction_table[256] PROGMEM;

void execute_instruction(
    uint8_t opcode,
    uint8_t arg1 = 0,
    uint8_t arg2 = 0,
    uint8_t arg3 = 0,
    uint8_t arg4 = 0,
    uint8_t arg5 = 0
);

uint8_t instruction_get_length(uint8_t opcode);