#include "eth_service.h"
#include "board.h"
#include "board_pinmap.h"
#include "smib_network.h"
#include "smib_lwipif.h"
#include "tcp_command_server.h"
#include "udp_browse_service.h"

#include "lwip/init.h"
#include "lwip/ip_addr.h"
#include "lwip/netif.h"
#include "lwip/sys.h"
#include "lwip/timeouts.h"
#include "netif/ethernet.h"

#include "stm32f4xx_hal.h"

#include <string.h>

#define LAN8720_PHY_BSR_REG        0x01U
#define LAN8720_PHY_ID1_REG        0x02U
#define LAN8720_PHY_ID2_REG        0x03U
#define LAN8720_PHY_BSR_LINK_UP    0x0004U
#define SMIB_ETH_DIAG_TYPE         0x88B5U
#define SMIB_ETH_DIAG_INTERVAL_MS  1000U
#define SMIB_ETH_DIAG_FRAME_LEN    60U
#define SMIB_ETH_PHY_SETTLE_MS     500U
#define SMIB_ETH_INIT_RETRIES      20U
#define SMIB_ETH_RETRY_DELAY_MS    100U
#define SMIB_ETH_BUSY_WAIT_1MS     16000U

#ifndef SMIB_HWTEST_ETH_DIAG_LEVEL
#define SMIB_HWTEST_ETH_DIAG_LEVEL 0
#endif

static uint8_t eth_ready;
static uint8_t eth_phy_addr = 0xFFU;
static uint8_t smib_mac_addr[6] = {0x10U, 0x20U, 0x30U, 0x2CU, 0x63U, 0x76U};

static ETH_HandleTypeDef smib_eth;
static ETH_DMADescTypeDef smib_dma_rx_desc[ETH_RX_DESC_CNT] __attribute__((aligned(4)));
static ETH_DMADescTypeDef smib_dma_tx_desc[ETH_TX_DESC_CNT] __attribute__((aligned(4)));
static struct netif smib_netif;
static uint8_t eth_started;
static uint32_t last_raw_diag_ms;

static void eth_busy_wait_ms(uint32_t ms)
{
    while (ms-- != 0U)
    {
        for (volatile uint32_t i = 0U; i < SMIB_ETH_BUSY_WAIT_1MS; ++i)
        {
            __asm volatile ("nop");
        }
    }
}

