#include "tcp_command_server.h"
#include "board.h"
#include "smib_network.h"

static uint8_t tcp_ready;

void tcp_command_server_init(void)
{
    tcp_ready = 0U;
    (void)SMIB_TCP_COMMAND_PORT;
    board_puts("TCP command: port 30625 prepared; waiting for LwIP netif.\n");
}

void tcp_command_server_poll(void)
{
    /*
     * Future TCP commands should dispatch to dedicated command/SAS layers.
     * Do not place SAS UART handling directly in the TCP server.
     */
}

uint8_t tcp_command_server_is_ready(void)
{
    return tcp_ready;
}
