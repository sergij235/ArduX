#pragma once
#include <stdint.h>
#include "vm.h"
#include <avr/pgmspace.h>
#include <string.h>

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