static void eth_put_dec(uint32_t value)
{
    char text[11];
    unsigned index = sizeof(text);

    text[--index] = '\0';
    do
    {
        text[--index] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    board_puts(&text[index]);
}

static void eth_put_hex16(uint32_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    char text[7];

    text[0] = '0';
    text[1] = 'x';
    text[2] = digits[(value >> 12) & 0x0FU];
    text[3] = digits[(value >> 8) & 0x0FU];
    text[4] = digits[(value >> 4) & 0x0FU];
    text[5] = digits[value & 0x0FU];
    text[6] = '\0';
    board_puts(text);
}

static void eth_send_raw_diag(void)
{
    static uint8_t frame[SMIB_ETH_DIAG_FRAME_LEN] __attribute__((aligned(4)));
    ETH_TxPacketConfig tx_config;
    ETH_BufferTypeDef tx_buffer;
    const char payload[] = "SMIB_BOOT_ETH_DIAG";

    if (eth_started == 0U)
    {
        return;
    }

    (void)memset(frame, 0, sizeof(frame));
    (void)memset(&tx_config, 0, sizeof(tx_config));
    (void)memset(&tx_buffer, 0, sizeof(tx_buffer));

    frame[0] = 0xFFU;
    frame[1] = 0xFFU;
    frame[2] = 0xFFU;
    frame[3] = 0xFFU;
    frame[4] = 0xFFU;
    frame[5] = 0xFFU;
    (void)memcpy(&frame[6], smib_mac_addr, sizeof(smib_mac_addr));
    frame[12] = (uint8_t)((SMIB_ETH_DIAG_TYPE >> 8) & 0xFFU);
    frame[13] = (uint8_t)(SMIB_ETH_DIAG_TYPE & 0xFFU);
    (void)memcpy(&frame[14], payload, sizeof(payload) - 1U);

    tx_buffer.buffer = frame;
    tx_buffer.len = sizeof(frame);
    tx_buffer.next = NULL;

    tx_config.Attributes = ETH_TX_PACKETS_FEATURES_CRCPAD;
    tx_config.CRCPadCtrl = ETH_CRC_PAD_INSERT;
    tx_config.Length = sizeof(frame);
    tx_config.TxBuffer = &tx_buffer;
    tx_config.pData = NULL;

    (void)HAL_ETH_Transmit(&smib_eth, &tx_config, 20U);
}

static uint8_t eth_scan_phy(void)
{
    board_trace_mark(0x00000310U);
    board_trace_detail(0U);
    board_puts("PHY_SCAN_START\n");

    for (uint32_t addr = 0U; addr < 32U; ++addr)
    {
        uint32_t id1 = 0U;
        uint32_t id2 = 0U;

        board_trace_mark(0x00000311U);
        board_trace_detail(addr);
        if (HAL_ETH_ReadPHYRegister(&smib_eth, addr, LAN8720_PHY_ID1_REG, &id1) != HAL_OK)
        {
            continue;
        }

        board_trace_mark(0x00000312U);
        board_trace_detail((addr << 16U) | (id1 & 0xFFFFU));
        if (HAL_ETH_ReadPHYRegister(&smib_eth, addr, LAN8720_PHY_ID2_REG, &id2) != HAL_OK)
        {
            continue;
        }

        board_trace_mark(0x00000313U);
        board_trace_detail((id1 << 16U) | (id2 & 0xFFFFU));
        if ((id1 != 0x0000U) && (id1 != 0xFFFFU) && (id2 != 0x0000U) && (id2 != 0xFFFFU))
        {
            board_puts("PHY_FOUND address=");
            board_trace_mark(0x00000320U | (addr & 0xFFU));
            eth_put_dec(addr);
            board_puts(" id1=");
            eth_put_hex16(id1);
            board_puts(" id2=");
            eth_put_hex16(id2);
            board_puts("\n");
            return (uint8_t)addr;
        }
    }

    board_trace_mark(0x0000032FU);
    board_puts("PHY_NOT_FOUND\n");
    return 0xFFU;
}

static uint8_t eth_link_is_up(void)
{
    uint32_t bsr = 0U;

    if (eth_phy_addr > 31U)
    {
        return 0U;
    }

    if (HAL_ETH_ReadPHYRegister(&smib_eth, eth_phy_addr, LAN8720_PHY_BSR_REG, &bsr) != HAL_OK)
    {
        return 0U;
    }

    return ((bsr & LAN8720_PHY_BSR_LINK_UP) != 0U) ? 1U : 0U;
}

static uint8_t eth_hal_init(void)
{
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000383U);
    smib_eth.Instance = ETH;
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000384U);
    smib_eth.Init.MACAddr = smib_mac_addr;
    smib_eth.Init.MediaInterface = HAL_ETH_RMII_MODE;
    smib_eth.Init.TxDesc = smib_dma_tx_desc;
    smib_eth.Init.RxDesc = smib_dma_rx_desc;
    smib_eth.Init.RxBuffLen = ETH_RX_BUF_SIZE;
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000385U);

    /*
     * LAN8720 reset is RC-based on this board. On a free power-up the MAC can
     * reach ETH software reset before the PHY REF_CLK is stable, while ST-LINK
     * flashing naturally adds enough delay. Retry here keeps standalone boot
     * from failing only because the PHY was still settling.
     */
    board_trace_mark(0x00000381U);
    eth_busy_wait_ms(SMIB_ETH_PHY_SETTLE_MS);
    board_trace_mark(0x00000382U);
    for (uint32_t attempt = 0U; attempt < SMIB_ETH_INIT_RETRIES; ++attempt)
    {
        board_trace_runtime_snapshot();
        board_trace_detail(0x48414C00U | (attempt & 0xFFU)); /* HAL */
        board_trace_mark(0x00000360U | (attempt & 0xFFU));
        if (HAL_ETH_Init(&smib_eth) == HAL_OK)
        {
            board_trace_runtime_snapshot();
            board_trace_mark(0x00000370U | (attempt & 0xFFU));
            board_puts("ETH_INIT_OK\n");
#if SMIB_HWTEST_ETH_DIAG_LEVEL == 2
            board_trace_mark(0x0000037EU);
            board_display_code('H', 'I');
            return 1U;
#endif
            eth_phy_addr = eth_scan_phy();
            if (eth_phy_addr < 10U)
            {
                board_display_code('P', (char)('0' + eth_phy_addr));
            }
            else if (eth_phy_addr < 32U)
            {
                board_display_code('P', '-');
            }
            else
            {
                board_display_code('P', 'F');
            }
            return 1U;
        }

        eth_busy_wait_ms(SMIB_ETH_RETRY_DELAY_MS);
    }

    board_trace_mark(0x0000030FU);
    board_puts("ETH_INIT_FAIL\n");
    board_display_code('E', '1');
    return 0U;
}

static uint8_t eth_start_mac(void)
{
    if (eth_started != 0U)
    {
        return 1U;
    }

    if (HAL_ETH_Start(&smib_eth) != HAL_OK)
    {
        board_trace_mark(0x0000034FU);
        board_puts("ETH_START_FAIL\n");
        board_display_code('E', '2');
        return 0U;
    }

    board_trace_mark(0x00000340U);
    board_puts("ETH_START_OK\n");
    eth_started = 1U;
    return 1U;
}

