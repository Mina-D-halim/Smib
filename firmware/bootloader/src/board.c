#include "board.h"
#include "board_pinmap.h"
#include "stm32f4xx_hal.h"
#include "boot_config.h"
#include "smib_lwipif.h"

#include "lwip/init.h"
#include "lwip/ip4_addr.h"
#include "lwip/pbuf.h"
#include "lwip/udp.h"
#include "lwip/timeouts.h"
#include "netif/ethernet.h"

#include <string.h>

#define PERIPH_BASE        0x40000000UL
#define AHB1PERIPH_BASE    (PERIPH_BASE + 0x00020000UL)
#define APB1PERIPH_BASE    PERIPH_BASE

#define RCC_BASE           (AHB1PERIPH_BASE + 0x3800UL)
#define GPIOA_BASE         (AHB1PERIPH_BASE + 0x0000UL)
#define GPIOB_BASE         (AHB1PERIPH_BASE + 0x0400UL)
#define GPIOD_BASE         (AHB1PERIPH_BASE + 0x0C00UL)
#define USART2_BASE        (APB1PERIPH_BASE + 0x4400UL)

#define REG32(addr)        (*(volatile uint32_t *)(addr))

#define RCC_AHB1ENR        REG32(RCC_BASE + 0x30UL)
#define RCC_APB1ENR        REG32(RCC_BASE + 0x40UL)
#define RCC_APB2ENR        REG32(RCC_BASE + 0x44UL)

#define GPIOA_MODER        REG32(GPIOA_BASE + 0x00UL)
#define GPIOA_AFRL         REG32(GPIOA_BASE + 0x20UL)
#define GPIOB_MODER        REG32(GPIOB_BASE + 0x00UL)
#define GPIOB_PUPDR        REG32(GPIOB_BASE + 0x0CUL)
#define GPIOB_IDR          REG32(GPIOB_BASE + 0x10UL)
#define GPIOB_AFRL         REG32(GPIOB_BASE + 0x20UL)
#define GPIOD_MODER        REG32(GPIOD_BASE + 0x00UL)
#define GPIOD_AFRL         REG32(GPIOD_BASE + 0x20UL)

#define UART_TX_TIMEOUT_LOOPS 100000UL
#define HWTEST_FLASH_CONFIG_SECTOR FLASH_SECTOR_4
#define HWTEST_FLASH_CONFIG_BASE   SMIB_CONFIG_BASE
#define HWTEST_CONFIG_NAME_SIZE    32U
#define HWTEST_CONFIG_MAGIC        0x534D4346UL
#define HWTEST_CONFIG_VERSION      1UL

#ifndef SMIB_ENABLE_CONFLICTING_USART2_DEBUG
#define SMIB_ENABLE_CONFLICTING_USART2_DEBUG 0
#endif

#ifndef SMIB_ENABLE_SAS_UART_DEBUG
#define SMIB_ENABLE_SAS_UART_DEBUG 0
#endif

#ifdef SMIB_HWTEST_USART2_PD5_PD6_DIAG
#define SMIB_ENABLE_USART2_PD5_PD6_DIAG 1
#else
#define SMIB_ENABLE_USART2_PD5_PD6_DIAG 0
#endif

#if SMIB_ENABLE_SAS_UART_DEBUG
#define USART1_SR          REG32(USART1_BASE + 0x00UL)
#define USART1_DR          REG32(USART1_BASE + 0x04UL)
#define USART1_BRR         REG32(USART1_BASE + 0x08UL)
#define USART1_CR1         REG32(USART1_BASE + 0x0CUL)

#ifndef USART_SR_RXNE
#define USART_SR_RXNE      (1UL << 5)
#define USART_SR_TXE       (1UL << 7)
#define USART_CR1_UE       (1UL << 13)
#define USART_CR1_TE       (1UL << 3)
#define USART_CR1_RE       (1UL << 2)
#endif
#endif

#if SMIB_ENABLE_USART2_PD5_PD6_DIAG || SMIB_ENABLE_CONFLICTING_USART2_DEBUG
#define USART2_SR          REG32(USART2_BASE + 0x00UL)
#define USART2_DR          REG32(USART2_BASE + 0x04UL)
#define USART2_BRR         REG32(USART2_BASE + 0x08UL)
#define USART2_CR1         REG32(USART2_BASE + 0x0CUL)

#ifndef USART_SR_RXNE
#define USART_SR_RXNE      (1UL << 5)
#define USART_SR_TXE       (1UL << 7)
#define USART_CR1_UE       (1UL << 13)
#define USART_CR1_TE       (1UL << 3)
#define USART_CR1_RE       (1UL << 2)
#endif
#endif

static volatile uint32_t ticks;
static volatile char display_left = ' ';
static volatile char display_right = ' ';
static volatile uint8_t display_digit;
static volatile uint8_t display_polarity_phase;
static volatile uint32_t display_polarity_ticks;
static volatile uint32_t boot_trace[64] __attribute__((section(".boot_trace"), used));
static ETH_HandleTypeDef hwtest_eth;
static ETH_DMADescTypeDef hwtest_dma_rx_desc[ETH_RX_DESC_CNT] __attribute__((aligned(4)));
static ETH_DMADescTypeDef hwtest_dma_tx_desc[ETH_TX_DESC_CNT] __attribute__((aligned(4)));
static uint8_t hwtest_mac_addr[6] = {0x10U, 0x20U, 0x30U, 0x2CU, 0x63U, 0x76U};
static struct netif hwtest_netif;
static struct udp_pcb *hwtest_udp_pcb;
#define HWTEST_PHY_BSR_REG  0x01U
#define HWTEST_PHY_ID1_REG  0x02U
#define HWTEST_PHY_ID2_REG  0x03U

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t size;
    uint32_t crc32;
    char ip[20];
    char mask[20];
    char gateway[20];
    uint32_t udp_port;
    uint32_t tcp_port;
    uint32_t asset;
    char name[HWTEST_CONFIG_NAME_SIZE];
    uint32_t reserved[8];
} hwtest_flash_config_t;

void Error_Handler(void);
static uint16_t hwtest_read_be16(const uint8_t *data)
{
    return (uint16_t)(((uint16_t)data[0] << 8) | data[1]);
}

static uint32_t hwtest_read_be32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24) |
           ((uint32_t)data[1] << 16) |
           ((uint32_t)data[2] << 8) |
           (uint32_t)data[3];
}

static uint32_t hwtest_read_le_prefix(const uint8_t *data, uint16_t len)
{
    uint32_t word = 0U;

    if (len > 0U) { word |= (uint32_t)data[0]; }
    if (len > 1U) { word |= ((uint32_t)data[1] << 8); }
    if (len > 2U) { word |= ((uint32_t)data[2] << 16); }
    if (len > 3U) { word |= ((uint32_t)data[3] << 24); }

    return word;
}

static void hwtest_trace_frame(const struct pbuf *p)
{
    const uint8_t *bytes;
    uint16_t ip_header_len;
    uint16_t udp_offset;
    uint16_t payload_offset;

    if ((p == NULL) || (p->payload == NULL)) {
        return;
    }

    bytes = (const uint8_t *)p->payload;
    boot_trace[9] = p->tot_len; /* pbuf length */

    if (p->len < 14U) {
        return;
    }

    boot_trace[3] = hwtest_read_be16(&bytes[12]); /* Ethernet type */

    if ((boot_trace[3] != 0x0800U) || (p->len < 34U)) {
        return;
    }

    ip_header_len = (uint16_t)((bytes[14] & 0x0FU) * 4U);
    udp_offset = (uint16_t)(14U + ip_header_len);
    boot_trace[4] = bytes[23]; /* IP protocol */
    boot_trace[5] = hwtest_read_be32(&bytes[26]); /* source IP */
    boot_trace[6] = hwtest_read_be32(&bytes[30]); /* destination IP */

    if ((boot_trace[4] != 17U) || (p->len < (udp_offset + 8U))) {
        return;
    }

    payload_offset = (uint16_t)(udp_offset + 8U);
    boot_trace[7] = hwtest_read_be16(&bytes[udp_offset]);      /* UDP source port */
    boot_trace[8] = hwtest_read_be16(&bytes[udp_offset + 2U]);  /* UDP destination port */
    if (p->len > payload_offset) {
        uint16_t payload_len = (uint16_t)(p->len - payload_offset);
        boot_trace[12] = hwtest_read_le_prefix(&bytes[payload_offset], payload_len);
        boot_trace[13] = (payload_len > 4U) ? hwtest_read_le_prefix(&bytes[payload_offset + 4U], (uint16_t)(payload_len - 4U)) : 0U;
    }
}

