#include "instructions.h"
#include "vm.h"

void execute_nop(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {
}

void execute_add(uint8_t a, uint8_t b, uint8_t, uint8_t, uint8_t) {
    if (a >= 8 || b >= 8) return;
    registers[a] += registers[b];
}

void execute_mov(uint8_t a, uint8_t b, uint8_t, uint8_t, uint8_t) {
    if (a >= 8 || b >= 8) return;
    registers[a] = registers[b];
}

void execute_uart_write_byte(uint8_t a, uint8_t, uint8_t, uint8_t, uint8_t) {
    sys_uart_write(registers[a]);
}

void execute_reg_in(uint8_t a, uint8_t num, uint8_t, uint8_t, uint8_t) {
    if (a >= 8) return;
    registers[a] = num;
}

void execute_halt(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {
    vm_running = false;
}

const Instruction instruction_table[256] PROGMEM = {
    {1, execute_halt}, // 0x00
    {3, execute_mov}, // 0x01
    {3, execute_add}, // 0x02
    {2, execute_uart_write_byte}, // 0x03
    {3, execute_reg_in}, // 0x04
    {1, execute_nop}   // 0x05
};

void execute_instruction(
    uint8_t opcode,
    uint8_t arg1,
    uint8_t arg2,
    uint8_t arg3,
    uint8_t arg4,
    uint8_t arg5
) {
    vm_running = true;
    Instruction instruction;

    memcpy_P(
        &instruction,
        &instruction_table[opcode],
        sizeof(Instruction)
    );

    if (instruction.execute != nullptr) {
        instruction.execute(
            arg1, arg2, arg3, arg4, arg5
        );
    }
}

uint8_t instruction_get_length(uint8_t opcode) {
    Instruction instruction;

    memcpy_P(
        &instruction,
        &instruction_table[opcode],
        sizeof(Instruction)
    );

    return instruction.length;
}
