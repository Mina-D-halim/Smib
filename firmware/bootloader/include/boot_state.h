#ifndef SMIB_BOOT_STATE_H
#define SMIB_BOOT_STATE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t boot_flag;
    uint32_t app_flag;
    uint32_t app_crc32;
    uint32_t app_size;
    char smib_id[32];
    char mac[18];
    char ip[16];
    char mask[16];
    char gateway[16];
    char dns[16];
    char node_name[32];
    char asset_number[16];
    uint32_t crc32;
} smib_persistent_config_t;

typedef enum {
    SMIB_BOOT_REASON_NONE = 0,
    SMIB_BOOT_REASON_FORCED_FLAG,
    SMIB_BOOT_REASON_APP_INVALID,
    SMIB_BOOT_REASON_APP_CRC_INVALID,
    SMIB_BOOT_REASON_UPDATE_REQUEST
} smib_boot_reason_t;

typedef struct {
    smib_persistent_config_t config;
    bool config_valid;
    bool application_valid;
    smib_boot_reason_t reason;
} smib_boot_decision_t;

void boot_state_load(smib_boot_decision_t *decision);
bool boot_state_should_enter_bootloader(const smib_boot_decision_t *decision);
void boot_state_force_bootloader(void);
void boot_state_mark_application_invalid(void);
bool boot_state_save_network_config(const char *mac,
                                    const char *ip,
                                    const char *mask,
                                    const char *gateway,
                                    const char *dns,
                                    const char *node_name,
                                    const char *asset_number);
const char *boot_state_reason_text(smib_boot_reason_t reason);

#endif
