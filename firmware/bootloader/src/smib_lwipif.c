#include "smib_lwipif.h"

#include "board.h"
#include "eth_service.h"

#include "lwip/mem.h"
#include "lwip/memp.h"
#include "lwip/pbuf.h"
#include "netif/etharp.h"
#include "netif/ethernet.h"

#include <stddef.h>
#include <string.h>

#define SMIB_IF_NAME0                 's'
#define SMIB_IF_NAME1                 'm'
#define SMIB_ETH_TX_TIMEOUT_MS        100U
#define SMIB_ETH_RX_BUFFER_COUNT      8U
#define SMIB_ETH_TX_BUFFER_MAX        ETH_TX_DESC_CNT
#define SMIB_ETH_TX_LINEAR_BUFFER_LEN ETH_MAX_PACKET_SIZE

#define TRACE_TX_ATTEMPT_COUNT              16U
#define TRACE_UDP_SENDTO_OK_COUNT           17U
#define TRACE_LINKOUTPUT_ENTER_COUNT        18U
#define TRACE_HAL_ETH_TRANSMIT_ENTER_COUNT  19U
#define TRACE_HAL_ETH_TRANSMIT_OK_COUNT     20U
#define TRACE_HAL_ETH_TRANSMIT_FAIL_COUNT   21U
#define TRACE_TX_HAL_STATUS                 22U
#define TRACE_TX_HAL_GET_ERROR              23U
#define TRACE_TX_HANDLE_ERROR_CODE          24U
#define TRACE_TX_HANDLE_STATE               25U
#define TRACE_TX_CONFIG_LENGTH              26U
#define TRACE_TX_BUFFER_COUNT               27U
#define TRACE_TX_CONFIG_ATTRIBUTES          28U
#define TRACE_TX_CONFIG_CHECKSUM            29U
#define TRACE_TX_BUFFER_ADDRESS             30U
#define TRACE_TX_BUFFER_LENGTH              31U
#define TRACE_TX_INIT_DESC                  32U
#define TRACE_TX_DESC_LIST_0                33U
#define TRACE_TX_CURRENT_DESC               34U
#define TRACE_TX_DESC0                      35U
#define TRACE_TX_DESC1                      36U
#define TRACE_TX_DESC2                      37U
#define TRACE_TX_DESC3                      38U
#define TRACE_TX_DMASR                      39U
#define TRACE_TX_DMAOMR                     40U
#define TRACE_TX_MACCR                      41U
#define TRACE_TX_DMATDLAR                   42U
#define TRACE_TX_PACKET_ADDRESS             43U
#define TRACE_TX_CURRENT_PACKET_ADDRESS     44U
#define TRACE_TX_BUFFERS_IN_USE             45U
#define TRACE_TX_RELEASE_INDEX              46U
#define TRACE_TX_BUFFER_ALIGNMENT           47U
#define TRACE_TX_FAILURE_REASON             48U
#define TRACE_TX_FRAME_PREFIX               49U
#define TRACE_TX_DEST_MAC_01                50U
#define TRACE_TX_DEST_MAC_45                51U
#define TRACE_TX_SOURCE_MAC_01              52U
#define TRACE_TX_SOURCE_MAC_45              53U
#define TRACE_TX_ETH_TYPE                   54U

#define TRACE_TX_REASON_STATE_NOT_STARTED   0x00000001U
#define TRACE_TX_REASON_DESC_NULL           0x00000002U
#define TRACE_TX_REASON_DESC_OWN            0x00000004U
#define TRACE_TX_REASON_PACKET_BUSY         0x00000008U
#define TRACE_TX_REASON_DMA_TX_STOPPED      0x00000010U
#define TRACE_TX_REASON_MAC_TX_DISABLED     0x00000020U
#define TRACE_TX_REASON_ZERO_LENGTH         0x00000040U
#define TRACE_TX_REASON_BUFFER_NULL         0x00000080U
#define TRACE_TX_REASON_DESC_LIST_NULL      0x00000100U

typedef enum
{
    RX_ALLOC_OK = 0,
    RX_ALLOC_ERROR = 1
} rx_alloc_status_t;

