#include "boot_state.h"
#include "boot_config.h"
#include "flash_map.h"
#include "smib_network.h"

static smib_persistent_config_t runtime_config;

#define FLASH_REG_BASE      0x40023C00UL
#define FLASH_ACR           (*(volatile uint32_t *)(FLASH_REG_BASE + 0x00UL))
#define FLASH_KEYR          (*(volatile uint32_t *)(FLASH_REG_BASE + 0x04UL))
#define FLASH_SR            (*(volatile uint32_t *)(FLASH_REG_BASE + 0x0CUL))
#define FLASH_CR            (*(volatile uint32_t *)(FLASH_REG_BASE + 0x10UL))

#define FLASH_KEY1          0x45670123UL
#define FLASH_KEY2          0xCDEF89ABUL
#define FLASH_SR_BSY        (1UL << 16)
#define FLASH_SR_ERRORS     ((1UL << 7) | (1UL << 6) | (1UL << 5) | (1UL << 4) | (1UL << 1))
#define FLASH_CR_LOCK       (1UL << 31)
#define FLASH_CR_STRT       (1UL << 16)
#define FLASH_CR_SER        (1UL << 1)
#define FLASH_CR_PG         (1UL << 0)
#define FLASH_CR_SNB_SHIFT  3U
#define FLASH_CR_PSIZE_X32  (2UL << 8)
#define FLASH_CONFIG_SECTOR 4UL

