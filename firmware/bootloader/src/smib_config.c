#include "smib_config.h"
#include "smib_network.h"

static smib_board_config_t board_config;

static const smib_application_config_t application_config = {
    .mode = SMIB_APP_MODE_SAS_CLIENT,
    .coin_acceptor = {
        .invert_pulse = 1,
        .invert_inhibit = 1,
        .pulse_time_ms = 1000,
        .pause_time_ms = 1000,
        .pause_cost = 1000
    },
    .hopper = {
        .invert_pulse = 0,
        .invert_inhibit = 1,
        .pulse_time_ms = 1000,
        .pause_time_ms = 1000,
        .pause_cost = 1000
    }
};

void smib_config_load_defaults(void)
{
    board_config.smib_id = "002A004B:3233510D:32353233";
    board_config.mac = SMIB_DEFAULT_MAC;
    board_config.ip = SMIB_DEFAULT_IP;
    board_config.mask = SMIB_DEFAULT_MASK;
    board_config.gateway = SMIB_DEFAULT_GATEWAY;
    board_config.dns = SMIB_DEFAULT_DNS;
    board_config.node_name = SMIB_DEFAULT_NAME;
    board_config.asset_number = SMIB_DEFAULT_ASSET;
    board_config.card = "no reader";
    board_config.sas_address = 1;
    board_config.aft_enabled = 1;
    board_config.eft_enabled = 1;
    board_config.udp_port = SMIB_UDP_BROWSE_PORT;
    board_config.tcp_port = SMIB_TCP_COMMAND_PORT;
    board_config.remote_ip = "0.0.0.0";
    board_config.remote_name = "";
    board_config.remote_port = 1;
    board_config.remote_path = "";
    board_config.remote_mode = SMIB_REMOTE_MODE_CLIENT;
    board_config.remote_protocol = SMIB_REMOTE_PROTOCOL_TCP;
}

void smib_config_apply_persistent(const char *smib_id,
                                  const char *mac,
                                  const char *ip,
                                  const char *mask,
                                  const char *gateway,
                                  const char *dns,
                                  const char *node_name,
                                  const char *asset_number)
{
    smib_config_load_defaults();
    board_config.smib_id = smib_id;
    board_config.mac = mac;
    board_config.ip = ip;
    board_config.mask = mask;
    board_config.gateway = gateway;
    board_config.dns = dns;
    board_config.node_name = node_name;
    board_config.asset_number = asset_number;
}

const smib_board_config_t *smib_config_get_board(void)
{
    if (board_config.smib_id == 0) {
        smib_config_load_defaults();
    }
    return &board_config;
}

const smib_application_config_t *smib_config_get_application(void)
{
    return &application_config;
}
