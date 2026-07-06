#include "boot_proto.h"
#include "board.h"
#include "boot_config.h"
#include "smib_config.h"
#include "boot_state.h"

static char command_buffer[512];
static unsigned command_len;

static void default_write(const char *text, void *context)
{
    (void)context;
    board_puts(text);
}

static boot_proto_write_fn active_write = default_write;
static void *active_write_context;

static void proto_puts(const char *text)
{
    active_write(text, active_write_context);
}

#define board_puts proto_puts

typedef struct {
    char *buffer;
    size_t size;
    size_t used;
} buffer_writer_t;

static void buffer_write(const char *text, void *context)
{
    buffer_writer_t *writer = (buffer_writer_t *)context;

    if (writer->size == 0U) {
        return;
    }

    while (*text != '\0' && writer->used < (writer->size - 1U)) {
        writer->buffer[writer->used++] = *text++;
    }
    writer->buffer[writer->used] = '\0';
}

static void reset_command(void)
{
    command_len = 0;
    command_buffer[0] = '\0';
}

static int streq(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (*a++ != *b++) {
            return 0;
        }
    }
    return *a == *b;
}

static void put_u16(uint16_t value)
{
    char text[6];
    unsigned index = sizeof(text);

    text[--index] = '\0';
    do {
        text[--index] = (char)('0' + (value % 10U));
        value = (uint16_t)(value / 10U);
    } while (value != 0U);

    board_puts(&text[index]);
}

static void put_u32(uint32_t value)
{
    char text[11];
    unsigned index = sizeof(text);

    text[--index] = '\0';
    do {
        text[--index] = (char)('0' + (value % 10UL));
        value /= 10UL;
    } while (value != 0UL);

    board_puts(&text[index]);
}

static void put_bool(uint8_t value)
{
    board_puts(value != 0U ? "true" : "false");
}

static void put_string_field(const char *name, const char *value, int comma)
{
    board_puts("  \"");
    board_puts(name);
    board_puts("\": \"");
    board_puts(value);
    board_puts("\"");
    board_puts(comma ? ",\n" : "\n");
}

static uint32_t hex_value(char ch)
{
    if (ch >= '0' && ch <= '9') {
        return (uint32_t)(ch - '0');
    }
    if (ch >= 'A' && ch <= 'F') {
        return (uint32_t)(ch - 'A' + 10);
    }
    if (ch >= 'a' && ch <= 'f') {
        return (uint32_t)(ch - 'a' + 10);
    }
    return 0;
}

static uint32_t parse_cid_part(const char *text, unsigned part)
{
    uint32_t value = 0;
    unsigned current_part = 0;

    while (*text != '\0' && current_part < part) {
        if (*text++ == ':') {
            ++current_part;
        }
    }

    for (unsigned i = 0; i < 8U && text[i] != '\0' && text[i] != ':'; ++i) {
        value = (value << 4U) | hex_value(text[i]);
    }

    return value;
}

static int json_get_string(const char *json, const char *name, char *out, unsigned out_size)
{
    const char *p = json;
    unsigned name_len = 0;

    while (name[name_len] != '\0') {
        ++name_len;
    }

    if (out_size == 0U) {
        return 0;
    }

    while (*p != '\0') {
        if (*p == '"') {
            ++p;
            unsigned i = 0;
            while (i < name_len && p[i] == name[i]) {
                ++i;
            }
            if (i == name_len && p[i] == '"') {
                p += i + 1U;
                while (*p == ' ' || *p == '\t' || *p == ':') {
                    ++p;
                }
                if (*p != '"') {
                    return 0;
                }
                ++p;
                i = 0;
                while (*p != '\0' && *p != '"' && i < (out_size - 1U)) {
                    out[i++] = *p++;
                }
                out[i] = '\0';
                return 1;
            }
        }
        ++p;
    }

    out[0] = '\0';
    return 0;
}

static void put_number_field(const char *name, uint32_t value, int comma)
{
    board_puts("  \"");
    board_puts(name);
    board_puts("\": ");
    put_u32(value);
    board_puts(comma ? ",\n" : "\n");
}