typedef struct
{
    struct pbuf_custom pbuf_custom;
    uint8_t buffer[(ETH_RX_BUF_SIZE + 31U) & ~31U] __attribute__((aligned(32)));
} smib_rx_buffer_t;

LWIP_MEMPOOL_DECLARE(SMIB_RX_POOL, SMIB_ETH_RX_BUFFER_COUNT, sizeof(smib_rx_buffer_t), "SMIB_RX_POOL");

static ETH_TxPacketConfig smib_tx_config;
static rx_alloc_status_t smib_rx_alloc_status;
static uint8_t smib_tx_linear_buffer[SMIB_ETH_TX_LINEAR_BUFFER_LEN] __attribute__((aligned(32)));

static ETH_DMADescTypeDef *smib_current_tx_desc(ETH_HandleTypeDef *heth)
{
    if ((heth == NULL) || (heth->TxDescList.CurTxDesc >= ETH_TX_DESC_CNT))
    {
        return NULL;
    }

    return (ETH_DMADescTypeDef *)heth->TxDescList.TxDesc[heth->TxDescList.CurTxDesc];
}

static uint32_t smib_tx_buffer_count(const ETH_BufferTypeDef *buffer)
{
    uint32_t count = 0U;

    while (buffer != NULL)
    {
        ++count;
        buffer = buffer->next;
    }

    return count;
}

static uint32_t smib_tx_failure_reason(ETH_HandleTypeDef *heth,
                                       ETH_DMADescTypeDef *desc,
                                       const ETH_TxPacketConfig *config,
                                       const ETH_BufferTypeDef *buffer)
{
    uint32_t reason = 0U;

    if (heth == NULL)
    {
        return TRACE_TX_REASON_DESC_NULL |
               TRACE_TX_REASON_DESC_LIST_NULL |
               TRACE_TX_REASON_STATE_NOT_STARTED |
               TRACE_TX_REASON_BUFFER_NULL;
    }

    if (heth->gState != HAL_ETH_STATE_STARTED)
    {
        reason |= TRACE_TX_REASON_STATE_NOT_STARTED;
    }

    if (heth->Init.TxDesc == NULL)
    {
        reason |= TRACE_TX_REASON_DESC_LIST_NULL;
    }

    if (desc == NULL)
    {
        reason |= TRACE_TX_REASON_DESC_NULL;
    }
    else
    {
        if ((desc->DESC0 & ETH_DMATXDESC_OWN) != 0U)
        {
            reason |= TRACE_TX_REASON_DESC_OWN;
        }
    }

    if ((heth->TxDescList.CurTxDesc < ETH_TX_DESC_CNT) &&
        (heth->TxDescList.PacketAddress[heth->TxDescList.CurTxDesc] != NULL))
    {
        reason |= TRACE_TX_REASON_PACKET_BUSY;
    }

    if ((heth->Instance->DMAOMR & ETH_DMAOMR_ST) == 0U)
    {
        reason |= TRACE_TX_REASON_DMA_TX_STOPPED;
    }

    if ((heth->Instance->MACCR & ETH_MACCR_TE) == 0U)
    {
        reason |= TRACE_TX_REASON_MAC_TX_DISABLED;
    }

    if ((config == NULL) || (config->Length == 0U))
    {
        reason |= TRACE_TX_REASON_ZERO_LENGTH;
    }

    if ((buffer == NULL) || (buffer->buffer == NULL))
    {
        reason |= TRACE_TX_REASON_BUFFER_NULL;
    }

    return reason;
}

static void smib_repair_tx_desc_list_if_needed(ETH_HandleTypeDef *heth)
{
    uint32_t i;

    if ((heth == NULL) || (heth->Init.TxDesc == NULL))
    {
        return;
    }

    if ((heth->TxDescList.CurTxDesc < ETH_TX_DESC_CNT) &&
        (heth->TxDescList.TxDesc[heth->TxDescList.CurTxDesc] != 0U))
    {
        return;
    }

    for (i = 0U; i < ETH_TX_DESC_CNT; ++i)
    {
        ETH_DMADescTypeDef *desc = &heth->Init.TxDesc[i];

        heth->TxDescList.TxDesc[i] = (uint32_t)desc;
        desc->DESC0 = ETH_DMATXDESC_TCH | ETH_DMATXDESC_CHECKSUMTCPUDPICMPFULL;
        desc->DESC1 = 0U;
        desc->DESC2 = 0U;
        desc->DESC3 = (uint32_t)&heth->Init.TxDesc[(i + 1U) % ETH_TX_DESC_CNT];
        heth->TxDescList.PacketAddress[i] = NULL;
    }

    heth->TxDescList.CurTxDesc = 0U;
    heth->TxDescList.CurrentPacketAddress = NULL;
    heth->TxDescList.BuffersInUse = 0U;
    heth->TxDescList.releaseIndex = 0U;
    heth->Instance->DMATDLAR = (uint32_t)heth->Init.TxDesc;
}

