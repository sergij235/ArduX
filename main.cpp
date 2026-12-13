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

volatile uint32_t ticks = 0;

char input[32];
uint8_t input_pos = 0;
bool command_ready = false;
#define F_CPU 16000000UL
uint8_t sector_buffer[512];

FATFS fs;

ISR(TIMER0_COMPA_vect) {
    ticks = ticks + 1;
}

void timer_init() {
    // CTC mode
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00);
    OCR0A = 249; //1 time per ms
    TIMSK0 = (1 << OCIE0A);
    sei();
}

void port_init(){
    DDRB |= (1 << DDB5);    // output mode for port B5 - L
    DDRD &= ~(1 << DDD2);   // D1 input
    PORTD |= (1 << PORTD2); // pull-up
}

bool uart_available() {
    return UCSR0A & (1 << RXC0);
}

bool gpio_read(){
    return !(PIND & (1 << PIND2));
}

void uart_init() {
    UBRR0H = 0;
    UBRR0L = 103; // 9600 baud 16 MHz

    UCSR0B = (1 << RXEN0) | (1 << TXEN0);
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void B5HIGH(){
    PORTB |= (1 << PORTB5); // HIGH
}

void B5LOW(){
    PORTB &= ~(1 << PORTB5); // LOW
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
    if (!uart_available() || command_ready)
        return;

    char c = uart_read();

    if (c == '\r' || c == '\n') {
        input[input_pos] = '\0';
        command_ready = true;
        uart_print("\r\n");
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

void execute_command(char* cmd) {
    char* argument = nullptr;
    char* separator = strchr(cmd, ' ');

    if (separator != nullptr) {
        *separator = '\0';
        argument = separator + 1;
    }

    if (strcmp(cmd, "help") == 0) {
        uart_print("Commands:\r\n");
        uart_print("help - command list\r\n");
        uart_print("version - system version\r\n");
        uart_print("led on/off - control LED\r\n");
    }

    else if (strcmp(cmd, "version") == 0) {
        uart_print("ArduLinux v0.0\r\n");
    }

    else if (strcmp(cmd, "led") == 0) {
        if (argument && strcmp(argument, "on") == 0) {
            B5HIGH();
            uart_print("LED ON\r\n");
        }
        else if (argument && strcmp(argument, "off") == 0) {
            B5LOW();
            uart_print("LED OFF\r\n");
        }
        else {
            uart_print("Usage: led on/off\r\n");
        }
    }

    else {
        uart_print("Unknown command\r\n");
    }
}

void uart_print_hex(uint8_t value) {
    const char hex[] = "0123456789ABCDEF";

    uart_write(hex[value >> 4]);
    uart_write(hex[value & 0x0F]);
}

int main() {
    bool hi_printed = false;

    timer_init();
    port_init();
    uart_init();

    spi_init();
    sd_init();

    FRESULT result = f_mount(&fs, "", 1);

    if (result == FR_OK) {
        uart_print("Filesystem mounted.\r\n");
    } else {
        uart_print("Filesystem mount failed: ");
        uart_write('0' + result);
        uart_print("\r\n");
    }

    uart_print("ArduLinux v0.0\r\n> ");
    while (1) {
        uart_update();

        if (command_ready) {
            execute_command(input);

            input_pos = 0;
            command_ready = false;

            uart_print("> ");
        }

        uint32_t now;

        ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
            now = ticks;
        }
        if (gpio_read()){
            B5HIGH();
            if(!hi_printed){
                hi_printed = true;
                uart_print("Button 1 pressed.\r\n");
                DIR dir;
                FILINFO info;

                FRESULT result = f_opendir(&dir, "/");

                if (result == FR_OK) {
                    while (true) {
                        result = f_readdir(&dir, &info);

                        if (result != FR_OK || info.fname[0] == '\0') {
                            break;
                        }

                        uart_print(info.fname);
                        uart_print("\r\n");
                    }

                    f_closedir(&dir);
                } else {
                    uart_print("Directory open failed.\r\n");
                }
            }
        }
        else{
            hi_printed = false;
        }
    }
}
