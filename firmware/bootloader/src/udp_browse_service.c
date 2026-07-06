#include "udp_browse_service.h"
#include "board.h"
#include "boot_proto.h"
#include "eth_service.h"
#include "smib_network.h"

#include "lwip/pbuf.h"
#include "lwip/sys.h"
#include "lwip/timeouts.h"
#include "lwip/udp.h"

#include <string.h>

#define UDP_COMMAND_BUFFER_SIZE     640U
#define UDP_RESPONSE_BUFFER_SIZE    768U
#define UDP_ANNOUNCE_INTERVAL_MS    2000U

static uint8_t udp_ready;
static struct udp_pcb *udp_browse_pcb;
static uint32_t last_announce_ms;

static void udp_send_discovery_to(const ip_addr_t *addr, u16_t port)
{
    char response[UDP_RESPONSE_BUFFER_SIZE];
    struct pbuf *reply = NULL;
    size_t response_len = 0U;

    if ((udp_browse_pcb == NULL) || (addr == NULL))
    {
        return;
    }

    response_len = boot_proto_handle_command_to_buffer("{\"cmd\":\"browse\"}", response, sizeof(response));
    if ((response_len == 0U) || (response_len >= sizeof(response)))
    {
        return;
    }

    reply = pbuf_alloc(PBUF_TRANSPORT, (u16_t)response_len, PBUF_RAM);
    if (reply == NULL)
    {
        return;
    }

    (void)pbuf_take(reply, response, (u16_t)response_len);
    (void)udp_sendto(udp_browse_pcb, reply, addr, port);
    board_trace_mark(0x00000430U);
    board_puts("UDP_TX\n");
    pbuf_free(reply);
}

static void udp_browse_recv(void *arg,
                            struct udp_pcb *pcb,
                            struct pbuf *packet,
                            const ip_addr_t *sender_addr,
                            u16_t sender_port)
{
    char command[UDP_COMMAND_BUFFER_SIZE];
    char response[UDP_RESPONSE_BUFFER_SIZE];
    struct pbuf *reply = NULL;
    u16_t copy_len = 0U;
    size_t response_len = 0U;

    (void)arg;

    if ((pcb == NULL) || (packet == NULL) || (sender_addr == NULL))
    {
        if (packet != NULL)
        {
            pbuf_free(packet);
        }
        return;
    }

    copy_len = packet->tot_len;
    board_trace_mark(0x00000420U);
    board_puts("UDP_RX\n");
    if (copy_len >= UDP_COMMAND_BUFFER_SIZE)
    {
        copy_len = (u16_t)(UDP_COMMAND_BUFFER_SIZE - 1U);
    }

    (void)memset(command, 0, sizeof(command));
    (void)pbuf_copy_partial(packet, command, copy_len, 0);
    command[copy_len] = '\0';

    response_len = boot_proto_handle_command_to_buffer(command, response, sizeof(response));
    if ((response_len > 0U) && (response_len < sizeof(response)))
    {
        reply = pbuf_alloc(PBUF_TRANSPORT, (u16_t)response_len, PBUF_RAM);
        if (reply != NULL)
        {
            (void)pbuf_take(reply, response, (u16_t)response_len);
            (void)udp_sendto(pcb, reply, sender_addr, sender_port);
            board_trace_mark(0x00000430U);
            board_puts("UDP_TX\n");
            pbuf_free(reply);
        }
    }

    pbuf_free(packet);
}

void udp_browse_service_init(void)
{
    udp_ready = 0U;
    board_trace_mark(0x00000400U);
    board_puts("UDP browse: binding port 30624.\n");

    if (eth_service_is_ready() == 0U)
    {
        return;
    }

    udp_browse_pcb = udp_new();
    if (udp_browse_pcb == NULL)
    {
        board_puts("UDP_NEW_FAIL\n");
        board_trace_mark(0x0000040EU);
        return;
    }

    if (udp_bind(udp_browse_pcb, IP_ADDR_ANY, SMIB_UDP_BROWSE_PORT) != ERR_OK)
    {
        board_puts("UDP_BIND_FAIL\n");
        board_trace_mark(0x0000040FU);
        udp_remove(udp_browse_pcb);
        udp_browse_pcb = NULL;
        return;
    }

    udp_recv(udp_browse_pcb, udp_browse_recv, NULL);
    udp_ready = 1U;
    board_trace_mark(0x00000410U);
    board_puts("UDP_BOUND_30624\n");
}

void udp_browse_service_poll(void)
{
    uint32_t now = sys_now();

    if ((udp_ready == 0U) || (eth_service_is_ready() == 0U))
    {
        return;
    }

    if ((now - last_announce_ms) >= UDP_ANNOUNCE_INTERVAL_MS)
    {
        last_announce_ms = now;
        udp_send_discovery_to(IP_ADDR_BROADCAST, SMIB_UDP_BROWSE_PORT);
    }
}

uint8_t udp_browse_service_is_ready(void)
{
    return udp_ready;
}
