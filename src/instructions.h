#pragma once
#include <stdint.h>
#include "vm.h"

using ExecuteFunction = void (*)(
    uint8_t, uint8_t, uint8_t, uint8_t, uint8_t
);

struct Instruction {
    uint8_t length;
    ExecuteFunction execute;
};

extern Instruction instruction_table[256];

void execute_instruction(
    uint8_t opcode,
    uint8_t arg1,
    uint8_t arg2,
    uint8_t arg3,
    uint8_t arg4,
    uint8_t arg5
);