static void smib_trace_tx_state(ETH_HandleTypeDef *heth, ETH_DMADescTypeDef *desc)
{
    board_trace_set(TRACE_TX_INIT_DESC, (heth != NULL) ? (uint32_t)heth->Init.TxDesc : 0U);
    board_trace_set(TRACE_TX_DESC_LIST_0, (heth != NULL) ? heth->TxDescList.TxDesc[0] : 0U);
    board_trace_set(TRACE_TX_CURRENT_DESC, (uint32_t)desc);
    board_trace_set(TRACE_TX_DESC0, (desc != NULL) ? desc->DESC0 : 0U);
    board_trace_set(TRACE_TX_DESC1, (desc != NULL) ? desc->DESC1 : 0U);
    board_trace_set(TRACE_TX_DESC2, (desc != NULL) ? desc->DESC2 : 0U);
    board_trace_set(TRACE_TX_DESC3, (desc != NULL) ? desc->DESC3 : 0U);
    board_trace_set(TRACE_TX_DMASR, (heth != NULL) ? heth->Instance->DMASR : 0U);
    board_trace_set(TRACE_TX_DMAOMR, (heth != NULL) ? heth->Instance->DMAOMR : 0U);
    board_trace_set(TRACE_TX_MACCR, (heth != NULL) ? heth->Instance->MACCR : 0U);
    board_trace_set(TRACE_TX_DMATDLAR, (heth != NULL) ? heth->Instance->DMATDLAR : 0U);
    board_trace_set(TRACE_TX_PACKET_ADDRESS,
                    ((heth != NULL) && (heth->TxDescList.CurTxDesc < ETH_TX_DESC_CNT)) ?
                    (uint32_t)heth->TxDescList.PacketAddress[heth->TxDescList.CurTxDesc] : 0U);
    board_trace_set(TRACE_TX_CURRENT_PACKET_ADDRESS,
                    (heth != NULL) ? (uint32_t)heth->TxDescList.CurrentPacketAddress : 0U);
    board_trace_set(TRACE_TX_BUFFERS_IN_USE, (heth != NULL) ? heth->TxDescList.BuffersInUse : 0U);
    board_trace_set(TRACE_TX_RELEASE_INDEX, (heth != NULL) ? heth->TxDescList.releaseIndex : 0U);
}

static uint32_t smib_read_le32_prefix(const uint8_t *data, uint32_t len)
{
    uint32_t word = 0U;

    if (len > 0U) { word |= (uint32_t)data[0]; }
    if (len > 1U) { word |= ((uint32_t)data[1] << 8); }
    if (len > 2U) { word |= ((uint32_t)data[2] << 16); }
    if (len > 3U) { word |= ((uint32_t)data[3] << 24); }

    return word;
}

static ETH_HandleTypeDef *smib_lwipif_handle_from_netif(struct netif *netif)
{
    if ((netif != NULL) && (netif->state != NULL))
    {
        return (ETH_HandleTypeDef *)netif->state;
    }

    return eth_service_hal_handle();
}