void boot_proto_print_banner(void)
{
    board_puts("\nSMIB bootloader\n");
    board_puts("App.ID: " SMIB_BOOT_APP_ID "\n");
    board_puts("Version: " SMIB_BOOT_VERSION "\n");
    board_puts("MCU: STM32F407VET6\n");
    board_puts("Mode: bootloader\n");
    board_puts("Commands: browse, network, appsetup, bootloader, fwupdate\n");
}

void boot_proto_print_memory_map(void)
{
    board_puts("Memory map:\n");
    board_puts("  Bootloader: 0x08000000 - 0x0800FFFF (64KB)\n");
    board_puts("  Config/NVS: 0x08010000 - 0x0801FFFF (64KB)\n");
    board_puts("  Application: 0x08020000 - 0x0807FFFF (384KB)\n");
}
void boot_proto_print_discovery(void)
{
    const smib_board_config_t *cfg = smib_config_get_board();
    uint32_t cid0 = parse_cid_part(cfg->smib_id, 0);
    uint32_t cid1 = parse_cid_part(cfg->smib_id, 1);
    uint32_t cid2 = parse_cid_part(cfg->smib_id, 2);

    board_puts("{\n");
    put_number_field("cid0", cid0, 1);
    put_number_field("cid1", cid1, 1);
    put_number_field("cid2", cid2, 1);
    put_number_field("seq", 1, 1);
    put_number_field("ts", board_millis(), 1);
    put_string_field("cmd", "browse", 1);
    put_number_field("port", 0, 1);
    put_string_field("name", cfg->node_name, 1);
    put_string_field("asset", cfg->asset_number, 1);
    put_number_field("tcp_port", cfg->tcp_port, 1);
    put_number_field("udp_port", cfg->udp_port, 1);
    put_string_field("net_ip", cfg->ip, 1);
    put_string_field("net_mask", cfg->mask, 1);
    put_string_field("net_gw", cfg->gateway, 1);
    put_number_field("flags", 1, 1);
    put_string_field("mac", cfg->mac, 1);
    put_string_field("app_id", SMIB_BOOT_APP_ID, 1);
    put_number_field("app_type", 21, 1);
    put_number_field("ver_maj", 1, 1);
    put_number_field("ver_min", 3, 1);
    put_number_field("up_time", board_millis(), 1);
    put_number_field("in_machine_balance", 0, 1);
    put_number_field("result", 0, 0);
    board_puts("}\n");
}

static void boot_proto_print_ping(void)
{
    const smib_board_config_t *cfg = smib_config_get_board();
    board_puts("{\n");
    put_number_field("cid0", parse_cid_part(cfg->smib_id, 0), 1);
    put_number_field("cid1", parse_cid_part(cfg->smib_id, 1), 1);
    put_number_field("cid2", parse_cid_part(cfg->smib_id, 2), 1);
    put_string_field("cmd", "ping", 1);
    put_number_field("up_time", board_millis(), 1);
    put_number_field("in_machine_balance", 0, 1);
    put_number_field("result", 0, 0);
    board_puts("}\n");
}

