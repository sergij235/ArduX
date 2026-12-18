#include "ff.h"
#include "diskio.h"
#include "sd.h"
#include "vm.h"
#include <stdint.h>

static DSTATUS disk_state = STA_NOINIT;
static uint32_t sector_count = 0;

DSTATUS disk_initialize(BYTE pdrv) {
    if (pdrv != 0) {
        return STA_NOINIT;
    }

    if (!(disk_state & STA_NOINIT)) {
        return disk_state;
    }

    uint8_t result = sd_init();

    if (result != SD_OK) {
        disk_state |= STA_NOINIT;
        return disk_state;
    }

    if (sd_get_sector_count(&sector_count) != 0) {
        disk_state |= STA_NOINIT;
        return disk_state;
    }

    disk_state &= ~STA_NOINIT;
    return disk_state;
}

DSTATUS disk_status(BYTE pdrv) {
    if (pdrv != 0) {
        return STA_NOINIT;
    }

    return disk_state;
}

DRESULT disk_read(
    BYTE pdrv,
    BYTE *buff,
    LBA_t sector,
    UINT count
) {
    if (pdrv != 0 || (disk_state & STA_NOINIT)) {
        return RES_NOTRDY;
    }

    if (count == 0 || (LBA_t)(uint32_t)sector != sector) {
        return RES_PARERR;
    }

    uint32_t start = (uint32_t)sector;

    if (start >= sector_count ||
        count > sector_count - start) {
        return RES_PARERR;
    }

    for (UINT i = 0; i < count; i++) {
        if (sd_read_sector(start + i, buff + (i * 512)) != SD_READ_OK) {
            sys_uart_print("SD READ FAILED\r\n");
            return RES_ERROR;
        }
    }

    return RES_OK;
}

DRESULT disk_write(
    BYTE pdrv,
    const BYTE *buff,
    LBA_t sector,
    UINT count
) {
    if (pdrv != 0 || (disk_state & STA_NOINIT)) {
        return RES_NOTRDY;
    }

    if (count == 0 || (LBA_t)(uint32_t)sector != sector) {
        return RES_PARERR;
    }

    uint32_t start = (uint32_t)sector;

    if (start >= sector_count ||
        count > sector_count - start) {
        return RES_PARERR;
    }

    for (UINT i = 0; i < count; i++) {
        if (sd_write_sector(start + i, buff + (i * 512)) != SD_WRITE_OK) {
            return RES_ERROR;
        }
    }

    return RES_OK;
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff) {
    if (pdrv != 0 || (disk_state & STA_NOINIT)) {
        return RES_NOTRDY;
    }

    switch (cmd) {
        case CTRL_SYNC:
            return sd_sync() == SD_WRITE_OK ? RES_OK : RES_ERROR;

        case GET_SECTOR_COUNT:
            *(LBA_t*)buff = sector_count;
            return RES_OK;

        case GET_SECTOR_SIZE:
            *(WORD*)buff = 512;
            return RES_OK;

        case GET_BLOCK_SIZE:
            *(DWORD*)buff = 1;
            return RES_OK;

        default:
            return RES_PARERR;
    }
}