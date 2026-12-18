#include "bdincoms.h"
#include "ff.h"
#include <string.h>

void command_ls(const char* path) {
    FRESULT res;
    FILINFO fno;
    DIR dir;

    sys_uart_print("Path: [");
    sys_uart_print(path);
    sys_uart_print("]\r\n");

    res = f_opendir(&dir, path);
    if (res != FR_OK) {
        sys_uart_print("Failed to open directory: ");
        sys_uart_print("f_opendir error: ");
        sys_uart_write('0' + (uint8_t)res / 10);
        sys_uart_write('0' + (uint8_t)res % 10);
        sys_uart_print("\r\n");
        sys_uart_print("\r\n");
        return;
    }

    while (true) {
        res = f_readdir(&dir, &fno);
        if (res != FR_OK || fno.fname[0] == 0) {
            break;
        }

        sys_uart_print(fno.fname);
        sys_uart_print("\r\n");
    }

    f_closedir(&dir);
}

void command_cat(const char* path) {
    FIL file;
    FRESULT res;
    UINT bytes_read;
    char buffer[32];

    res = f_open(&file, path, FA_READ);

    if (res != FR_OK) {
        sys_uart_print("Cannot open file.\r\n");
        return;
    }

    do {
        res = f_read(&file, buffer, sizeof(buffer), &bytes_read);

        if (res != FR_OK) {
            sys_uart_print("Read error.\r\n");
            break;
        }
        for (UINT i = 0; i < bytes_read; i++) {
            sys_uart_write(buffer[i]);
        }
        sys_uart_print("\r\n");

    } while (bytes_read > 0);

    f_close(&file);
}

void command_write(const char* filename, const char* content) {
    FIL file;
    FRESULT res;
    UINT bytes_written;

    res = f_open(&file, filename, FA_WRITE | FA_CREATE_ALWAYS);

    if (res != FR_OK) {
        sys_uart_print("Cannot open file for writing.\r\n");
        return;
    }

    UINT length = strlen(content);

    res = f_write(&file, content, length, &bytes_written);

    if (res != FR_OK || bytes_written != length) {
        sys_uart_print("Write error.\r\n");
    } else {
        sys_uart_print("File written successfully.\r\n");
    }

    f_close(&file);
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

void command_write_hex(const char* filename, const char* hex) {
    FIL file;
    FRESULT res;
    UINT bytes_written;

    res = f_open(&file, filename, FA_WRITE | FA_CREATE_ALWAYS);

    if (res != FR_OK) {
        sys_uart_print("Cannot create file.\r\n");
        return;
    }

    while (*hex != '\0') {
        while (*hex == ' ') hex++;

        if (*hex == '\0') break;

        int high = hex_value(*hex++);
        int low = hex_value(*hex++);

        if (high < 0 || low < 0) {
            sys_uart_print("Invalid HEX data.\r\n");
            f_close(&file);
            return;
        }

        uint8_t byte = (high << 4) | low;

        res = f_write(&file, &byte, 1, &bytes_written);

        if (res != FR_OK || bytes_written != 1) {
            sys_uart_print("Write error.\r\n");
            f_close(&file);
            return;
        }
    }

    f_close(&file);
    sys_uart_print("HEX written successfully.\r\n");
}