static uint8_t hwtest_frame_is_udp_dst_30624(const struct pbuf *p)
{
    const uint8_t *bytes;
    uint16_t ip_header_len;
    uint16_t udp_offset;
    uint16_t eth_type;

    if ((p == NULL) || (p->payload == NULL) || (p->len < 14U)) {
        return 0U;
    }

    bytes = (const uint8_t *)p->payload;
    eth_type = hwtest_read_be16(&bytes[12]);
    if ((eth_type != 0x0800U) || (p->len < 34U)) {
        return 0U;
    }

    boot_trace[7]++; /* total_ipv4_frames */
    ip_header_len = (uint16_t)((bytes[14] & 0x0FU) * 4U);
    udp_offset = (uint16_t)(14U + ip_header_len);
    if ((bytes[23] != 17U) || (p->len < (udp_offset + 8U))) {
        return 0U;
    }

    boot_trace[8]++; /* total_udp_frames */
    if (hwtest_read_be16(&bytes[udp_offset + 2U]) == 30624U) {
        boot_trace[9]++; /* total_udp_dst_30624_frames */
        boot_trace[3] = hwtest_read_le_prefix(&bytes[udp_offset + 8U], (uint16_t)(p->len - (udp_offset + 8U)));
        return 1U;
    }

    return 0U;
}

static uint8_t hwtest_pbuf_contains(const struct pbuf *p, const char *needle)
{
    const struct pbuf *q;
    size_t needle_len;
    size_t matched = 0U;

    if ((p == NULL) || (needle == NULL)) {
        return 0U;
    }

    needle_len = strlen(needle);
    if (needle_len == 0U) {
        return 1U;
    }

    for (q = p; q != NULL; q = q->next) {
        const uint8_t *bytes = (const uint8_t *)q->payload;
        u16_t i;

        if (bytes == NULL) {
            matched = 0U;
            continue;
        }

        for (i = 0U; i < q->len; ++i) {
            if ((char)bytes[i] == needle[matched]) {
                matched++;
                if (matched == needle_len) {
                    return 1U;
                }
            } else {
                matched = ((char)bytes[i] == needle[0]) ? 1U : 0U;
            }
        }
    }

    return 0U;
}

static u16_t hwtest_pbuf_to_text(const struct pbuf *p, char *out, u16_t out_size)
{
    u16_t copied;

    if ((p == NULL) || (out == NULL) || (out_size == 0U)) {
        return 0U;
    }

    copied = (p->tot_len < (u16_t)(out_size - 1U)) ? p->tot_len : (u16_t)(out_size - 1U);
    if (copied > 0U) {
        (void)pbuf_copy_partial(p, out, copied, 0U);
    }
    out[copied] = '\0';

    return copied;
}

static const char *hwtest_json_find_value(const char *json, const char *key)
{
    const char *pos;
    size_t key_len;

    if ((json == NULL) || (key == NULL)) {
        return NULL;
    }

    key_len = strlen(key);
    for (pos = json; *pos != '\0'; ++pos) {
        if ((pos[0] == '"') &&
            (strncmp(&pos[1], key, key_len) == 0) &&
            (pos[key_len + 1U] == '"')) {
            pos += key_len + 2U;
            break;
        }
    }

    if (*pos == '\0') {
        return NULL;
    }

    while ((*pos == ' ') || (*pos == '\t') || (*pos == '\r') || (*pos == '\n')) {
        pos++;
    }
    if (*pos != ':') {
        return NULL;
    }
    pos++;
    while ((*pos == ' ') || (*pos == '\t') || (*pos == '\r') || (*pos == '\n')) {
        pos++;
    }

    return pos;
}

static uint8_t hwtest_json_get_string(const char *json, const char *key, char *out, size_t out_size)
{
    const char *pos = hwtest_json_find_value(json, key);
    size_t len = 0U;

    if ((pos == NULL) || (out == NULL) || (out_size == 0U) || (*pos != '"')) {
        return 0U;
    }

    pos++;
    while ((pos[len] != '\0') && (pos[len] != '"') && (len < (out_size - 1U))) {
        out[len] = pos[len];
        len++;
    }
    out[len] = '\0';

    return (pos[len] == '"') ? 1U : 0U;
}

static uint8_t hwtest_json_get_u32(const char *json, const char *key, uint32_t *out)
{
    const char *pos = hwtest_json_find_value(json, key);
    uint32_t value = 0U;
    uint8_t saw_digit = 0U;

    if ((pos == NULL) || (out == NULL)) {
        return 0U;
    }

    if (*pos == '"') {
        pos++;
    }

    while ((*pos >= '0') && (*pos <= '9')) {
        saw_digit = 1U;
        value = (value * 10U) + (uint32_t)(*pos - '0');
        pos++;
    }

    if (saw_digit == 0U) {
        return 0U;
    }

    *out = value;
    return 1U;
}

static uint8_t hwtest_is_valid_ipv4_text(const char *value)
{
    uint8_t dots = 0U;
    uint16_t part = 0U;
    uint8_t digits = 0U;
    const char *p;

    if ((value == NULL) || (*value == '\0')) {
        return 0U;
    }

    for (p = value; *p != '\0'; ++p) {
        if ((*p >= '0') && (*p <= '9')) {
            part = (uint16_t)((part * 10U) + (uint16_t)(*p - '0'));
            digits++;
            if ((digits > 3U) || (part > 255U)) {
                return 0U;
            }
        } else if (*p == '.') {
            if ((digits == 0U) || (dots >= 3U)) {
                return 0U;
            }
            dots++;
            part = 0U;
            digits = 0U;
        } else {
            return 0U;
        }
    }

    return ((dots == 3U) && (digits > 0U)) ? 1U : 0U;
}

static void hwtest_str_copy(char *dst, size_t dst_size, const char *src)
{
    size_t pos = 0U;

    if ((dst == NULL) || (dst_size == 0U)) {
        return;
    }

    while ((src != NULL) && (src[pos] != '\0') && (pos < (dst_size - 1U))) {
        dst[pos] = src[pos];
        pos++;
    }
    dst[pos] = '\0';
}

static uint32_t config_crc32(const void *data, size_t size)
{
    const uint8_t *bytes = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFUL;
    size_t i;

    for (i = 0U; i < size; ++i) {
        uint8_t bit;
        crc ^= bytes[i];
        for (bit = 0U; bit < 8U; ++bit) {
            if ((crc & 1UL) != 0UL) {
                crc = (crc >> 1) ^ 0xEDB88320UL;
            } else {
                crc >>= 1;
            }
        }
    }

    return ~crc;
}

static void config_defaults(hwtest_flash_config_t *cfg)
{
    if (cfg == NULL) {
        return;
    }

    memset(cfg, 0, sizeof(*cfg));
    cfg->magic = HWTEST_CONFIG_MAGIC;
    cfg->version = HWTEST_CONFIG_VERSION;
    cfg->size = (uint32_t)sizeof(*cfg);
    hwtest_str_copy(cfg->ip, sizeof(cfg->ip), "192.168.10.116");
    hwtest_str_copy(cfg->mask, sizeof(cfg->mask), "255.255.255.0");
    hwtest_str_copy(cfg->gateway, sizeof(cfg->gateway), "192.168.10.2");
    cfg->udp_port = 30624U;
    cfg->tcp_port = 30625U;
    cfg->asset = 1016U;
    hwtest_str_copy(cfg->name, sizeof(cfg->name), "infopeak");
}

static uint8_t config_validate(const hwtest_flash_config_t *cfg)
{
    if ((cfg == NULL) ||
        (cfg->magic != HWTEST_CONFIG_MAGIC) ||
        (cfg->version != HWTEST_CONFIG_VERSION) ||
        (cfg->size != (uint32_t)sizeof(*cfg)) ||
        (hwtest_is_valid_ipv4_text(cfg->ip) == 0U) ||
        (hwtest_is_valid_ipv4_text(cfg->mask) == 0U) ||
        (hwtest_is_valid_ipv4_text(cfg->gateway) == 0U) ||
        (cfg->name[0] == '\0') ||
        (cfg->udp_port == 0U) || (cfg->udp_port > 65535U) ||
        (cfg->tcp_port == 0U) || (cfg->tcp_port > 65535U) ||
        (cfg->asset > 999999U)) {
        return 0U;
    }

    return 1U;
}