static err_t smib_lwipif_output(struct netif *netif, struct pbuf *p)
{
    ETH_BufferTypeDef tx_buffer;
    ETH_HandleTypeDef *heth = smib_lwipif_handle_from_netif(netif);
    ETH_DMADescTypeDef *tx_desc = NULL;
    struct pbuf *q = NULL;
    uint32_t count = 0U;
    uint32_t offset = 0U;

    board_trace_inc(TRACE_LINKOUTPUT_ENTER_COUNT);
    board_trace_set(2U, 0x00000371U); /* LINKOUTPUT_ENTER */

    if ((heth == NULL) || (p == NULL))
    {
        board_trace_set(11U, 0xFFFFFFFDU); /* invalid args */
        board_trace_set(12U, (heth != NULL) ? HAL_ETH_GetError(heth) : 0xFFFFFFFFU);
        board_trace_set(13U, (p != NULL) ? p->tot_len : 0U);
        board_trace_set(14U, 0U);
        board_trace_set(15U, 0U);
        board_trace_set(2U, 0x0000037FU); /* HAL_ETH_TRANSMIT_FAIL */
        return ERR_IF;
    }

    if (p->tot_len > SMIB_ETH_TX_LINEAR_BUFFER_LEN)
    {
        board_trace_set(11U, 0xFFFFFFFBU); /* TX frame too large */
        board_trace_set(12U, HAL_ETH_GetError(heth));
        board_trace_set(13U, p->tot_len);
        board_trace_set(14U, 0U);
        board_trace_set(15U, 0U);
        board_trace_set(2U, 0x0000037FU); /* HAL_ETH_TRANSMIT_FAIL */
        return ERR_IF;
    }

    for (q = p; q != NULL; q = q->next)
    {
        if ((q->payload != NULL) && (q->len > 0U))
        {
            (void)memcpy(&smib_tx_linear_buffer[offset], q->payload, q->len);
            offset += q->len;
        }
        ++count;
    }

    if (offset != p->tot_len)
    {
        board_trace_set(11U, 0xFFFFFFFCU); /* pbuf copy length mismatch */
        board_trace_set(12U, HAL_ETH_GetError(heth));
        board_trace_set(13U, ((count & 0xFFFFU) << 16) | (p->tot_len & 0xFFFFU));
        board_trace_set(14U, offset);
        board_trace_set(15U, 0U);
        board_trace_set(2U, 0x0000037FU); /* HAL_ETH_TRANSMIT_FAIL */
        return ERR_IF;
    }

    (void)memset(&tx_buffer, 0, sizeof(tx_buffer));
    tx_buffer.buffer = smib_tx_linear_buffer;
    tx_buffer.len = p->tot_len;
    tx_buffer.next = NULL;

    (void)memset(&smib_tx_config, 0, sizeof(smib_tx_config));
    smib_tx_config.Length = p->tot_len;
    smib_tx_config.TxBuffer = &tx_buffer;
    smib_tx_config.pData = NULL;
    smib_tx_config.Attributes = ETH_TX_PACKETS_FEATURES_CRCPAD;
    smib_tx_config.ChecksumCtrl = 0U;
    smib_tx_config.CRCPadCtrl = ETH_CRC_PAD_INSERT;

    board_trace_set(3U, smib_read_le32_prefix(smib_tx_linear_buffer, p->tot_len)); /* first 4 TX bytes */
    board_trace_set(11U, 0xFFFFFFFFU); /* HAL_ETH_Transmit status pending */
    board_trace_set(12U, HAL_ETH_GetError(heth)); /* HAL ETH error before transmit */
    board_trace_set(13U, ((count & 0xFFFFU) << 16) | (smib_tx_config.Length & 0xFFFFU)); /* pbuf count + TX length */
    board_trace_set(14U, ((smib_tx_config.ChecksumCtrl & 0xFFFFU) << 16) |
                         (smib_tx_config.Attributes & 0xFFFFU)); /* checksum + attributes */
    board_trace_inc(TRACE_TX_ATTEMPT_COUNT);
    board_trace_set(TRACE_TX_HAL_STATUS, 0xFFFFFFFFU);
    board_trace_set(TRACE_TX_HAL_GET_ERROR, HAL_ETH_GetError(heth));
    board_trace_set(TRACE_TX_HANDLE_ERROR_CODE, heth->ErrorCode);
    board_trace_set(TRACE_TX_HANDLE_STATE, heth->gState);
    board_trace_set(TRACE_TX_CONFIG_LENGTH, smib_tx_config.Length);
    board_trace_set(TRACE_TX_BUFFER_COUNT, smib_tx_buffer_count(smib_tx_config.TxBuffer));
    board_trace_set(TRACE_TX_CONFIG_ATTRIBUTES, smib_tx_config.Attributes);
    board_trace_set(TRACE_TX_CONFIG_CHECKSUM, smib_tx_config.ChecksumCtrl);
    board_trace_set(TRACE_TX_BUFFER_ADDRESS, (uint32_t)smib_tx_linear_buffer);
    board_trace_set(TRACE_TX_BUFFER_LENGTH, tx_buffer.len);
    board_trace_set(TRACE_TX_BUFFER_ALIGNMENT, ((uint32_t)smib_tx_linear_buffer) & 31U);
    board_trace_set(TRACE_TX_FRAME_PREFIX, smib_read_le32_prefix(smib_tx_linear_buffer, p->tot_len));
    board_trace_set(TRACE_TX_DEST_MAC_01,
                    ((uint32_t)smib_tx_linear_buffer[0]) |
                    ((uint32_t)smib_tx_linear_buffer[1] << 8) |
                    ((uint32_t)smib_tx_linear_buffer[2] << 16) |
                    ((uint32_t)smib_tx_linear_buffer[3] << 24));
    board_trace_set(TRACE_TX_DEST_MAC_45,
                    ((uint32_t)smib_tx_linear_buffer[4]) |
                    ((uint32_t)smib_tx_linear_buffer[5] << 8));
    board_trace_set(TRACE_TX_SOURCE_MAC_01,
                    ((uint32_t)smib_tx_linear_buffer[6]) |
                    ((uint32_t)smib_tx_linear_buffer[7] << 8) |
                    ((uint32_t)smib_tx_linear_buffer[8] << 16) |
                    ((uint32_t)smib_tx_linear_buffer[9] << 24));
    board_trace_set(TRACE_TX_SOURCE_MAC_45,
                    ((uint32_t)smib_tx_linear_buffer[10]) |
                    ((uint32_t)smib_tx_linear_buffer[11] << 8));
    board_trace_set(TRACE_TX_ETH_TYPE,
                    ((uint32_t)smib_tx_linear_buffer[12] << 8) |
                    (uint32_t)smib_tx_linear_buffer[13]);
    smib_repair_tx_desc_list_if_needed(heth);
    tx_desc = smib_current_tx_desc(heth);
    smib_trace_tx_state(heth, tx_desc);
    board_trace_set(TRACE_TX_FAILURE_REASON,
                    smib_tx_failure_reason(heth, tx_desc, &smib_tx_config, &tx_buffer));

    if (tx_desc == NULL)
    {
        board_trace_set(11U, 0xFFFFFFFAU); /* TX descriptor invalid */
        board_trace_set(12U, HAL_ETH_GetError(heth));
        board_trace_set(2U, 0x0000037EU); /* TX_DESCRIPTOR_INVALID */
        return ERR_IF;
    }

    board_trace_inc(TRACE_HAL_ETH_TRANSMIT_ENTER_COUNT);
    board_trace_set(2U, 0x00000372U); /* HAL_ETH_TRANSMIT_ENTER */

    {
        HAL_StatusTypeDef tx_status = HAL_ETH_Transmit(heth, &smib_tx_config, SMIB_ETH_TX_TIMEOUT_MS);

        board_trace_set(11U, (uint32_t)tx_status); /* HAL_ETH_Transmit return status */
        board_trace_set(12U, HAL_ETH_GetError(heth)); /* HAL ETH ErrorCode */
        board_trace_set(TRACE_TX_HAL_STATUS, (uint32_t)tx_status);
        board_trace_set(TRACE_TX_HAL_GET_ERROR, HAL_ETH_GetError(heth));
        board_trace_set(TRACE_TX_HANDLE_ERROR_CODE, heth->ErrorCode);
        board_trace_set(TRACE_TX_HANDLE_STATE, heth->gState);
        smib_trace_tx_state(heth, tx_desc);
        board_trace_set(TRACE_TX_FAILURE_REASON,
                        smib_tx_failure_reason(heth, tx_desc, &smib_tx_config, &tx_buffer));
        if (tx_status != HAL_OK)
        {
            board_trace_inc(TRACE_HAL_ETH_TRANSMIT_FAIL_COUNT);
            board_trace_set(2U, 0x0000037FU); /* HAL_ETH_TRANSMIT_FAIL */
            return ERR_IF;
        }
    }

    board_trace_inc(TRACE_HAL_ETH_TRANSMIT_OK_COUNT);
    board_trace_set(2U, 0x00000373U); /* HAL_ETH_TRANSMIT_OK */
    return ERR_OK;
}

