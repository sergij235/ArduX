#pragma once
#include <stdint.h>

#define SD_OK             0
#define SD_ERROR_CMD0     1
#define SD_ERROR_CMD8     2
#define SD_ERROR_ACMD41   3
#define SD_ERROR_CMD58    4
#define SD_ERROR_NOT_SDHC 5

#define SD_READ_OK            0
#define SD_READ_CMD_ERROR     1
#define SD_READ_TOKEN_TIMEOUT 2
#define SD_READ_TOKEN_ERROR   3

#define SD_WRITE_OK             0
#define SD_WRITE_CMD_ERROR      1
#define SD_WRITE_REJECTED       2
#define SD_WRITE_TIMEOUT        3

uint8_t sd_init();

uint8_t sd_read_sector(uint32_t sector, uint8_t *buffer);
uint8_t sd_write_sector(uint32_t sector, const uint8_t *buffer);

uint8_t sd_get_sector_count(uint32_t *count);
uint8_t sd_sync();