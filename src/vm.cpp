#include "vm.h"
#include <avr/io.h>
#include <string.h>
#include "instructions.h"

uint8_t registers[8] = {};
uint32_t ip = 0;

void sys_uart_write(uint8_t byte_data) {
    while (!(UCSR0A & (1 << UDRE0)));

    UDR0 = byte_data;
}

void sys_uart_print(const char* str) {
    while (*str) {
        sys_uart_write(*str++);
    }
}

bool vm_check_file(FIL* file, const char* filename) {
    if (file == nullptr) {
        return false;
    }

    uint8_t header[5];
    UINT bytes_read;
    
    sys_uart_print("Magic: ");
    for (uint8_t i = 0; i < 4; i++) {
        sys_uart_write(header[i]);
    }
    sys_uart_print("\r\n");

    if (f_open(file, filename, FA_READ) != FR_OK) {
        return false;
    }

    if (f_read(file, header, sizeof(header), &bytes_read) != FR_OK ||
        bytes_read != sizeof(header)) {
        f_close(file);
        return false;
    }

    if (memcmp(header, "ARUX", 4) != 0) {
        f_close(file);
        return false;
    }
    
    if (header[4] != 1) {
        f_close(file);
        return false;
    }

    return true;
}

uint8_t vm_read_byte(FIL* file, uint32_t position) {
    uint8_t byte = 0;
    UINT bytes_read;

    if (f_lseek(file, position) != FR_OK) return 0;
    if (f_read(file, &byte, 1, &bytes_read) != FR_OK) return 0;
    if (bytes_read != 1) return 0;

    return byte;
}

void vm_execute(FIL* file) {
    ip = 5; // Start execution after the header

    uint8_t opcode;
    uint8_t length;
    uint8_t args[5];

    while (true) {
        memset(args, 0, sizeof(args));

        opcode = vm_read_byte(file, ip++);
        length = instruction_get_length(opcode);

        if (length == 0 || length > 6) {
            sys_uart_print("Invalid instruction.\r\n");
            break;
        }

        for (uint8_t i = 0; i < length - 1; i++) {
            args[i] = vm_read_byte(file, ip++);
        }

        execute_instruction(
            opcode,
            args[0], args[1], args[2], args[3], args[4]
        );
    }
}