static void boot_proto_handle_setup(const char *json)
{
    const smib_board_config_t *cfg = smib_config_get_board();
    char mac[18];
    char ip[16];
    char mask[16];
    char gateway[16];
    char dns[16];
    char name[32];
    char asset[16];

    json_get_string(json, "mac", mac, sizeof(mac));
    json_get_string(json, "net_ip", ip, sizeof(ip));
    json_get_string(json, "net_mask", mask, sizeof(mask));
    json_get_string(json, "net_gw", gateway, sizeof(gateway));
    if (!json_get_string(json, "dns", dns, sizeof(dns))) {
        json_get_string(json, "server_ip", dns, sizeof(dns));
    }
    json_get_string(json, "name", name, sizeof(name));
    json_get_string(json, "asset", asset, sizeof(asset));

    if (mac[0] == '\0') { json_get_string(json, "mac", mac, sizeof(mac)); }
    if (ip[0] == '\0') { json_get_string(json, "ip", ip, sizeof(ip)); }
    if (mask[0] == '\0') { json_get_string(json, "mask", mask, sizeof(mask)); }
    if (gateway[0] == '\0') { json_get_string(json, "gateway", gateway, sizeof(gateway)); }
    if (name[0] == '\0') { json_get_string(json, "node_name", name, sizeof(name)); }

#ifdef SMIB_SAFE_HW_TEST
    board_puts("{ \"cmd\": \"setup\", \"result\": 1, \"error\": \"safe hardware test build\" }\n");
    (void)cfg;
#else
    if (mac[0] == '\0') { mac[0] = '\0'; }
    bool ok = boot_state_save_network_config(mac[0] ? mac : cfg->mac,
                                             ip[0] ? ip : cfg->ip,
                                             mask[0] ? mask : cfg->mask,
                                             gateway[0] ? gateway : cfg->gateway,
                                             dns[0] ? dns : cfg->dns,
                                             name[0] ? name : cfg->node_name,
                                             asset[0] ? asset : cfg->asset_number);
    board_puts("{ \"cmd\": \"setup\", \"result\": ");
    board_puts(ok ? "0" : "1");
    board_puts(" }\n");
    if (ok) {
        smib_config_apply_persistent(cfg->smib_id,
                                     mac[0] ? mac : cfg->mac,
                                     ip[0] ? ip : cfg->ip,
                                     mask[0] ? mask : cfg->mask,
                                     gateway[0] ? gateway : cfg->gateway,
                                     dns[0] ? dns : cfg->dns,
                                     name[0] ? name : cfg->node_name,
                                     asset[0] ? asset : cfg->asset_number);
        boot_proto_print_discovery();
    }
#endif
}

void boot_proto_print_network_config(void)
{
    const smib_board_config_t *cfg = smib_config_get_board();

    board_puts("{\n");
    put_string_field("type", "smib.network_setup", 1);
    put_string_field("mac", cfg->mac, 1);
    put_string_field("ip", cfg->ip, 1);
    put_string_field("mask", cfg->mask, 1);
    put_string_field("gateway", cfg->gateway, 1);
    put_string_field("dns", cfg->dns, 1);
    put_string_field("node_name", cfg->node_name, 1);
    put_string_field("asset", cfg->asset_number, 1);
    board_puts("  \"udp_port\": ");
    put_u16(cfg->udp_port);
    board_puts(",\n");
    board_puts("  \"tcp_port\": ");
    put_u16(cfg->tcp_port);
    board_puts(",\n");
    board_puts("  \"sas_address\": ");
    put_u16(cfg->sas_address);
    board_puts(",\n");
    board_puts("  \"aft_enabled\": ");
    put_bool(cfg->aft_enabled);
    board_puts(",\n");
    board_puts("  \"eft_enabled\": ");
    put_bool(cfg->eft_enabled);
    board_puts(",\n");
    put_string_field("remote_ip", cfg->remote_ip, 1);
    put_string_field("remote_mode", cfg->remote_mode == SMIB_REMOTE_MODE_CLIENT ? "Client" : "Server", 1);
    put_string_field("remote_protocol", cfg->remote_protocol == SMIB_REMOTE_PROTOCOL_TCP ? "TCP" : "UDP", 0);
    board_puts("}\n");
}