static uint8_t config_load(hwtest_flash_config_t *cfg)
{
    const hwtest_flash_config_t *stored = (const hwtest_flash_config_t *)HWTEST_FLASH_CONFIG_BASE;
    hwtest_flash_config_t tmp;
    uint32_t stored_crc;

    if (cfg == NULL) {
        return 0U;
    }

    memcpy(&tmp, stored, sizeof(tmp));
    stored_crc = tmp.crc32;
    tmp.crc32 = 0U;

    if ((config_validate(&tmp) == 0U) ||
        (stored_crc != config_crc32(&tmp, sizeof(tmp)))) {
        return 0U;
    }

    tmp.crc32 = stored_crc;
    memcpy(cfg, &tmp, sizeof(*cfg));
    return 1U;
}

static uint8_t hwtest_config_from_json(const char *json, hwtest_flash_config_t *cfg)
{
    char ip[20];
    char mask[20];
    char gateway[20];
    char name[HWTEST_CONFIG_NAME_SIZE];
    uint32_t asset;
    uint32_t udp_port;
    uint32_t tcp_port;

    if ((json == NULL) || (cfg == NULL)) {
        return 0U;
    }

    config_defaults(cfg);

    if ((hwtest_json_get_string(json, "ip", ip, sizeof(ip)) == 0U) &&
        (hwtest_json_get_string(json, "net_ip", ip, sizeof(ip)) == 0U)) {
        return 0U;
    }
    if ((hwtest_json_get_string(json, "mask", mask, sizeof(mask)) == 0U) &&
        (hwtest_json_get_string(json, "net_mask", mask, sizeof(mask)) == 0U)) {
        return 0U;
    }
    if ((hwtest_json_get_string(json, "gateway", gateway, sizeof(gateway)) == 0U) &&
        (hwtest_json_get_string(json, "net_gw", gateway, sizeof(gateway)) == 0U)) {
        return 0U;
    }
    if ((hwtest_json_get_string(json, "name", name, sizeof(name)) == 0U) ||
        (hwtest_json_get_u32(json, "asset", &asset) == 0U) ||
        (hwtest_json_get_u32(json, "udp_port", &udp_port) == 0U) ||
        (hwtest_json_get_u32(json, "tcp_port", &tcp_port) == 0U)) {
        return 0U;
    }

    hwtest_str_copy(cfg->ip, sizeof(cfg->ip), ip);
    hwtest_str_copy(cfg->mask, sizeof(cfg->mask), mask);
    hwtest_str_copy(cfg->gateway, sizeof(cfg->gateway), gateway);
    hwtest_str_copy(cfg->name, sizeof(cfg->name), name);
    cfg->asset = asset;
    cfg->udp_port = udp_port;
    cfg->tcp_port = tcp_port;
    cfg->crc32 = 0U;

    if (config_validate(cfg) == 0U) {
        return 0U;
    }

    cfg->crc32 = config_crc32(cfg, sizeof(*cfg));
    return 1U;
}

static uint8_t config_save(const hwtest_flash_config_t *cfg, uint8_t *error_code)
{
    FLASH_EraseInitTypeDef erase;
    uint32_t sector_error = 0U;
    hwtest_flash_config_t verify;
    uint32_t offset;

    if (error_code != NULL) {
        *error_code = 0U;
    }

    boot_trace[14] = HWTEST_FLASH_CONFIG_BASE;
    boot_trace[15] = (uint32_t)sizeof(*cfg);

    {
        hwtest_flash_config_t tmp;
        if (cfg == NULL) {
            boot_trace[2] = 0x00000403U; /* SETUP_SAVE_VALIDATE_FAIL */
            boot_trace[11] = 2U;
            if (error_code != NULL) {
                *error_code = 2U;
            }
            return 0U;
        }

        memcpy(&tmp, cfg, sizeof(tmp));
        tmp.crc32 = 0U;
        if ((config_validate(&tmp) == 0U) ||
            (cfg->crc32 != config_crc32(&tmp, sizeof(tmp)))) {
            boot_trace[2] = 0x00000403U; /* SETUP_SAVE_VALIDATE_FAIL */
            boot_trace[11] = 2U;
            if (error_code != NULL) {
                *error_code = 2U;
            }
            return 0U;
        }
    }

    boot_trace[2] = 0x00000410U; /* FLASH_UNLOCK_ENTER */
    boot_trace[11] = 0U;
    if (HAL_FLASH_Unlock() != HAL_OK) {
        boot_trace[2] = 0x0000041FU; /* FLASH_UNLOCK_FAIL */
        boot_trace[11] = HAL_FLASH_GetError();
        if (error_code != NULL) {
            *error_code = 4U;
        }
        return 0U;
    }
    boot_trace[2] = 0x00000411U; /* FLASH_UNLOCK_OK */

    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.Sector = HWTEST_FLASH_CONFIG_SECTOR;
    erase.NbSectors = 1U;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;

    boot_trace[2] = 0x00000420U; /* FLASH_ERASE_ENTER */
    boot_trace[12] = 0U;
    if (HAL_FLASHEx_Erase(&erase, &sector_error) != HAL_OK) {
        boot_trace[2] = 0x0000042FU; /* FLASH_ERASE_FAIL */
        boot_trace[11] = HAL_FLASH_GetError();
        boot_trace[12] = sector_error;
        (void)HAL_FLASH_Lock();
        if (error_code != NULL) {
            *error_code = 3U;
        }
        return 0U;
    }
    boot_trace[2] = 0x00000421U; /* FLASH_ERASE_OK */

    boot_trace[2] = 0x00000430U; /* FLASH_WRITE_ENTER */
    for (offset = 0U; offset < sizeof(*cfg); offset += 4U) {
        uint32_t word;
        boot_trace[13] = offset;
        memcpy(&word, ((const uint8_t *)cfg) + offset, sizeof(word));
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, HWTEST_FLASH_CONFIG_BASE + offset, word) != HAL_OK) {
            boot_trace[2] = 0x0000043FU; /* FLASH_WRITE_FAIL */
            boot_trace[11] = HAL_FLASH_GetError();
            boot_trace[13] = offset;
            (void)HAL_FLASH_Lock();
            if (error_code != NULL) {
                *error_code = 4U;
            }
            return 0U;
        }
    }
    boot_trace[2] = 0x00000431U; /* FLASH_WRITE_OK */

    (void)HAL_FLASH_Lock();

    boot_trace[2] = 0x00000440U; /* FLASH_VERIFY_ENTER */
    if ((config_load(&verify) == 0U) || (memcmp(&verify, cfg, sizeof(verify)) != 0)) {
        boot_trace[2] = 0x0000044FU; /* FLASH_VERIFY_FAIL */
        boot_trace[11] = 5U;
        if (error_code != NULL) {
            *error_code = 5U;
        }
        return 0U;
    }
    boot_trace[2] = 0x00000441U; /* FLASH_VERIFY_OK */

    return 1U;
}

static void hwtest_append_char(char *out, size_t out_size, size_t *pos, char value)
{
    if ((out == NULL) || (pos == NULL) || (*pos >= (out_size - 1U))) {
        return;
    }

    out[*pos] = value;
    (*pos)++;
    out[*pos] = '\0';
}

static void hwtest_append_str(char *out, size_t out_size, size_t *pos, const char *value)
{
    if (value == NULL) {
        return;
    }

    while (*value != '\0') {
        hwtest_append_char(out, out_size, pos, *value);
        value++;
    }
}

static void hwtest_append_json_string(char *out, size_t out_size, size_t *pos, const char *value)
{
    hwtest_append_char(out, out_size, pos, '"');
    while ((value != NULL) && (*value != '\0')) {
        if ((*value == '"') || (*value == '\\')) {
            hwtest_append_char(out, out_size, pos, '\\');
        }
        hwtest_append_char(out, out_size, pos, *value);
        value++;
    }
    hwtest_append_char(out, out_size, pos, '"');
}

static void hwtest_append_u32(char *out, size_t out_size, size_t *pos, uint32_t value)
{
    char digits[10];
    size_t count = 0U;

    do {
        digits[count] = (char)('0' + (value % 10U));
        value /= 10U;
        count++;
    } while ((value != 0U) && (count < sizeof(digits)));

    while (count > 0U) {
        count--;
        hwtest_append_char(out, out_size, pos, digits[count]);
    }
}

