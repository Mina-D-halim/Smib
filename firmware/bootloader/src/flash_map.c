#include "flash_map.h"
#include "boot_config.h"

#define SCB_VTOR            (*(volatile uint32_t *)0xE000ED08UL)

typedef void (*entry_fn_t)(void);

typedef struct {
    uint32_t magic;
    uint32_t image_type;
    uint32_t image_size;
    uint32_t image_crc32;
    uint32_t entry_address;
    char app_id[16];
    char version[16];
} smib_image_header_t;

static const smib_image_header_t *app_header(void)
{
    return (const smib_image_header_t *)SMIB_APPLICATION_BASE;
}

static int str_prefix_eq(const char *a, const char *b, unsigned max)
{
    unsigned i;
    for (i = 0; i < max; ++i) {
        if (b[i] == '\0') {
            return 1;
        }
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

uint32_t flash_map_crc32(const void *data, uint32_t length)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFUL;

    while (length-- != 0U) {
        crc ^= *p++;
        for (uint32_t bit = 0; bit < 8U; ++bit) {
            uint32_t mask = 0U - (crc & 1U);
            crc = (crc >> 1U) ^ (0xEDB88320UL & mask);
        }
    }

    return ~crc;
}

bool flash_map_application_is_valid(void)
{
    const smib_image_header_t *hdr = app_header();
    uint32_t stack = *(const uint32_t *)(SMIB_APPLICATION_BASE + 0x00U);
    uint32_t reset = *(const uint32_t *)(SMIB_APPLICATION_BASE + 0x04U);

    if (hdr->magic == SMIB_IMAGE_MAGIC && hdr->image_type == SMIB_IMAGE_TYPE_APPLICATION) {
        if (!str_prefix_eq(hdr->app_id, SMIB_APP_EXPECTED_ID, sizeof(hdr->app_id))) {
            return false;
        }
        if (hdr->image_size == 0U || hdr->image_size > SMIB_APPLICATION_SIZE) {
            return false;
        }
        return true;
    }

    /* Fallback for raw vector-table images without SMIB metadata. */
    if ((stack & 0x2FFE0000UL) != 0x20000000UL) {
        return false;
    }
    if (reset < SMIB_APPLICATION_BASE || reset >= (SMIB_FLASH_BASE + SMIB_FLASH_SIZE)) {
        return false;
    }
    return true;
}

void flash_map_jump_to_application(void)
{
    uint32_t app_stack = *(const uint32_t *)(SMIB_APPLICATION_BASE + 0x00U);
    uint32_t app_reset = *(const uint32_t *)(SMIB_APPLICATION_BASE + 0x04U);
    entry_fn_t app_entry = (entry_fn_t)app_reset;

    __asm volatile ("cpsid i");
    SCB_VTOR = SMIB_APPLICATION_BASE;
    __asm volatile ("msr msp, %0" :: "r" (app_stack) : );
    app_entry();
}

