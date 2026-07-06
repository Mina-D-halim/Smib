#ifndef SMIB_TCP_COMMAND_SERVER_H
#define SMIB_TCP_COMMAND_SERVER_H

#include <stdint.h>

void tcp_command_server_init(void);
void tcp_command_server_poll(void);
uint8_t tcp_command_server_is_ready(void);

#endif