static uint8_t hwtest_reply_fits(size_t pos, size_t out_size)
{
    return (pos < (out_size - 1U)) ? 1U : 0U;
}

static uint8_t hwtest_build_setup_dry_run_reply(const char *json, char *out, size_t out_size)
{
    char ip[20];
    char mask[20];
    char gateway[20];
    char name[32];
    uint32_t asset;
    uint32_t udp_port;
    uint32_t tcp_port;
    size_t pos = 0U;

    if ((out == NULL) || (out_size == 0U)) {
        return 0U;
    }

    if ((hwtest_json_get_string(json, "ip", ip, sizeof(ip)) == 0U) &&
        (hwtest_json_get_string(json, "net_ip", ip, sizeof(ip)) == 0U)) {
        ip[0] = '\0';
    }
    if ((hwtest_json_get_string(json, "mask", mask, sizeof(mask)) == 0U) &&
        (hwtest_json_get_string(json, "net_mask", mask, sizeof(mask)) == 0U)) {
        mask[0] = '\0';
    }
    if ((hwtest_json_get_string(json, "gateway", gateway, sizeof(gateway)) == 0U) &&
        (hwtest_json_get_string(json, "net_gw", gateway, sizeof(gateway)) == 0U)) {
        gateway[0] = '\0';
    }

    if ((ip[0] == '\0') ||
        (mask[0] == '\0') ||
        (gateway[0] == '\0') ||
        (hwtest_json_get_string(json, "name", name, sizeof(name)) == 0U) ||
        (hwtest_json_get_u32(json, "asset", &asset) == 0U) ||
        (hwtest_json_get_u32(json, "udp_port", &udp_port) == 0U) ||
        (hwtest_json_get_u32(json, "tcp_port", &tcp_port) == 0U) ||
        (hwtest_is_valid_ipv4_text(ip) == 0U) ||
        (hwtest_is_valid_ipv4_text(mask) == 0U) ||
        (hwtest_is_valid_ipv4_text(gateway) == 0U) ||
        (name[0] == '\0') ||
        (asset > 999999U) ||
        (udp_port == 0U) || (udp_port > 65535U) ||
        (tcp_port == 0U) || (tcp_port > 65535U)) {
        hwtest_append_str(out, out_size, &pos, "{\"cmd\":\"setup\",\"result\":1,\"dry_run\":1,\"error\":\"invalid_setup\"}\n\n");
    } else {
        hwtest_append_str(out, out_size, &pos, "{\"cmd\":\"setup\",\"result\":0,\"dry_run\":1,");
        hwtest_append_str(out, out_size, &pos, "\"ip\":");
        hwtest_append_json_string(out, out_size, &pos, ip);
        hwtest_append_str(out, out_size, &pos, ",\"mask\":");
        hwtest_append_json_string(out, out_size, &pos, mask);
        hwtest_append_str(out, out_size, &pos, ",\"gateway\":");
        hwtest_append_json_string(out, out_size, &pos, gateway);
        hwtest_append_str(out, out_size, &pos, ",\"name\":");
        hwtest_append_json_string(out, out_size, &pos, name);
        hwtest_append_str(out, out_size, &pos, ",\"asset\":");
        hwtest_append_u32(out, out_size, &pos, asset);
        hwtest_append_str(out, out_size, &pos, ",\"udp_port\":");
        hwtest_append_u32(out, out_size, &pos, udp_port);
        hwtest_append_str(out, out_size, &pos, ",\"tcp_port\":");
        hwtest_append_u32(out, out_size, &pos, tcp_port);
        hwtest_append_str(out, out_size, &pos, "}\n\n");
    }

    return hwtest_reply_fits(pos, out_size);
}

static uint8_t hwtest_build_setup_save_reply(const char *json, char *out, size_t out_size)
{
    hwtest_flash_config_t cfg;
    uint8_t error_code = 0U;
    const char *error = NULL;
    uint32_t result = 0U;
    size_t pos = 0U;

    if ((out == NULL) || (out_size == 0U)) {
        return 0U;
    }

    boot_trace[2] = 0x00000400U; /* SETUP_SAVE_CMD_REACHED */
    boot_trace[11] = 0U;
    boot_trace[12] = 0U;
    boot_trace[13] = 0U;
    boot_trace[14] = HWTEST_FLASH_CONFIG_BASE;
    boot_trace[15] = 0U;
    boot_trace[2] = 0x00000401U; /* SETUP_SAVE_PARSE_ENTER */

    if (hwtest_config_from_json(json, &cfg) == 0U) {
        result = 2U;
        error = "validation_failed";
        boot_trace[2] = 0x00000403U; /* SETUP_SAVE_VALIDATE_FAIL */
        boot_trace[11] = result;
    } else {
        boot_trace[2] = 0x00000402U; /* SETUP_SAVE_PARSE_OK */
        boot_trace[15] = cfg.crc32;
        if (config_save(&cfg, &error_code) == 0U) {
            result = error_code;
            if (result == 3U) {
                error = "flash_erase_failed";
            } else if (result == 4U) {
                error = "flash_write_failed";
            } else if (result == 5U) {
                error = "verify_failed";
            } else {
                result = 2U;
                error = "validation_failed";
            }
        }
    }

    if (result == 0U) {
        hwtest_append_str(out, out_size, &pos, "{\"cmd\":\"setup_save\",\"result\":0,\"saved\":1}\n\n");
    } else {
        hwtest_append_str(out, out_size, &pos, "{\"cmd\":\"setup_save\",\"result\":");
        hwtest_append_u32(out, out_size, &pos, result);
        hwtest_append_str(out, out_size, &pos, ",\"error\":");
        hwtest_append_json_string(out, out_size, &pos, error);
        hwtest_append_str(out, out_size, &pos, "}\n\n");
    }

    boot_trace[2] = 0x00000450U; /* SETUP_SAVE_REPLY_READY */
    boot_trace[11] = result;
    return hwtest_reply_fits(pos, out_size);
}

static uint8_t hwtest_build_unknown_cmd_reply(const char *cmd, char *out, size_t out_size)
{
    size_t pos = 0U;

    if ((out == NULL) || (out_size == 0U)) {
        return 0U;
    }

    if ((cmd == NULL) || (cmd[0] == '\0')) {
        cmd = "unknown";
    }

    hwtest_append_str(out, out_size, &pos, "{\"cmd\":");
    hwtest_append_json_string(out, out_size, &pos, cmd);
    hwtest_append_str(out, out_size, &pos, ",\"result\":1,\"error\":\"unknown_cmd\"}\n\n");

    return hwtest_reply_fits(pos, out_size);
}

