#include "shell.h"
#include <string.h>
#include "vm.h"

void shell_execute(char input[]) {
    char* command = strtok(input, " ");

    if (command == nullptr) return;

    if (strcmp(command, "ls") == 0) { // ls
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
    else {
        sys_uart_print("Unknown command.\r\n");
    }
}