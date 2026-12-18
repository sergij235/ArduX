#include "vm.h"
#include <avr/io.h>
#include <string.h>
#include "instructions.h"

uint8_t registers[8] = {};
uint32_t ip = 0;

bool vm_running = true;

bool vm_is_running() {
    return vm_running;
}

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
    if (file == nullptr) return false;

    uint8_t header[5];
    UINT bytes_read;

    FRESULT res = f_open(file, filename, FA_READ);

    static const char hex[] = "0123456789ABCDEF";

    sys_uart_print("OPEN: 0x");
    sys_uart_write(hex[((uint8_t)res >> 4) & 0x0F]);
    sys_uart_write(hex[(uint8_t)res & 0x0F]);
    sys_uart_print("\r\n");

    if (res != FR_OK) return false;

    res = f_read(file, header, sizeof(header), &bytes_read);

    sys_uart_print("READ: ");
    sys_uart_write('0' + res);
    sys_uart_print(" BYTES: ");
    sys_uart_write('0' + bytes_read);
    sys_uart_print("\r\n");

    if (res != FR_OK || bytes_read != 5) {
        f_close(file);
        return false;
    }

    if (memcmp(header, "ARUX", 4) != 0 || header[4] != 1) {
        f_close(file);
        return false;
    }

    return true;
}
bool vm_read_error = false;

uint8_t vm_read_byte(FIL* file, uint32_t position) {
    uint8_t byte = 0;
    UINT bytes_read;

    if (f_lseek(file, position) != FR_OK ||
        f_read(file, &byte, 1, &bytes_read) != FR_OK ||
        bytes_read != 1) {
        vm_read_error = true;
        return 0;
    }

    return byte;
}

void vm_execute(FIL* file) {
    vm_running = true;
    vm_read_error = false;
    ip = 5;

    uint8_t opcode;
    uint8_t length;
    uint8_t args[5];

    while (vm_is_running()) {
        memset(args, 0, sizeof(args));

        uint32_t opcode_ip = ip;
        opcode = vm_read_byte(file, ip++);

        if (vm_read_error) {
            sys_uart_print("Unexpected EOF.\r\n");
            break;
        }

        length = instruction_get_length(opcode);

        sys_uart_print("LEN: ");
        sys_uart_write('0' + length);
        sys_uart_print("\r\n");

        if (length == 0 || length > 6) {
            sys_uart_print("Invalid instruction.\r\n");
            break;
        }

        uint32_t file_size = f_size(file);

        if (ip > file_size || (uint32_t)(length - 1) > file_size - ip) {
            sys_uart_print("Incomplete instruction.\r\n");
            break;
        }

        bool args_valid = true;

        for (uint8_t i = 0; i < length - 1; i++) {
            args[i] = vm_read_byte(file, ip++);

            if (vm_read_error) {
                args_valid = false;
                break;
            }
        }

        if (!args_valid) {
            sys_uart_print("Unexpected EOF.\r\n");
            break;
        }

        char hex[] = "0123456789ABCDEF";

        sys_uart_print("IP: ");
        sys_uart_write(hex[(opcode_ip >> 4) & 0x0F]);
        sys_uart_write(hex[opcode_ip & 0x0F]);

        sys_uart_print(" OPCODE: ");
        sys_uart_write(hex[opcode >> 4]);
        sys_uart_write(hex[opcode & 0x0F]);
        sys_uart_print("\r\n");

        execute_instruction(
            opcode,
            args[0], args[1], args[2], args[3], args[4]
        );
    }
    sys_uart_print("VM STOPPED\r\n");
}
