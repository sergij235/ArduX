#include "instructions.h"
#include "vm.h"
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <string.h>
#include "FatFs/ff.h"
#include <util/delay.h>

static FIL vm_file;
static bool vm_file_open = false;
static char vm_path[32];

volatile uint8_t* ddr_registers[3] = {
    &DDRC, &DDRB, &DDRD
};

volatile uint8_t* port_registers[3] = {
    &PORTC, &PORTB, &PORTD
};

volatile uint8_t* pin_registers[3] = {
    &PINC, &PINB, &PIND
};


void execute_nop(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {
    // Do nothing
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

void execute_pin_mode(uint8_t pin, uint8_t mode, uint8_t, uint8_t, uint8_t) {

    if (pin >= 20 || mode > 2) return;

    uint8_t port = pin_port[pin];
    uint8_t bit = pin_bit[pin];
    uint8_t mask = (1 << bit);

    if (mode == 0) {
        *ddr_registers[port] &= ~mask;
        *port_registers[port] &= ~mask;
    }
    else if (mode == 1) {
        *ddr_registers[port] |= mask;
    }
    else if (mode == 2) {
        *ddr_registers[port] &= ~mask;
        *port_registers[port] |= mask;
    }
}

void execute_pin_write(uint8_t pin, uint8_t value, uint8_t, uint8_t, uint8_t) {
    if (pin >= 20 || value > 1) return;

    uint8_t port = pin_port[pin];
    uint8_t bit = pin_bit[pin];
    uint8_t mask = (1 << bit);

    if (value)
        *port_registers[port] |= mask;
    else
        *port_registers[port] &= ~mask;
}

void execute_pin_read(uint8_t pin, uint8_t register_index, uint8_t, uint8_t, uint8_t) {
    if (pin >= 20 || register_index >= 8) return;

    uint8_t port = pin_port[pin];
    uint8_t bit = pin_bit[pin];

    registers[register_index] = (*pin_registers[port] >> bit) & 1;
}

void execute_pin_analog_read(uint8_t pin, uint8_t register_index, uint8_t, uint8_t, uint8_t) {
    if (pin < 14 || pin > 19 || register_index >= 8) return;

    uint8_t channel = pin - 14;

    ADMUX = (1 << REFS0) | channel;
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);

    ADCSRA |= (1 << ADSC);

    while (ADCSRA & (1 << ADSC));

    registers[register_index] = ADC >> 2;
}

void execute_spi_init(uint8_t cs_pin, uint8_t speed, uint8_t, uint8_t, uint8_t) {
    if (cs_pin >= 20 || speed > 3) return;

    uint8_t port = pin_port[cs_pin];
    uint8_t bit = pin_bit[cs_pin];
    uint8_t mask = (1 << bit);

    *ddr_registers[port] |= mask;
    *port_registers[port] |= mask;

    DDRB |= (1 << PB2);

    DDRB |= (1 << PB3) | (1 << PB5);
    DDRB &= ~(1 << PB4);

    SPCR = (1 << SPE) | (1 << MSTR);

    if (speed == 0) SPCR |= (1 << SPR1) | (1 << SPR0);
    else if (speed == 1) SPCR |= (1 << SPR1);
    else if (speed == 2) SPCR |= (1 << SPR0);
}

void execute_spi_transfer(uint8_t tx_register, uint8_t rx_register, uint8_t, uint8_t, uint8_t) {
    if (tx_register >= 8 || rx_register >= 8) return;

    SPDR = registers[tx_register];

    while (!(SPSR & (1 << SPIF)));

    registers[rx_register] = SPDR;
}

void execute_fs_path(uint8_t index, uint8_t value, uint8_t, uint8_t, uint8_t) {
    if (index >= sizeof(vm_path)) return;
    vm_path[index] = value;
}

void execute_fs_open(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {
    sys_uart_print("FS_OPEN: ");
    sys_uart_print(vm_path);
    sys_uart_print("\r\n");

    if (vm_file_open) {
        sys_uart_print("CLOSE OLD\r\n");
        FRESULT close_result = f_close(&vm_file);
        sys_uart_write('0' + close_result);
        sys_uart_print("\r\n");
        vm_file_open = false;
    }

    vm_path[sizeof(vm_path) - 1] = '\0';

    sys_uart_print("BEFORE OPEN\r\n");

    FRESULT result = f_open(&vm_file, vm_path, FA_READ);

    sys_uart_print("AFTER OPEN\r\n");
    sys_uart_print("f_open result: ");
    static const char hex[] = "0123456789ABCDEF";

    sys_uart_print("f_open result: 0x");
    sys_uart_write(hex[((uint8_t)result >> 4) & 0x0F]);
    sys_uart_write(hex[(uint8_t)result & 0x0F]);
    sys_uart_print("\r\n");
    sys_uart_print("\r\n");

    if (result == FR_OK) {
        vm_file_open = true;
    } else {
        vm_running = false;
    }
}
void execute_fs_read(uint8_t register_index, uint8_t, uint8_t, uint8_t, uint8_t) {
    if (!vm_file_open || register_index >= 8) {
        sys_uart_print("FS_READ INVALID\r\n");
        vm_running = false;
        return;
    }

    uint8_t byte;
    UINT bytes_read;

    FRESULT result = f_read(&vm_file, &byte, 1, &bytes_read);

    if (result != FR_OK || bytes_read != 1) {
        sys_uart_print("FS_READ STOP: ");
        sys_uart_write('0' + result);
        sys_uart_print(" BYTES: ");
        sys_uart_write('0' + bytes_read);
        sys_uart_print("\r\n");

        vm_running = false;
        return;
    }

    registers[register_index] = byte;
}

void execute_fs_close(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) {
    if (!vm_file_open) return;

    f_close(&vm_file);
    vm_file_open = false;
}

void execute_set_ip(uint8_t ip0, uint8_t ip1, uint8_t ip2, uint8_t ip3, uint8_t) {
    ip = (uint32_t)ip0
       | ((uint32_t)ip1 << 8)
       | ((uint32_t)ip2 << 16)
       | ((uint32_t)ip3 << 24);
}

void execute_if(uint8_t reg, uint8_t t0, uint8_t t1, uint8_t f0, uint8_t f1) {
    if (reg >= 8) return;

    int16_t true_offset =
        (int16_t)((uint16_t)t0 | ((uint16_t)t1 << 8));

    int16_t false_offset =
        (int16_t)((uint16_t)f0 | ((uint16_t)f1 << 8));

    ip += registers[reg] == 0 ? true_offset : false_offset;
}

void execute_inc(uint8_t reg, uint8_t, uint8_t, uint8_t, uint8_t) {
    if (reg >= 8) return;
    registers[reg]++;
}

void execute_dec(uint8_t reg, uint8_t, uint8_t, uint8_t, uint8_t) {
    if (reg >= 8) return;
    registers[reg]--;
}

void execute_delay(uint8_t low, uint8_t high, uint8_t, uint8_t, uint8_t) {
    uint16_t ms = (uint16_t)low | ((uint16_t)high << 8);

    while (ms--) {
        _delay_ms(1);
    }
}

void execute_fs_size(uint8_t reg, uint8_t, uint8_t, uint8_t, uint8_t) {
    if (!vm_file_open || reg > 4) return;

    uint32_t size = f_size(&vm_file);

    registers[reg]     = (uint8_t)(size);
    registers[reg + 1] = (uint8_t)(size >> 8);
    registers[reg + 2] = (uint8_t)(size >> 16);
    registers[reg + 3] = (uint8_t)(size >> 24);
}


const Instruction instruction_table[256] PROGMEM = {
    {1, execute_halt}, // 0x00
    {3, execute_mov}, // 0x01
    {3, execute_add}, // 0x02
    {2, execute_uart_write_byte}, // 0x03
    {3, execute_reg_in}, // 0x04
    {1, execute_nop},  // 0x05
    {3, execute_pin_mode}, // 0x06
    {3, execute_pin_write}, // 0x07
    {2, execute_pin_read},   // 0x08
    {3, execute_pin_analog_read}, // 0x09
    {3, execute_spi_init}, // 0x0A
    {3, execute_spi_transfer}, // 0x0B
    {3, execute_fs_path},   // 0x0C
    {1, execute_fs_open},   // 0x0D
    {2, execute_fs_read},   // 0x0E
    {1, execute_fs_close},   // 0x0F
    {5, execute_set_ip},     // 0x10
    {6, execute_if},         // 0x11
    {2, execute_inc},        // 0x12
    {2, execute_dec},        // 0x13
    {3, execute_delay},      // 0x14
    {2, execute_fs_size}     // 0x15
};



void execute_instruction(
    uint8_t opcode,
    uint8_t arg1,
    uint8_t arg2,
    uint8_t arg3,
    uint8_t arg4,
    uint8_t arg5
) {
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
    uint8_t len = pgm_read_byte(&instruction_table[opcode].length);

    sys_uart_print("OP=");
    sys_uart_write("0123456789ABCDEF"[opcode >> 4]);
    sys_uart_write("0123456789ABCDEF"[opcode & 0x0F]);
    sys_uart_print(" LEN=");
    sys_uart_write('0' + len);
    sys_uart_print("\r\n");

    return len;
}