static void copy_text(char *dst, unsigned dst_size, const char *src)
{
    unsigned i;

    if (dst_size == 0U) {
        return;
    }

    for (i = 0; i < (dst_size - 1U) && src[i] != '\0'; ++i) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

static void load_defaults(smib_persistent_config_t *cfg)
{
    cfg->magic = SMIB_CONFIG_MAGIC;
    cfg->version = SMIB_CONFIG_VERSION;
    cfg->boot_flag = SMIB_BOOT_FLAG_FORCE_BOOT;
    cfg->app_flag = SMIB_APP_FLAG_INVALID;
    cfg->app_crc32 = 0U;
    cfg->app_size = 0U;
    copy_text(cfg->smib_id, sizeof(cfg->smib_id), "002A004B:3233510D:32353233");
    copy_text(cfg->mac, sizeof(cfg->mac), SMIB_DEFAULT_MAC);
    copy_text(cfg->ip, sizeof(cfg->ip), SMIB_DEFAULT_IP);
    copy_text(cfg->mask, sizeof(cfg->mask), SMIB_DEFAULT_MASK);
    copy_text(cfg->gateway, sizeof(cfg->gateway), SMIB_DEFAULT_GATEWAY);
    copy_text(cfg->dns, sizeof(cfg->dns), SMIB_DEFAULT_DNS);
    copy_text(cfg->node_name, sizeof(cfg->node_name), SMIB_DEFAULT_NAME);
    copy_text(cfg->asset_number, sizeof(cfg->asset_number), SMIB_DEFAULT_ASSET);
    cfg->crc32 = 0U;
}

static const smib_persistent_config_t *flash_config(void)
{
    return (const smib_persistent_config_t *)SMIB_CONFIG_BASE;
}

static bool persistent_config_is_valid(const smib_persistent_config_t *cfg)
{
    if (cfg->magic != SMIB_CONFIG_MAGIC || cfg->version != SMIB_CONFIG_VERSION) {
        return false;
    }

    return cfg->smib_id[0] != '\0' && cfg->ip[0] != '\0';
}

void boot_state_load(smib_boot_decision_t *decision)
{
    const smib_persistent_config_t *stored = flash_config();

    if (persistent_config_is_valid(stored)) {
        runtime_config = *stored;
        decision->config_valid = true;
    } else {
        load_defaults(&runtime_config);
        decision->config_valid = false;
    }

    decision->config = runtime_config;
    decision->application_valid = flash_map_application_is_valid();
    decision->reason = SMIB_BOOT_REASON_NONE;

    if (runtime_config.boot_flag == SMIB_BOOT_FLAG_FORCE_BOOT) {
        decision->reason = SMIB_BOOT_REASON_FORCED_FLAG;
    } else if (!decision->application_valid || runtime_config.app_flag != SMIB_APP_FLAG_VALID) {
        decision->reason = SMIB_BOOT_REASON_APP_INVALID;
    }
}

bool boot_state_should_enter_bootloader(const smib_boot_decision_t *decision)
{
    return decision->reason != SMIB_BOOT_REASON_NONE;
}

void boot_state_force_bootloader(void)
{
    runtime_config.boot_flag = SMIB_BOOT_FLAG_FORCE_BOOT;
    runtime_config.app_flag = SMIB_APP_FLAG_INVALID;
}

void boot_state_mark_application_invalid(void)
{
    runtime_config.app_flag = SMIB_APP_FLAG_INVALID;
}

static void flash_wait_ready(void)
{
    while ((FLASH_SR & FLASH_SR_BSY) != 0U) {
    }
}

static void flash_unlock(void)
{
    if ((FLASH_CR & FLASH_CR_LOCK) != 0U) {
        FLASH_KEYR = FLASH_KEY1;
        FLASH_KEYR = FLASH_KEY2;
    }
}

static void flash_lock(void)
{
    FLASH_CR |= FLASH_CR_LOCK;
}

static bool flash_erase_config_sector(void)
{
    flash_wait_ready();
    FLASH_SR = FLASH_SR_ERRORS;
    FLASH_CR = (FLASH_CR & ~(0xFUL << FLASH_CR_SNB_SHIFT)) |
               FLASH_CR_SER |
               FLASH_CR_PSIZE_X32 |
               (FLASH_CONFIG_SECTOR << FLASH_CR_SNB_SHIFT);
    FLASH_CR |= FLASH_CR_STRT;
    flash_wait_ready();
    FLASH_CR &= ~FLASH_CR_SER;
    return (FLASH_SR & FLASH_SR_ERRORS) == 0U;
}

static bool flash_program_words(uint32_t address, const void *data, uint32_t bytes)
{
    const uint32_t *src = (const uint32_t *)data;
    uint32_t words = (bytes + 3U) / 4U;

    flash_wait_ready();
    FLASH_SR = FLASH_SR_ERRORS;
    FLASH_CR = (FLASH_CR & ~FLASH_CR_PSIZE_X32) | FLASH_CR_PG | FLASH_CR_PSIZE_X32;

    for (uint32_t i = 0; i < words; ++i) {
        *(volatile uint32_t *)(address + (i * 4U)) = src[i];
        flash_wait_ready();
        if ((FLASH_SR & FLASH_SR_ERRORS) != 0U) {
            FLASH_CR &= ~FLASH_CR_PG;
            return false;
        }
    }

    FLASH_CR &= ~FLASH_CR_PG;
    return true;
}

bool boot_state_save_network_config(const char *mac,
                                    const char *ip,
                                    const char *mask,
                                    const char *gateway,
                                    const char *dns,
                                    const char *node_name,
                                    const char *asset_number)
{
    copy_text(runtime_config.mac, sizeof(runtime_config.mac), mac);
    copy_text(runtime_config.ip, sizeof(runtime_config.ip), ip);
    copy_text(runtime_config.mask, sizeof(runtime_config.mask), mask);
    copy_text(runtime_config.gateway, sizeof(runtime_config.gateway), gateway);
    copy_text(runtime_config.dns, sizeof(runtime_config.dns), dns);
    copy_text(runtime_config.node_name, sizeof(runtime_config.node_name), node_name);
    copy_text(runtime_config.asset_number, sizeof(runtime_config.asset_number), asset_number);
    runtime_config.magic = SMIB_CONFIG_MAGIC;
    runtime_config.version = SMIB_CONFIG_VERSION;

    flash_unlock();
    bool ok = flash_erase_config_sector();
    if (ok) {
        ok = flash_program_words(SMIB_CONFIG_BASE, &runtime_config, sizeof(runtime_config));
    }
    flash_lock();
    return ok;
}

const char *boot_state_reason_text(smib_boot_reason_t reason)
{
    switch (reason) {
    case SMIB_BOOT_REASON_NONE:
        return "normal boot";
    case SMIB_BOOT_REASON_FORCED_FLAG:
        return "forced bootloader flag";
    case SMIB_BOOT_REASON_APP_INVALID:
        return "invalid application";
    case SMIB_BOOT_REASON_APP_CRC_INVALID:
        return "application CRC invalid";
    case SMIB_BOOT_REASON_UPDATE_REQUEST:
        return "firmware update request";
    default:
        return "unknown";
    }
}