static struct pbuf *smib_lwipif_low_level_input(void)
{
    struct pbuf *p = NULL;
    ETH_HandleTypeDef *heth = eth_service_hal_handle();

    if ((heth != NULL) && (smib_rx_alloc_status == RX_ALLOC_OK))
    {
        (void)HAL_ETH_ReadData(heth, (void **)&p);
    }

    return p;
}

void smib_lwipif_input(struct netif *netif)
{
    struct pbuf *p = NULL;

    do
    {
        p = smib_lwipif_low_level_input();
        if (p != NULL)
        {
            if (netif->input(p, netif) != ERR_OK)
            {
                pbuf_free(p);
            }
        }
    } while (p != NULL);
}

err_t smib_lwipif_init(struct netif *netif)
{
    const uint8_t *mac = eth_service_mac_addr();

    board_trace_mark(0x00000389U);
    LWIP_ASSERT("netif != NULL", (netif != NULL));

    netif->name[0] = SMIB_IF_NAME0;
    netif->name[1] = SMIB_IF_NAME1;
    netif->output = etharp_output;
    netif->linkoutput = smib_lwipif_output;
    netif->hwaddr_len = ETH_HWADDR_LEN;
    netif->mtu = ETH_MAX_PAYLOAD;
    netif->flags = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;

    if (mac != NULL)
    {
        (void)memcpy(netif->hwaddr, mac, ETH_HWADDR_LEN);
    }

    board_trace_mark(0x0000038AU);
    LWIP_MEMPOOL_INIT(SMIB_RX_POOL);
    board_trace_mark(0x0000038BU);
    (void)memset(&smib_tx_config, 0, sizeof(smib_tx_config));
    smib_tx_config.Attributes = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
    smib_tx_config.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
    smib_tx_config.CRCPadCtrl = ETH_CRC_PAD_INSERT;
    smib_rx_alloc_status = RX_ALLOC_OK;

    return ERR_OK;
}

