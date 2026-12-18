#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <stdint.h>
#include <util/atomic.h>
#include <string.h>
#include "src/instructions.h"
#include "src/microsd_driver/spi.h"
#include "src/microsd_driver/sd.h"
#include "src/FatFs/ff.h"
#include "src/bdincoms.h"
#include "src/shell.h"
#include <avr/wdt.h>

uint8_t reset_cause __attribute__((section(".noinit")));

void capture_reset_cause(void) __attribute__((naked))
__attribute__((section(".init3")));

void capture_reset_cause(void) {
    reset_cause = MCUSR;
    MCUSR = 0;
    wdt_disable();
}

char input[64];
uint8_t input_pos = 0;
bool command_ready = false;
#define F_CPU 16000000UL
FATFS fs;

bool uart_available() {
    return UCSR0A & (1 << RXC0);
}

void uart_init() {
    UBRR0H = 0;
    UBRR0L = 103; // 9600 baud 16 MHz

    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

char uart_read() {
    return UDR0;
}

void uart_write(char data) {
    while (!(UCSR0A & (1 << UDRE0)));

    UDR0 = data;
}

void uart_print(const char* str) {
    while (*str) {
        uart_write(*str++);
    }
}

void uart_update() {
    if (!uart_available()) return;

    char c = uart_read();

    if (c == '\r' || c == '\n') {
        if (input_pos > 0) {
            input[input_pos] = '\0';
            command_ready = true;
            uart_print("\r\n");
        }
        return;
    }

    if (c == 8 || c == 127) {
        if (input_pos > 0) {
            input_pos--;
            uart_print("\b \b");
        }
        return;
    }

    if (input_pos < sizeof(input) - 1 && c >= 32 && c <= 126) {
        input[input_pos++] = c;
        uart_write(c);
    }
}
void uart_print_hex(uint8_t value) {
    const char hex[] = "0123456789ABCDEF";

    uart_write(hex[value >> 4]);
    uart_write(hex[value & 0x0F]);
}

int main() {
    uart_init();

    spi_init();
    sd_init();

    FRESULT result = f_mount(&fs, "", 1);
    sys_uart_print("RESET: ");

    if (reset_cause & (1 << WDRF)) sys_uart_print("WATCHDOG ");
    if (reset_cause & (1 << BORF)) sys_uart_print("BROWNOUT ");
    if (reset_cause & (1 << PORF)) sys_uart_print("POWER ");
    if (reset_cause & (1 << EXTRF)) sys_uart_print("EXTERNAL ");

    sys_uart_print("\r\n");

    if (result == FR_OK) {
        uart_print("Filesystem mounted.\r\n");
    } 
    else {
        uart_print("Filesystem mount failed: ");
        uart_write('0' + result);
        uart_print("\r\n");
    }

    uart_print("ArduLinux v0.1\r\n> ");
    while (1) {
        uart_update();

        if (command_ready) {
            shell_execute(input);

            input_pos = 0;
            input[0] = '\0';
            command_ready = false;

            uart_print("> ");
        }
    }
}