static void hwtest_udp_rx(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *addr, u16_t port)
{
    static const char reply_json[] =
        "{\"cmd\":\"browse\","
        "\"cid0\":2752588,\"cid1\":842223886,\"cid2\":842347060,"
        "\"seq\":1,\"ts\":1,\"port\":0,"
        "\"name\":\"infopeak\",\"asset\":\"1016\","
        "\"tcp_port\":30625,\"udp_port\":30624,"
        "\"net_ip\":\"192.168.10.116\","
        "\"net_mask\":\"255.255.255.0\","
        "\"net_gw\":\"192.168.10.2\","
        "\"flags\":1,"
        "\"mac\":\"10:20:30:2C:63:76\","
        "\"app_id\":\"E2SUF4_BOOT\","
        "\"app_type\":21,"
        "\"ver_major\":1,\"ver_minor\":3,"
        "\"ver_maj\":1,\"ver_min\":3,"
        "\"version\":\"1.3\","
        "\"up_time\":1,"
        "\"in_machine_balance\":0,"
        "\"card\":\"no reader\","
        "\"result\":0}\n\n";
    static const char ping_reply_json[] = "{\"cmd\":\"ping\",\"result\":0}\n\n";
    char request_text[384];
    char command[32];
    char dynamic_reply[256];
    const char *reply_text = reply_json;
    u16_t reply_len = (u16_t)(sizeof(reply_json) - 1U);
    struct pbuf *reply;
    err_t send_err;

    (void)arg;

    boot_trace[10]++; /* total_udp_callbacks */
    boot_trace[2] = 0x00000350U; /* UDP_CALLBACK_REACHED */

    if ((p != NULL) && (p->payload != NULL)) {
        const uint8_t *bytes = (const uint8_t *)p->payload;
        boot_trace[3] = hwtest_read_le_prefix(bytes, p->len);
    }

    (void)hwtest_pbuf_to_text(p, request_text, (u16_t)sizeof(request_text));
    if (hwtest_json_get_string(request_text, "cmd", command, sizeof(command)) != 0U) {
        if (strcmp(command, "ping") == 0) {
            reply_text = ping_reply_json;
            reply_len = (u16_t)(sizeof(ping_reply_json) - 1U);
        } else if (strcmp(command, "browse") == 0) {
            reply_text = reply_json;
            reply_len = (u16_t)(sizeof(reply_json) - 1U);
        } else if (strcmp(command, "setup") == 0) {
            if (hwtest_build_setup_dry_run_reply(request_text, dynamic_reply, sizeof(dynamic_reply)) != 0U) {
                reply_text = dynamic_reply;
                reply_len = (u16_t)strlen(dynamic_reply);
            }
        } else if (strcmp(command, "setup_save") == 0) {
            if (hwtest_build_setup_save_reply(request_text, dynamic_reply, sizeof(dynamic_reply)) == 0U) {
                size_t fallback_pos = 0U;
                dynamic_reply[0] = '\0';
                hwtest_append_str(dynamic_reply, sizeof(dynamic_reply), &fallback_pos,
                                  "{\"cmd\":\"setup_save\",\"result\":2,\"error\":\"validation_failed\"}\n\n");
                boot_trace[2] = 0x00000450U;
                boot_trace[11] = 2U;
            }
            reply_text = dynamic_reply;
            reply_len = (u16_t)strlen(dynamic_reply);
        } else if (hwtest_build_unknown_cmd_reply(command, dynamic_reply, sizeof(dynamic_reply)) != 0U) {
            reply_text = dynamic_reply;
            reply_len = (u16_t)strlen(dynamic_reply);
        }
    } else if ((hwtest_pbuf_contains(p, "\"cmd\"") != 0U) &&
               (hwtest_pbuf_contains(p, "ping") != 0U)) {
        reply_text = ping_reply_json;
        reply_len = (u16_t)(sizeof(ping_reply_json) - 1U);
    }

    boot_trace[2] = 0x00000360U; /* UDP_REPLY_ENTER */
    if ((pcb != NULL) && (addr != NULL)) {
        reply = pbuf_alloc(PBUF_TRANSPORT, reply_len, PBUF_RAM);
        if (reply != NULL) {
            memcpy(reply->payload, reply_text, reply_len);
            boot_trace[3] = hwtest_read_le_prefix((const uint8_t *)reply->payload, reply->len); /* first reply bytes */
            boot_trace[2] = 0x00000370U; /* NETIF_OUTPUT_ENTER */
            send_err = udp_sendto(pcb, reply, addr, port);
            boot_trace[11] = (uint32_t)(int32_t)send_err; /* udp_sendto return code */
            if (send_err == ERR_OK) {
                boot_trace[17]++; /* udp_sendto_ok_count */
                boot_trace[2] = 0x00000361U; /* UDP_REPLY_SENT */
            } else {
                boot_trace[2] = 0x0000036FU; /* UDP_REPLY_FAIL */
            }
            pbuf_free(reply);
        } else {
            boot_trace[11] = 0xFFFFFFFEU; /* pbuf_alloc failed */
            boot_trace[2] = 0x0000036FU; /* UDP_REPLY_FAIL */
        }
    } else {
        boot_trace[11] = 0xFFFFFFFDU; /* missing pcb or remote address */
        boot_trace[2] = 0x0000036FU; /* UDP_REPLY_FAIL */
    }

    if (p != NULL) {
        pbuf_free(p);
    }
}

static void hwtest_lwip_input(void)
{
    struct pbuf *p = NULL;

    do {
        err_t input_err;
        HAL_StatusTypeDef read_status;
        uint8_t is_target_udp;

        p = NULL;
        boot_trace[4]++; /* total_loop_iterations */
        read_status = HAL_ETH_ReadData(&hwtest_eth, (void **)&p);
        if (read_status == HAL_OK) {
            boot_trace[5]++; /* total_hal_eth_read_ok */
        }

        if (p != NULL) {
            boot_trace[6]++; /* total_mac_frames_received */
            is_target_udp = hwtest_frame_is_udp_dst_30624(p);
            if (is_target_udp != 0U) {
                boot_trace[2] = 0x00000354U; /* NETIF_INPUT_CALLED */
            }

            input_err = hwtest_netif.input(p, &hwtest_netif);
            if (input_err == ERR_OK) {
                if ((is_target_udp != 0U) && (boot_trace[10] == 0U)) {
                    boot_trace[2] = 0x00000355U; /* NETIF_INPUT_RETURNED_OK */
                }
            } else {
                if (is_target_udp != 0U) {
                    boot_trace[2] = 0x00000356U; /* NETIF_INPUT_RETURNED_ERROR */
                }
                pbuf_free(p);
            }
        }
    } while (p != NULL);
}

static uint8_t seven_segment_pattern(char c)
{
    switch (c) {
    case '0': return 0x3FU;
    case '1': return 0x06U;
    case '2': return 0x5BU;
    case '3': return 0x4FU;
    case '4': return 0x66U;
    case '5': return 0x6DU;
    case '6': return 0x7DU;
    case '7': return 0x07U;
    case '8': return 0x7FU;
    case '9': return 0x6FU;
    case 'b':
    case 'B': return 0x7CU;
    case 'd':
    case 'D': return 0x5EU;
    case 'E': return 0x79U;
    case 'F': return 0x71U;
    case 'H': return 0x76U;
    case 'I': return 0x06U;
    case 'L': return 0x38U;
    case 'N': return 0x54U;
    case 'P': return 0x73U;
    case '-': return 0x40U;
    case 'r':
    case 'R': return 0x50U;
    case 'S': return 0x6DU;
    case 'U': return 0x3EU;
    default:  return 0x00U;
    }
}

static GPIO_PinState display_segment_state(uint8_t enabled)
{
    uint8_t active_low = display_polarity_phase & 0x01U;
    return ((enabled != 0U) ^ (active_low != 0U)) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

static GPIO_PinState display_digit_state(uint8_t enabled)
{
    uint8_t active_low = (display_polarity_phase & 0x02U) ? 1U : 0U;
    return ((enabled != 0U) ^ (active_low != 0U)) ? GPIO_PIN_SET : GPIO_PIN_RESET;
}

static void board_display_digits_off(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, display_digit_state(0U));
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, display_digit_state(0U));
}

static void board_display_segments(uint8_t pattern)
{
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, display_segment_state((pattern & 0x01U) != 0U));  /* A */
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, display_segment_state((pattern & 0x02U) != 0U));  /* B */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_12, display_segment_state((pattern & 0x04U) != 0U)); /* C */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, display_segment_state((pattern & 0x08U) != 0U)); /* D */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, display_segment_state((pattern & 0x10U) != 0U)); /* E */
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, display_segment_state((pattern & 0x20U) != 0U));  /* F */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_15, display_segment_state((pattern & 0x40U) != 0U)); /* G */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, display_segment_state(0U));                      /* DP */
}

static void board_display_refresh(void)
{
    char c;

    board_display_digits_off();

    if (display_digit == 0U) {
        c = display_left;
        display_digit = 1U;
        board_display_segments(seven_segment_pattern(c));
        HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, display_digit_state(1U));
    } else {
        c = display_right;
        display_digit = 0U;
        board_display_segments(seven_segment_pattern(c));
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, display_digit_state(1U));
    }
}

static void board_display_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;

    gpio.Pin = GPIO_PIN_8;
    HAL_GPIO_Init(GPIOA, &gpio);

    gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9;
    HAL_GPIO_Init(GPIOC, &gpio);

    gpio.Pin = GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOD, &gpio);

    board_display_digits_off();
    board_display_segments(0U);
    board_display_code('F', 'U');
}

static void board_diag_uart2_init_hsi(void)
{
#if SMIB_ENABLE_USART2_PD5_PD6_DIAG
    RCC_AHB1ENR |= (1UL << 3);   /* GPIOD clock */
    RCC_APB1ENR |= (1UL << 17);  /* USART2 clock */

    GPIOD_MODER &= ~((3UL << (5U * 2U)) | (3UL << (6U * 2U)));
    GPIOD_MODER |=  ((2UL << (5U * 2U)) | (2UL << (6U * 2U)));

    GPIOD_AFRL &= ~((0xFUL << (4U * 5U)) | (0xFUL << (4U * 6U)));
    GPIOD_AFRL |=  ((7UL << (4U * 5U)) | (7UL << (4U * 6U)));

    /* Early 115200 baud while still running from reset-default 16 MHz HSI. */
    USART2_BRR = 0x008BU;
    USART2_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
#endif
}

