#ifndef SMIB_BOOT_PROTO_H
#define SMIB_BOOT_PROTO_H

#include <stddef.h>

typedef void (*boot_proto_write_fn)(const char *text, void *context);

void boot_proto_print_banner(void);
void boot_proto_print_discovery(void);
void boot_proto_print_memory_map(void);
void boot_proto_print_network_config(void);
void boot_proto_print_application_config(void);
void boot_proto_enter_bootloader_mode(void);
void boot_proto_print_firmware_update_placeholder(void);
void boot_proto_handle_command(const char *command, boot_proto_write_fn write_fn, void *context);
size_t boot_proto_handle_command_to_buffer(const char *command, char *buffer, size_t buffer_size);
void boot_proto_poll_uart(void);

#endif

