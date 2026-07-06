#ifndef SMIB_CONFIG_H
#define SMIB_CONFIG_H

#include <stdint.h>

typedef enum {
    SMIB_REMOTE_MODE_CLIENT = 0,
    SMIB_REMOTE_MODE_SERVER = 1
} smib_remote_mode_t;

typedef enum {
    SMIB_REMOTE_PROTOCOL_TCP = 0,
    SMIB_REMOTE_PROTOCOL_UDP = 1
} smib_remote_protocol_t;

typedef struct {
    const char *smib_id;
    const char *mac;
    const char *ip;
    const char *mask;
    const char *gateway;
    const char *dns;
    const char *node_name;
    const char *asset_number;
    const char *card;
    uint8_t sas_address;
    uint8_t aft_enabled;
    uint8_t eft_enabled;
    uint16_t udp_port;
    uint16_t tcp_port;
    const char *remote_ip;
    const char *remote_name;
    uint16_t remote_port;
    const char *remote_path;
    smib_remote_mode_t remote_mode;
    smib_remote_protocol_t remote_protocol;
} smib_board_config_t;

typedef enum {
    SMIB_APP_MODE_SAS_CLIENT = 0
} smib_app_mode_t;

typedef struct {
    uint8_t invert_pulse;
    uint8_t invert_inhibit;
    uint16_t pulse_time_ms;
    uint16_t pause_time_ms;
    uint16_t pause_cost;
} smib_emulation_config_t;

typedef struct {
    smib_app_mode_t mode;
    smib_emulation_config_t coin_acceptor;
    smib_emulation_config_t hopper;
} smib_application_config_t;

void smib_config_load_defaults(void);
void smib_config_apply_persistent(const char *smib_id,
                                  const char *mac,
                                  const char *ip,
                                  const char *mask,
                                  const char *gateway,
                                  const char *dns,
                                  const char *node_name,
                                  const char *asset_number);
const smib_board_config_t *smib_config_get_board(void);
const smib_application_config_t *smib_config_get_application(void);

#endif