static void board_diag_uart2_init_pll(void)
{
#if SMIB_ENABLE_USART2_PD5_PD6_DIAG
    /*
     * 115200 baud with USART2 on APB1 at 42 MHz after board_clock_config().
     */
    USART2_BRR = 0x016DU;
    USART2_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
#endif
}

static HAL_StatusTypeDef board_clock_config_hse(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLM = 25;
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        return HAL_ERROR;
    }

    clk.ClockType = RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_PCLK1 |
                    RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

static HAL_StatusTypeDef board_clock_config_hsi(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    osc.PLL.PLLM = 16;
    osc.PLL.PLLN = 336;
    osc.PLL.PLLP = RCC_PLLP_DIV2;
    osc.PLL.PLLQ = 7;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK) {
        return HAL_ERROR;
    }

    clk.ClockType = RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_HCLK |
                    RCC_CLOCKTYPE_PCLK1 |
                    RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV4;
    clk.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) {
        return HAL_ERROR;
    }

    return HAL_OK;
}

static void board_clock_config(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    if (board_clock_config_hse() == HAL_OK) {
        return;
    }

    if (board_clock_config_hsi() == HAL_OK) {
        return;
    }

    Error_Handler();
}

void board_init(void)
{
#ifdef SMIB_HWTEST_HAL_INIT_ONLY
    board_trace_mark(0x00000150U);
    HAL_Init();
    boot_trace[0] = 0x534D4942U; /* SMIB */
    boot_trace[1] = 0x00000001U; /* Trace version */
    boot_trace[2] = 0x00000151U; /* HAL_INIT_DONE */
    boot_trace[3] = 0x52455354U; /* REST */
    for (;;) {
    }
#elif defined(SMIB_HWTEST_BOARD_INIT_MINIMAL)
    board_trace_mark(0x00000210U); /* BOARD_INIT_ENTER */
    HAL_Init();
    boot_trace[0] = 0x534D4942U; /* SMIB */
    boot_trace[1] = 0x00000001U; /* Trace version */
    boot_trace[3] = 0x52455354U; /* REST */

    board_trace_mark(0x00000220U); /* GPIO_INIT_ENTER */
    board_display_init();

    RCC_AHB1ENR |= (1UL << 0) | (1UL << 1) | (1UL << 3); /* GPIOA/GPIOB/GPIOD clock */

    /* Boot/config buttons: PB1 and PB2, external pull-down, pressed = high. */
    GPIOB_MODER &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    GPIOB_PUPDR &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    board_trace_mark(0x00000221U); /* GPIO_INIT_DONE */

    board_trace_mark(0x00000211U); /* BOARD_INIT_DONE */
    for (;;) {
        board_display_force_refresh();
        board_delay(4000U);
    }
#elif defined(SMIB_HWTEST_CLOCK_CONFIG_ONLY)
    board_trace_mark(0x00000210U); /* BOARD_INIT_ENTER */
    HAL_Init();
    boot_trace[0] = 0x534D4942U; /* SMIB */
    boot_trace[1] = 0x00000001U; /* Trace version */
    boot_trace[3] = 0x52455354U; /* REST */

    board_trace_mark(0x00000220U); /* GPIO_INIT_ENTER */
    board_display_init();

    RCC_AHB1ENR |= (1UL << 0) | (1UL << 1) | (1UL << 3); /* GPIOA/GPIOB/GPIOD clock */

    /* Boot/config buttons: PB1 and PB2, external pull-down, pressed = high. */
    GPIOB_MODER &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    GPIOB_PUPDR &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    board_trace_mark(0x00000221U); /* GPIO_INIT_DONE */
    board_trace_mark(0x00000211U); /* BOARD_INIT_DONE */

    board_trace_mark(0x00000230U); /* CLOCK_CONFIG_ENTER */
    if ((board_clock_config_hse() == HAL_OK) || (board_clock_config_hsi() == HAL_OK)) {
        board_trace_mark(0x00000231U); /* CLOCK_CONFIG_DONE */
    } else {
        board_trace_mark(0x0000023FU); /* CLOCK_CONFIG_FAIL */
    }

    for (;;) {
        board_display_force_refresh();
        board_delay(4000U);
    }
#elif defined(SMIB_HWTEST_ETH_GPIO_ONLY) || defined(SMIB_HWTEST_ETH_CLOCKS_ONLY) || defined(SMIB_HWTEST_HAL_ETH_INIT_ONLY) || defined(SMIB_HWTEST_PHY_SCAN_ONLY) || defined(SMIB_HWTEST_HAL_ETH_START_ONLY) || defined(SMIB_HWTEST_PHY_LINK_ONLY) || defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
    GPIO_InitTypeDef gpio = {0};

    board_trace_mark(0x00000210U); /* BOARD_INIT_ENTER */
    HAL_Init();
    boot_trace[0] = 0x534D4942U; /* SMIB */
    boot_trace[1] = 0x00000001U; /* Trace version */
    boot_trace[3] = 0x52455354U; /* REST */

    board_trace_mark(0x00000220U); /* GPIO_INIT_ENTER */
    board_display_init();

    RCC_AHB1ENR |= (1UL << 0) | (1UL << 1) | (1UL << 3); /* GPIOA/GPIOB/GPIOD clock */

    /* Boot/config buttons: PB1 and PB2, external pull-down, pressed = high. */
    GPIOB_MODER &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    GPIOB_PUPDR &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    board_trace_mark(0x00000221U); /* GPIO_INIT_DONE */
    board_trace_mark(0x00000211U); /* BOARD_INIT_DONE */

    board_trace_mark(0x00000230U); /* CLOCK_CONFIG_ENTER */
    if ((board_clock_config_hse() == HAL_OK) || (board_clock_config_hsi() == HAL_OK)) {
        board_trace_mark(0x00000231U); /* CLOCK_CONFIG_DONE */
    } else {
        board_trace_mark(0x0000023FU); /* CLOCK_CONFIG_FAIL */
        for (;;) {
            board_display_force_refresh();
            board_delay(4000U);
        }
    }

    board_trace_mark(0x00000240U); /* ETH_GPIO_ENTER */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();

    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF11_ETH;

    /* PA1 REF_CLK, PA2 MDIO, PA7 CRS_DV */
    gpio.Pin = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* PB11 TX_EN, PB12 TXD0, PB13 TXD1 */
    gpio.Pin = GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;
    HAL_GPIO_Init(GPIOB, &gpio);

    /* PC1 MDC, PC4 RXD0, PC5 RXD1 */
    gpio.Pin = GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5;
    HAL_GPIO_Init(GPIOC, &gpio);

    (void)SMIB_PIN_ETH_REF_CLK_PIN;
    (void)SMIB_PIN_ETH_MDIO_PIN;
    (void)SMIB_PIN_ETH_MDC_PIN;
    (void)SMIB_PIN_ETH_CRS_DV_PIN;
    (void)SMIB_PIN_ETH_RXD0_PIN;
    (void)SMIB_PIN_ETH_RXD1_PIN;
    (void)SMIB_PIN_ETH_TX_EN_PIN;
    (void)SMIB_PIN_ETH_TXD0_PIN;
    (void)SMIB_PIN_ETH_TXD1_PIN;

    board_trace_mark(0x00000241U); /* ETH_GPIO_DONE */

#if defined(SMIB_HWTEST_ETH_CLOCKS_ONLY) || defined(SMIB_HWTEST_HAL_ETH_INIT_ONLY) || defined(SMIB_HWTEST_PHY_SCAN_ONLY) || defined(SMIB_HWTEST_HAL_ETH_START_ONLY) || defined(SMIB_HWTEST_PHY_LINK_ONLY) || defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
    board_trace_mark(0x00000250U); /* ETH_CLOCKS_ENTER */
    {
        const uint32_t eth_clock_mask = (1UL << 25) | (1UL << 26) | (1UL << 27);
        RCC_AHB1ENR |= eth_clock_mask; /* ETHMACEN, ETHMACTXEN, ETHMACRXEN */
        __asm volatile ("dsb");
        if ((RCC_AHB1ENR & eth_clock_mask) == eth_clock_mask) {
            board_trace_mark(0x00000251U); /* ETH_CLOCKS_DONE */
        } else {
            board_trace_mark(0x0000025FU); /* ETH_CLOCKS_FAIL */
        }
    }
#endif

#if defined(SMIB_HWTEST_HAL_ETH_INIT_ONLY) || defined(SMIB_HWTEST_PHY_SCAN_ONLY) || defined(SMIB_HWTEST_HAL_ETH_START_ONLY) || defined(SMIB_HWTEST_PHY_LINK_ONLY) || defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
    board_trace_mark(0x00000260U); /* HAL_ETH_INIT_ENTER */
    hwtest_eth.Instance = ETH;
    hwtest_eth.Init.MACAddr = hwtest_mac_addr;
    hwtest_eth.Init.MediaInterface = HAL_ETH_RMII_MODE;
    hwtest_eth.Init.TxDesc = hwtest_dma_tx_desc;
    hwtest_eth.Init.RxDesc = hwtest_dma_rx_desc;
    hwtest_eth.Init.RxBuffLen = ETH_RX_BUF_SIZE;
    board_trace_detail(0x45544800U); /* ETH */
    if (HAL_ETH_Init(&hwtest_eth) == HAL_OK) {
        board_trace_mark(0x00000261U); /* HAL_ETH_INIT_DONE */
    } else {
        board_trace_detail(HAL_ETH_GetError(&hwtest_eth));
        board_trace_mark(0x0000026FU); /* HAL_ETH_INIT_FAIL */
    }
#endif

#if defined(SMIB_HWTEST_PHY_SCAN_ONLY) || defined(SMIB_HWTEST_HAL_ETH_START_ONLY) || defined(SMIB_HWTEST_PHY_LINK_ONLY) || defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
    board_trace_mark(0x00000270U); /* PHY_SCAN_ENTER */
    {
        uint32_t id1 = 0U;
        uint32_t id2 = 0U;
        uint32_t bsr = 0U;
        uint32_t phy_addr = 0xFFFFFFFFU;
        uint8_t found = 0U;

        for (uint32_t addr = 0U; addr < 32U; ++addr) {
            board_trace_detail(addr);
            if (HAL_ETH_ReadPHYRegister(&hwtest_eth, addr, HWTEST_PHY_ID1_REG, &id1) != HAL_OK) {
                continue;
            }
            if (HAL_ETH_ReadPHYRegister(&hwtest_eth, addr, HWTEST_PHY_ID2_REG, &id2) != HAL_OK) {
                continue;
            }
            if ((id1 != 0U) && (id1 != 0xFFFFU) && (id2 != 0U) && (id2 != 0xFFFFU)) {
                (void)HAL_ETH_ReadPHYRegister(&hwtest_eth, addr, HWTEST_PHY_BSR_REG, &bsr);
                phy_addr = addr;
                boot_trace[3] = phy_addr;
                boot_trace[5] = id1;
                boot_trace[6] = id2;
                boot_trace[7] = bsr;
                board_trace_mark(0x00000271U); /* PHY_FOUND */
                found = 1U;
                break;
            }
        }

        if (found == 0U) {
            boot_trace[3] = 0xFFFFFFFFU;
            boot_trace[5] = id1;
            boot_trace[6] = id2;
            boot_trace[7] = bsr;
            board_trace_mark(0x0000027FU); /* PHY_NOT_FOUND */
        }

#if defined(SMIB_HWTEST_HAL_ETH_START_ONLY) || defined(SMIB_HWTEST_PHY_LINK_ONLY) || defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
        if (found != 0U) {
            board_trace_mark(0x00000280U); /* HAL_ETH_START_ENTER */
            if (HAL_ETH_Start(&hwtest_eth) == HAL_OK) {
                board_trace_mark(0x00000281U); /* HAL_ETH_START_DONE */
            } else {
                boot_trace[8] = HAL_ETH_GetError(&hwtest_eth);
                board_trace_mark(0x0000028FU); /* HAL_ETH_START_FAIL */
            }
        }
#endif

#if defined(SMIB_HWTEST_PHY_LINK_ONLY) || defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
        if (found != 0U) {
            uint32_t bsr_first = 0U;
            uint32_t bsr_second = 0U;

            board_trace_mark(0x00000290U); /* PHY_LINK_CHECK_ENTER */
            (void)HAL_ETH_ReadPHYRegister(&hwtest_eth, phy_addr, HWTEST_PHY_BSR_REG, &bsr_first);
            (void)HAL_ETH_ReadPHYRegister(&hwtest_eth, phy_addr, HWTEST_PHY_BSR_REG, &bsr_second);
            boot_trace[7] = bsr_first;
            boot_trace[8] = bsr_second;
            if ((bsr_second & 0x0004U) != 0U) {
                board_trace_mark(0x00000291U); /* PHY_LINK_UP */
            } else {
                board_trace_mark(0x00000292U); /* PHY_LINK_DOWN */
            }
        }
#endif
#if defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
        if (found != 0U) {
            ip4_addr_t ip;
            ip4_addr_t mask;
            ip4_addr_t gateway;

            IP4_ADDR(&ip, 192, 168, 10, 116);
            IP4_ADDR(&mask, 255, 255, 255, 0);
            IP4_ADDR(&gateway, 192, 168, 10, 2);
            boot_trace[9] = ip.addr;
            boot_trace[10] = mask.addr;
            boot_trace[11] = gateway.addr;

            board_trace_mark(0x00000300U); /* LWIP_INIT_ENTER */
            lwip_init();
            board_trace_mark(0x00000301U); /* LWIP_INIT_DONE */

            board_trace_mark(0x00000310U); /* NETIF_ADD_ENTER */
            if (netif_add(&hwtest_netif, &ip, &mask, &gateway, &hwtest_eth, smib_lwipif_init, ethernet_input) != NULL) {
                board_trace_mark(0x00000311U); /* NETIF_ADD_DONE */
                netif_set_default(&hwtest_netif);
                netif_set_up(&hwtest_netif);
                board_trace_mark(0x00000320U); /* NETIF_UP_DONE */
                netif_set_link_up(&hwtest_netif);
                board_trace_mark(0x00000330U); /* NETIF_LINK_UP_DONE */
#if defined(SMIB_HWTEST_UDP_RX_ONLY)
                (void)HAL_ETH_Stop(&hwtest_eth);
                if (HAL_ETH_Start(&hwtest_eth) == HAL_OK) {
                    board_trace_mark(0x00000333U); /* ETH_RX_RESTART_DONE */
                } else {
                    board_trace_mark(0x0000033FU); /* ETH_RX_RESTART_FAIL */
                }
#endif
#if defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
                board_trace_mark(0x00000340U); /* UDP_BIND_ENTER */
                hwtest_udp_pcb = udp_new();
                if (hwtest_udp_pcb == NULL) {
                    board_trace_detail(0xFFFFFFFEU);
                    board_trace_mark(0x0000034FU); /* UDP_BIND_FAIL */
                } else {
                    err_t udp_err = udp_bind(hwtest_udp_pcb, IP_ADDR_ANY, 30624U);
                    boot_trace[11] = (uint32_t)(int32_t)udp_err; /* udp_bind return code */
                    if (udp_err == ERR_OK) {
#if defined(SMIB_HWTEST_UDP_RX_ONLY)
                        for (uint32_t i = 4U; i < 64U; ++i) {
                            boot_trace[i] = 0U;
                        }
                        udp_recv(hwtest_udp_pcb, hwtest_udp_rx, NULL);
#endif
                        boot_trace[2] = 0x00000341U; /* UDP_BIND_DONE */
                    } else {
                        board_trace_detail((uint32_t)(int32_t)udp_err);
                        udp_remove(hwtest_udp_pcb);
                        hwtest_udp_pcb = NULL;
                        board_trace_mark(0x0000034FU); /* UDP_BIND_FAIL */
                    }
                }
#endif
            } else {
                board_trace_mark(0x0000031FU); /* NETIF_ADD_FAIL */
            }
        }
#endif
    }
#endif

#if defined(SMIB_HWTEST_UDP_RX_ONLY)
    for (;;) {
        hwtest_lwip_input();
        sys_check_timeouts();
        board_display_force_refresh();
        board_delay(4000U);
    }
#else
    for (;;) {
        board_display_force_refresh();
        board_delay(4000U);
    }
#endif
#else
    board_trace_mark(0x00000130U);
    HAL_Init();
    boot_trace[0] = 0x534D4942U; /* SMIB */
    boot_trace[1] = 0x00000001U; /* Trace version */
    boot_trace[2] = 0x00000140U; /* HAL_INIT_DONE */
    boot_trace[3] = 0x00000000U; /* Detail */
    board_diag_uart2_init_hsi();
    board_puts("BOOT_START\n");
    board_display_init();
    board_clock_config();
    board_diag_uart2_init_pll();
    board_puts("CLOCK_OK\n");

    RCC_AHB1ENR |= (1UL << 0) | (1UL << 1) | (1UL << 3); /* GPIOA/GPIOB/GPIOD clock */

    /* Boot/config buttons: PB1 and PB2, external pull-down, pressed = high. */
    GPIOB_MODER &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    GPIOB_PUPDR &= ~((3UL << (1U * 2U)) | (3UL << (2U * 2U)));
    board_puts("GPIO_OK\n");

#if SMIB_ENABLE_SAS_UART_DEBUG
    /*
     * SAS/debug UART on PB6/PB7 uses USART1. This gives a direct bootloader
     * console while Ethernet bring-up is still under test.
     */
    RCC_APB2ENR |= (1UL << 4);  /* USART1 clock */

    GPIOB_MODER &= ~((3UL << (6U * 2U)) | (3UL << (7U * 2U)));
    GPIOB_MODER |=  ((2UL << (6U * 2U)) | (2UL << (7U * 2U)));

    GPIOB_AFRL &= ~((0xFUL << (4U * 6U)) | (0xFUL << (4U * 7U)));
    GPIOB_AFRL |=  ((7UL << (4U * 6U)) | (7UL << (4U * 7U)));

    /* 115200 baud with USART1 on APB2 at 84 MHz after board_clock_config(). */
    USART1_BRR = 0x02D9UL;
    USART1_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
#endif

#if SMIB_ENABLE_CONFLICTING_USART2_DEBUG
    /*
     * USART2 uses PA2/PA3. The real board schematic assigns PA2 to ETH_MDIO,
     * so this debug UART must stay disabled for Ethernet builds.
     */
    RCC_APB1ENR |= (1UL << 17);  /* USART2 clock */

    GPIOA_MODER &= ~((3UL << (2U * 2U)) | (3UL << (3U * 2U)));
    GPIOA_MODER |=  ((2UL << (2U * 2U)) | (2UL << (3U * 2U)));

    GPIOA_AFRL &= ~((0xFUL << (4U * 2U)) | (0xFUL << (4U * 3U)));
    GPIOA_AFRL |=  ((7UL << (4U * 2U)) | (7UL << (4U * 3U)));

    /* Assumes 16 MHz HSI for the first Renode/bootstrap milestone. */
    USART2_BRR = 0x0683UL; /* 9600 baud at 16 MHz */
    USART2_CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;
#endif
#endif
}