void pbuf_free_custom(struct pbuf *p)
{
    struct pbuf_custom *custom = (struct pbuf_custom *)p;
    LWIP_MEMPOOL_FREE(SMIB_RX_POOL, custom);

    if (smib_rx_alloc_status == RX_ALLOC_ERROR)
    {
        smib_rx_alloc_status = RX_ALLOC_OK;
    }
}

void HAL_ETH_RxAllocateCallback(uint8_t **buffer)
{
    struct pbuf_custom *p = LWIP_MEMPOOL_ALLOC(SMIB_RX_POOL);

    if (p != NULL)
    {
        *buffer = (uint8_t *)p + offsetof(smib_rx_buffer_t, buffer);
        p->custom_free_function = pbuf_free_custom;
        (void)pbuf_alloced_custom(PBUF_RAW, 0, PBUF_REF, p, *buffer, ETH_RX_BUF_SIZE);
    }
    else
    {
        smib_rx_alloc_status = RX_ALLOC_ERROR;
        *buffer = NULL;
    }
}

void HAL_ETH_RxLinkCallback(void **p_start, void **p_end, uint8_t *buffer, uint16_t length)
{
    struct pbuf **start = (struct pbuf **)p_start;
    struct pbuf **end = (struct pbuf **)p_end;
    struct pbuf *p = (struct pbuf *)(buffer - offsetof(smib_rx_buffer_t, buffer));

    p->next = NULL;
    p->tot_len = 0U;
    p->len = length;

    if (*start == NULL)
    {
        *start = p;
    }
    else
    {
        (*end)->next = p;
    }

    *end = p;

    for (p = *start; p != NULL; p = p->next)
    {
        p->tot_len = (u16_t)(p->tot_len + length);
    }
}

void HAL_ETH_TxFreeCallback(uint32_t *buffer)
{
    pbuf_free((struct pbuf *)buffer);
}

u32_t sys_now(void)
{
    return HAL_GetTick();
}

