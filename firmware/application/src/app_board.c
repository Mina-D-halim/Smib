#include "app_board.h"
#include <stdint.h>

#define PERIPH_BASE        0x40000000UL
#define AHB1PERIPH_BASE    (PERIPH_BASE + 0x00020000UL)
#define APB1PERIPH_BASE    PERIPH_BASE
#define RCC_BASE           (AHB1PERIPH_BASE + 0x3800UL)
#define GPIOA_BASE         (AHB1PERIPH_BASE + 0x0000UL)
#define USART2_BASE        (APB1PERIPH_BASE + 0x4400UL)
#define REG32(addr)        (*(volatile uint32_t *)(addr))
#define RCC_AHB1ENR        REG32(RCC_BASE + 0x30UL)
#define RCC_APB1ENR        REG32(RCC_BASE + 0x40UL)
#define GPIOA_MODER        REG32(GPIOA_BASE + 0x00UL)
#define GPIOA_AFRL         REG32(GPIOA_BASE + 0x20UL)
#define USART2_SR          REG32(USART2_BASE + 0x00UL)
#define USART2_DR          REG32(USART2_BASE + 0x04UL)
#define USART2_BRR         REG32(USART2_BASE + 0x08UL)
#define USART2_CR1         REG32(USART2_BASE + 0x0CUL)
#define USART_SR_TXE       (1UL << 7)
#define USART_CR1_UE       (1UL << 13)
#define USART_CR1_TE       (1UL << 3)

void app_board_init(void)
{
    RCC_AHB1ENR |= (1UL << 0);
    RCC_APB1ENR |= (1UL << 17);
    GPIOA_MODER &= ~(3UL << (2U * 2U));
    GPIOA_MODER |=  (2UL << (2U * 2U));
    GPIOA_AFRL &= ~(0xFUL << (4U * 2U));
    GPIOA_AFRL |=  (7UL << (4U * 2U));
    USART2_BRR = 0x0683UL;
    USART2_CR1 = USART_CR1_UE | USART_CR1_TE;
}

static void app_putc(char c)
{
    while ((USART2_SR & USART_SR_TXE) == 0U) {
    }
    USART2_DR = (uint32_t)(uint8_t)c;
}

void app_board_puts(const char *text)
{
    while (*text != '\0') {
        if (*text == '\n') {
            app_putc('\r');
        }
        app_putc(*text++);
    }
}