void board_trace_mark(uint32_t code)
{
    boot_trace[2] = code;
    boot_trace[4] = board_millis();
}

void board_trace_detail(uint32_t detail)
{
    boot_trace[3] = detail;
}

void board_trace_set(uint32_t index, uint32_t value)
{
    if (index < 64U) {
        boot_trace[index] = value;
    }
}

void board_trace_inc(uint32_t index)
{
    if (index < 64U) {
        ++boot_trace[index];
    }
}

void board_trace_runtime_snapshot(void)
{
    uint32_t msp;
    uint32_t psp;
    uint32_t control;

    __asm volatile ("mrs %0, msp" : "=r" (msp));
    __asm volatile ("mrs %0, psp" : "=r" (psp));
    __asm volatile ("mrs %0, control" : "=r" (control));

    boot_trace[10] = msp;
    boot_trace[11] = psp;
    boot_trace[12] = control;
    boot_trace[13] = SCB->VTOR;
}

void board_fault_record(uint32_t code)
{
    volatile uint32_t *scb = (volatile uint32_t *)0xE000ED00UL;

    board_trace_mark(code);
    boot_trace[5] = scb[0x28U / 4U]; /* CFSR */
    boot_trace[6] = scb[0x2CU / 4U]; /* HFSR */
    boot_trace[7] = scb[0x30U / 4U]; /* DFSR */
    boot_trace[8] = scb[0x34U / 4U]; /* MMFAR */
    boot_trace[9] = scb[0x38U / 4U]; /* BFAR */
}

