#include "shell.h"
#include <string.h>
#include "vm.h"
#include "bdincoms.h"

void shell_execute(char input[]) {
    char* command = strtok(input, " ");

    if (command == nullptr) return;

    if (strcmp(command, "help") == 0) { // help
        sys_uart_print("Available commands:\r\n");
        sys_uart_print("    ls <path> - List directory contents\r\n");
        sys_uart_print("    cat <filename> - Display file contents\r\n");
        sys_uart_print("    write <filename> <text> - Write text to a file\r\n");
        sys_uart_print("    write_hex <filename> <hex> - Write hex data to a file\r\n");
    }
    else if (strcmp(command, "run") == 0) { // run
        char* filename = strtok(nullptr, " ");

        if (filename != nullptr) {
            FIL file;

            bool valid = vm_check_file(&file, filename);

            sys_uart_print("vm_check_file: ");
            sys_uart_print(valid ? "TRUE\r\n" : "FALSE\r\n");

            if (valid) {
                vm_running = true;
                vm_execute(&file);
                f_close(&file);
            } else {
                sys_uart_print("Error: Invalid or missing file.\r\n");
            }
        } else {
            sys_uart_print("Usage: run <filename>\r\n");
        }
    }
    else if (strcmp(command, "ls") == 0) { // ls
        char* path = strtok(nullptr, " ");
        command_ls(path != nullptr ? path : "/");
    }
    else if (strcmp(command, "cat") == 0) { // cat
        char* filename = strtok(nullptr, " ");
        if (filename != nullptr) {
            command_cat(filename);
        } else {
            sys_uart_print("Usage: cat <filename>\r\n");
        }
    }
    else if (strcmp(command, "write") == 0) { // write
        char* filename = strtok(nullptr, " ");

        if (filename == nullptr) {
            sys_uart_print("Usage: write <file> <text>\r\n");
            return;
        }

        char* content = input + strlen(command) + strlen(filename) + 2;
        
        while (*content == ' ') content++;
        if (*content == '\0') {
            sys_uart_print("Usage: write <file> <text>\r\n");
            return;
        }

        command_write(filename, content);
    }
    else if (strcmp(command, "write_hex") == 0) { // write_hex
        char* filename = strtok(nullptr, " ");
        char* hex = strtok(nullptr, " ");

        if (filename == nullptr || hex == nullptr) {
            sys_uart_print("Usage: write_hex <file> <hex>\r\n");
            return;
        }

        command_write_hex(filename, hex);
    }
    else {
        sys_uart_print("Unknown command. Print help for available commands.\r\n");
    }
}