void eth_service_init(void)
{
    ip4_addr_t ip;
    ip4_addr_t mask;
    ip4_addr_t gateway;

    board_puts("Ethernet: STM32F407 + LAN8720A + RMII selected.\n");
    board_trace_mark(0x00000380U);
    board_trace_detail(0x45544800U); /* ETH */
    board_trace_runtime_snapshot();
    (void)SMIB_DEFAULT_MAC;
    board_trace_mark(0x0000038CU);
    eth_ready = eth_hal_init();
    board_trace_mark(0x0000038DU);

#if SMIB_HWTEST_ETH_DIAG_LEVEL == 2
    board_trace_runtime_snapshot();
    board_trace_mark((eth_ready != 0U) ? 0x0000037FU : 0x0000037DU);
    for (;;) {
        board_display_force_refresh();
        board_delay(4000U);
    }
#endif

    board_trace_mark(0x00000386U);
    lwip_init();
    board_trace_mark(0x00000387U);
    IP4_ADDR(&ip, 192, 168, 10, 116);
    IP4_ADDR(&mask, 255, 255, 255, 0);
    IP4_ADDR(&gateway, 192, 168, 10, 1);

    board_trace_mark(0x00000388U);
    if (netif_add(&smib_netif, &ip, &mask, &gateway, &smib_eth, smib_lwipif_init, ethernet_input) != NULL)
    {
        board_trace_mark(0x00000390U);
        board_puts("LWIP_OK\n");
        board_trace_mark(0x00000391U);
        netif_set_default(&smib_netif);
        if (eth_ready != 0U)
        {
            board_trace_mark(0x00000392U);
            if (eth_start_mac() != 0U)
            {
                board_trace_mark(0x00000393U);
                netif_set_up(&smib_netif);
                board_trace_mark(0x00000394U);
                netif_set_link_up(&smib_netif);
                board_trace_mark(0x000003A0U);
                board_puts("NETIF_UP\n");
            }
        }
        else
        {
            netif_set_down(&smib_netif);
            netif_set_link_down(&smib_netif);
        }
    }
    else
    {
        board_trace_mark(0x0000039FU);
        board_puts("LWIP_FAIL\n");
        board_display_code('E', '3');
    }

    udp_browse_service_init();
    tcp_command_server_init();
}

void eth_service_poll(void)
{
    /*
     * Real implementation will run the LwIP timers/input path and the UDP
     * 30624 listener after the RMII pin map, PHY address, and reset line are
     * confirmed from the board drawing.
     */
    if (eth_ready != 0U)
    {
        uint32_t now = sys_now();

        if ((eth_started == 0U) && ((eth_phy_addr > 31U) || (eth_link_is_up() != 0U)))
        {
            board_puts((eth_phy_addr > 31U) ? "LINK_UNKNOWN\n" : "LINK_UP\n");
            if (eth_start_mac() != 0U)
            {
                netif_set_up(&smib_netif);
                netif_set_link_up(&smib_netif);
                board_puts("NETIF_UP\n");
            }
        }

        if ((now - last_raw_diag_ms) >= SMIB_ETH_DIAG_INTERVAL_MS)
        {
            last_raw_diag_ms = now;
            eth_send_raw_diag();
        }

        smib_lwipif_input(&smib_netif);
        sys_check_timeouts();
    }

    udp_browse_service_poll();
    tcp_command_server_poll();
}

uint8_t eth_service_is_ready(void)
{
    return eth_ready;
}

ETH_HandleTypeDef *eth_service_hal_handle(void)
{
    return &smib_eth;
}

const uint8_t *eth_service_mac_addr(void)
{
    return smib_mac_addr;
}

void HAL_ETH_MspInit(ETH_HandleTypeDef *heth)
{
    GPIO_InitTypeDef gpio = {0};

    board_trace_runtime_snapshot();
    board_trace_mark(0x00000350U);
    if (heth->Instance != ETH)
    {
        return;
    }

    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000351U);
    __HAL_RCC_ETHMAC_CLK_ENABLE();
    __HAL_RCC_ETHMACTX_CLK_ENABLE();
    __HAL_RCC_ETHMACRX_CLK_ENABLE();
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000352U);

    SYSCFG->PMC |= SYSCFG_PMC_MII_RMII_SEL;
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000353U);

    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF11_ETH;

    gpio.Pin = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7;
    HAL_GPIO_Init(GPIOA, &gpio);
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000354U);

    gpio.Pin = GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;
    HAL_GPIO_Init(GPIOB, &gpio);
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000355U);

    gpio.Pin = GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5;
    HAL_GPIO_Init(GPIOC, &gpio);
    board_trace_runtime_snapshot();
    board_trace_mark(0x00000356U);

#if SMIB_HWTEST_ETH_DIAG_LEVEL == 1
    for (;;) {
        board_display_force_refresh();
        board_delay(4000U);
    }
#endif

    (void)SMIB_PIN_ETH_REF_CLK_PIN;
    (void)SMIB_PIN_ETH_MDIO_PIN;
    (void)SMIB_PIN_ETH_MDC_PIN;
    (void)SMIB_PIN_ETH_CRS_DV_PIN;
    (void)SMIB_PIN_ETH_RXD0_PIN;
    (void)SMIB_PIN_ETH_RXD1_PIN;
    (void)SMIB_PIN_ETH_TX_EN_PIN;
    (void)SMIB_PIN_ETH_TXD0_PIN;
    (void)SMIB_PIN_ETH_TXD1_PIN;
}