void board_fault_record_stack(uint32_t code, const uint32_t *stacked)
{
    uintptr_t sp = (uintptr_t)stacked;

    board_fault_record(code);
    boot_trace[10] = (uint32_t)sp; /* Exception stack frame pointer */

    if ((sp >= 0x20000040UL) && (sp <= (0x20020000UL - 32UL))) {
        boot_trace[11] = stacked[6]; /* Stacked PC */
        boot_trace[12] = stacked[5]; /* Stacked LR */
        boot_trace[13] = stacked[7]; /* Stacked xPSR */
        boot_trace[14] = stacked[0]; /* Stacked R0 */
        boot_trace[15] = stacked[1]; /* Stacked R1 */
    } else {
        boot_trace[11] = 0xBAD5F00DU; /* Invalid stacked SP */
        boot_trace[12] = 0U;
        boot_trace[13] = 0U;
        boot_trace[14] = 0U;
        boot_trace[15] = 0U;
    }
}

void board_putc(char c)
{
#if SMIB_ENABLE_SAS_UART_DEBUG
    uint32_t timeout = UART_TX_TIMEOUT_LOOPS;
    while (((USART1_SR & USART_SR_TXE) == 0U) && (timeout-- != 0U)) {
    }
    if (timeout == 0U) {
        return;
    }
    USART1_DR = (uint32_t)(uint8_t)c;
#elif SMIB_ENABLE_USART2_PD5_PD6_DIAG
    uint32_t timeout = UART_TX_TIMEOUT_LOOPS;
    while (((USART2_SR & USART_SR_TXE) == 0U) && (timeout-- != 0U)) {
    }
    if (timeout == 0U) {
        return;
    }
    USART2_DR = (uint32_t)(uint8_t)c;
#elif SMIB_ENABLE_CONFLICTING_USART2_DEBUG
    uint32_t timeout = UART_TX_TIMEOUT_LOOPS;
    while (((USART2_SR & USART_SR_TXE) == 0U) && (timeout-- != 0U)) {
    }
    if (timeout == 0U) {
        return;
    }
    USART2_DR = (uint32_t)(uint8_t)c;
#else
    (void)c;
#endif
}

void board_puts(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            board_putc('\r');
        }
        board_putc(*text++);
    }
}

int board_getc_nonblocking(void)
{
#if SMIB_ENABLE_SAS_UART_DEBUG
    if ((USART1_SR & USART_SR_RXNE) == 0U) {
        return -1;
    }
    return (int)(USART1_DR & 0xFFU);
#elif SMIB_ENABLE_USART2_PD5_PD6_DIAG
    if ((USART2_SR & USART_SR_RXNE) == 0U) {
        return -1;
    }
    return (int)(USART2_DR & 0xFFU);
#elif SMIB_ENABLE_CONFLICTING_USART2_DEBUG
    if ((USART2_SR & USART_SR_RXNE) == 0U) {
        return -1;
    }
    return (int)(USART2_DR & 0xFFU);
#else
    return -1;
#endif
}

uint8_t board_boot_buttons_pressed(void)
{
    const uint32_t mask = (1UL << 1) | (1UL << 2);
    return (GPIOB_IDR & mask) == mask ? 1U : 0U;
}

uint32_t board_millis(void)
{
    return ticks;
}

void board_display_code(char left, char right)
{
    display_left = left;
    display_right = right;
}

void board_display_force_refresh(void)
{
    board_display_refresh();
}

void board_fault_halt(char left, char right)
{
    board_display_code(left, right);
    for (;;) {
        board_display_force_refresh();
        for (volatile uint32_t i = 0U; i < 4000U; ++i) {
            __asm volatile ("nop");
        }
    }
}

void board_tick(void)
{
    ++ticks;

    ++display_polarity_ticks;
    if (display_polarity_ticks >= 1000U) {
        display_polarity_ticks = 0U;
        display_polarity_phase = (uint8_t)((display_polarity_phase + 1U) & 0x03U);
    }

    board_display_refresh();
}

void board_delay(volatile uint32_t loops)
{
    while (loops-- != 0U) {
        __asm volatile ("nop");
    }
    board_tick();
}