void boot_proto_print_application_config(void)
{
    const smib_application_config_t *cfg = smib_config_get_application();

    board_puts("{\n");
    put_string_field("type", "smib.application_setup", 1);
    put_string_field("mode", cfg->mode == SMIB_APP_MODE_SAS_CLIENT ? "SAS client" : "Unknown", 1);
    board_puts("  \"coin_acceptor\": {\n");
    board_puts("    \"invert_pulse\": ");
    put_bool(cfg->coin_acceptor.invert_pulse);
    board_puts(",\n");
    board_puts("    \"invert_inhibit\": ");
    put_bool(cfg->coin_acceptor.invert_inhibit);
    board_puts(",\n");
    board_puts("    \"pulse_time_ms\": ");
    put_u16(cfg->coin_acceptor.pulse_time_ms);
    board_puts(",\n");
    board_puts("    \"pause_time_ms\": ");
    put_u16(cfg->coin_acceptor.pause_time_ms);
    board_puts(",\n");
    board_puts("    \"pause_cost\": ");
    put_u16(cfg->coin_acceptor.pause_cost);
    board_puts("\n  },\n");
    board_puts("  \"hopper\": {\n");
    board_puts("    \"invert_pulse\": ");
    put_bool(cfg->hopper.invert_pulse);
    board_puts(",\n");
    board_puts("    \"invert_inhibit\": ");
    put_bool(cfg->hopper.invert_inhibit);
    board_puts(",\n");
    board_puts("    \"pulse_time_ms\": ");
    put_u16(cfg->hopper.pulse_time_ms);
    board_puts(",\n");
    board_puts("    \"pause_time_ms\": ");
    put_u16(cfg->hopper.pause_time_ms);
    board_puts(",\n");
    board_puts("    \"pause_cost\": ");
    put_u16(cfg->hopper.pause_cost);
    board_puts("\n  }\n");
    board_puts("}\n");
}

void boot_proto_enter_bootloader_mode(void)
{
    boot_state_force_bootloader();
    boot_state_mark_application_invalid();
    board_puts("OK bootloader\n");
    board_puts("Boot flag set to FORCE_BOOT in runtime state.\n");
    board_puts("Application marked invalid in runtime state.\n");
    board_puts("Ready for new Firmware update.\n");
    boot_proto_print_discovery();
}

void boot_proto_print_firmware_update_placeholder(void)
{
    board_puts("{\n");
    put_string_field("type", "smib.firmware_update", 1);
    put_string_field("status", "planned", 1);
    put_string_field("file_type", ".fwu", 1);
    put_string_field("note", "Real transfer protocol will be added after command capture.", 0);
    board_puts("}\n");
}

void boot_proto_handle_command(const char *command, boot_proto_write_fn write_fn, void *context)
{
    boot_proto_write_fn previous_write = active_write;
    void *previous_context = active_write_context;
    char json_cmd[16];

    active_write = write_fn != 0 ? write_fn : default_write;
    active_write_context = context;

    json_cmd[0] = '\0';
    if (command[0] == '{') {
        json_get_string(command, "cmd", json_cmd, sizeof(json_cmd));
    }

    if (streq(command, "browse") || streq(json_cmd, "browse")) {
        boot_proto_print_discovery();
    } else if (streq(command, "ping") || streq(json_cmd, "ping")) {
        boot_proto_print_ping();
    } else if (streq(json_cmd, "setup")) {
        boot_proto_handle_setup(command);
    } else if (streq(command, "network")) {
        boot_proto_print_network_config();
    } else if (streq(command, "appsetup")) {
        boot_proto_print_application_config();
    } else if (streq(command, "bootloader") || streq(json_cmd, "bootloader")) {
        boot_proto_enter_bootloader_mode();
    } else if (streq(command, "fwupdate") || streq(json_cmd, "fwupdate")) {
        boot_proto_print_firmware_update_placeholder();
    } else if (command[0] != '\0') {
        board_puts("ERR unknown command\n");
    }

    active_write = previous_write;
    active_write_context = previous_context;
}

size_t boot_proto_handle_command_to_buffer(const char *command, char *buffer, size_t buffer_size)
{
    buffer_writer_t writer;

    writer.buffer = buffer;
    writer.size = buffer_size;
    writer.used = 0U;

    if (buffer_size != 0U) {
        buffer[0] = '\0';
    }

    boot_proto_handle_command(command, buffer_write, &writer);
    return writer.used;
}

void boot_proto_poll_uart(void)
{
    int ch;
    while ((ch = board_getc_nonblocking()) >= 0) {
        if (ch == '\r' || ch == '\n') {
            command_buffer[command_len] = '\0';
            boot_proto_handle_command(command_buffer, default_write, 0);
            reset_command();
            continue;
        }

        if (command_len < (sizeof(command_buffer) - 1U)) {
            command_buffer[command_len++] = (char)ch;
        } else {
            reset_command();
            board_puts("ERR command too long\n");
        }
    }
}




