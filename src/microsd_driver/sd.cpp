#include "sd.h"
#include "spi.h"

static uint8_t sd_command(uint8_t cmd, uint32_t arg, uint8_t crc, uint8_t *extra, uint8_t extra_len) {
    spi_cs_low();

    spi_transfer(cmd);
    spi_transfer((uint8_t)(arg >> 24));
    spi_transfer((uint8_t)(arg >> 16));
    spi_transfer((uint8_t)(arg >> 8));
    spi_transfer((uint8_t)arg);
    spi_transfer(crc);

    uint8_t response = 0xFF;

    for (uint8_t i = 0; i < 10; i++) {
        response = spi_transfer(0xFF);

        if (!(response & 0x80)) {
            break;
        }
    }

    if (!(response & 0x80)) {
        for (uint8_t i = 0; i < extra_len; i++) {
            extra[i] = spi_transfer(0xFF);
        }
    }

    spi_cs_high();
    spi_transfer(0xFF);
    return response;
}

uint8_t sd_init() {
    uint8_t response;
    uint8_t data[4];

    spi_cs_high();

    for (uint8_t i = 0; i < 10; i++) {
        spi_transfer(0xFF);
    }

    response = 0xFF;

    for (uint8_t i = 0; i < 10; i++) {
        response = sd_command(0x40, 0, 0x95, nullptr, 0);

        if (response == 0x01) {
            break;
        }
    }

    if (response != 0x01) {
        return SD_ERROR_CMD0;
    }
    response = sd_command(0x48, 0x000001AA, 0x87, data, 4);

    if (response != 0x01) {
        return SD_ERROR_CMD8;
    }

    if (data[2] != 0x01 || data[3] != 0xAA) {
        return SD_ERROR_CMD8;
    }
    uint16_t timeout = 0;

    while (timeout++ < 60000) {
        response = sd_command(0x77, 0, 0x01, nullptr, 0);

        if (response != 0x01 && response != 0x00) {
            return SD_ERROR_ACMD41;
        }
        response = sd_command(
            0x69,
            0x40000000,
            0x01,
            nullptr,
            0
        );
        if (response == 0x00) {
            break;
        }
        if (response != 0x01) {
            return SD_ERROR_ACMD41;
        }
    }

    if (response != 0x00) {
        return SD_ERROR_ACMD41;
    }

    response = sd_command(0x7A, 0, 0x01, data, 4);

    if (response != 0x00) {
        return SD_ERROR_CMD58;
    }

    if (!(data[0] & 0x40)) {
        return SD_ERROR_NOT_SDHC;
    }

    return SD_OK;
}

uint8_t sd_read_sector(uint32_t sector, uint8_t *buffer) {
    spi_cs_low();

    spi_transfer(0x51);
    spi_transfer((uint8_t)(sector >> 24));
    spi_transfer((uint8_t)(sector >> 16));
    spi_transfer((uint8_t)(sector >> 8));
    spi_transfer((uint8_t)sector);
    spi_transfer(0x01);

    uint8_t response = 0xFF;

    for (uint8_t i = 0; i < 10; i++) {
        response = spi_transfer(0xFF);

        if (!(response & 0x80)) {
            break;
        }
    }

    if (response != 0x00) {
        spi_cs_high();
        spi_transfer(0xFF);
        return SD_READ_CMD_ERROR;
    }

    uint8_t token = 0xFF;
    uint16_t timeout = 0xFFFF;

    while (timeout--) {
        token = spi_transfer(0xFF);

        if (token != 0xFF) {
            break;
        }
    }

    if (token == 0xFF) {
        spi_cs_high();
        spi_transfer(0xFF);
        return SD_READ_TOKEN_TIMEOUT;
    }

    if (token != 0xFE) {
        spi_cs_high();
        spi_transfer(0xFF);
        return SD_READ_TOKEN_ERROR;
    }

    for (uint16_t i = 0; i < 512; i++) {
        buffer[i] = spi_transfer(0xFF);
    }

    spi_transfer(0xFF);
    spi_transfer(0xFF);

    spi_cs_high();
    spi_transfer(0xFF);

    return SD_READ_OK;
}

uint8_t sd_write_sector(uint32_t sector, const uint8_t *buffer) {
    spi_cs_low();

    spi_transfer(0x58);
    spi_transfer((uint8_t)(sector >> 24));
    spi_transfer((uint8_t)(sector >> 16));
    spi_transfer((uint8_t)(sector >> 8));
    spi_transfer((uint8_t)sector);
    spi_transfer(0x01);

    uint8_t response = 0xFF;

    for (uint8_t i = 0; i < 10; i++) {
        response = spi_transfer(0xFF);
        if (!(response & 0x80)) break;
    }

    if (response != 0x00) {
        spi_cs_high();
        spi_transfer(0xFF);
        return SD_WRITE_CMD_ERROR;
    }

    spi_transfer(0xFE);

    for (uint16_t i = 0; i < 512; i++) {
        spi_transfer(buffer[i]);
    }

    spi_transfer(0xFF);
    spi_transfer(0xFF);

    response = spi_transfer(0xFF);

    if ((response & 0x1F) != 0x05) {
        spi_cs_high();
        spi_transfer(0xFF);
        return SD_WRITE_REJECTED;
    }

    uint16_t timeout = 0xFFFF;

    while (timeout--) {
        if (spi_transfer(0xFF) == 0xFF) {
            spi_cs_high();
            spi_transfer(0xFF);
            return SD_WRITE_OK;
        }
    }

    spi_cs_high();
    spi_transfer(0xFF);

    return SD_WRITE_TIMEOUT;
}

uint8_t sd_get_sector_count(uint32_t *count) {
    uint8_t csd[16];

    spi_cs_low();

    spi_transfer(0x49);
    spi_transfer(0);
    spi_transfer(0);
    spi_transfer(0);
    spi_transfer(0);
    spi_transfer(0x01);

    uint8_t response = 0xFF;

    for (uint8_t i = 0; i < 10; i++) {
        response = spi_transfer(0xFF);
        if (!(response & 0x80)) break;
    }

    if (response != 0x00) {
        spi_cs_high();
        spi_transfer(0xFF);
        return 1;
    }

    uint16_t timeout = 0xFFFF;
    uint8_t token = 0xFF;

    while (timeout--) {
        token = spi_transfer(0xFF);
        if (token != 0xFF) break;
    }

    if (token != 0xFE) {
        spi_cs_high();
        spi_transfer(0xFF);
        return 1;
    }

    for (uint8_t i = 0; i < 16; i++) {
        csd[i] = spi_transfer(0xFF);
    }

    spi_transfer(0xFF);
    spi_transfer(0xFF);

    spi_cs_high();
    spi_transfer(0xFF);

    if ((csd[0] >> 6) != 1) {
        return 1;
    }

    uint32_t c_size =
        ((uint32_t)(csd[7] & 0x3F) << 16) |
        ((uint32_t)csd[8] << 8) |
        csd[9];

    *count = (c_size + 1UL) * 1024UL;

    return 0;
}

uint8_t sd_sync() {
    spi_cs_low();

    uint32_t timeout = 100000;

    while (timeout--) {
        if (spi_transfer(0xFF) == 0xFF) {
            spi_cs_high();
            spi_transfer(0xFF);
            return SD_WRITE_OK;
        }
    }

    spi_cs_high();
    spi_transfer(0xFF);

    return SD_WRITE_TIMEOUT;
}
