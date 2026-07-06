#ifndef SMIB_ETH_SERVICE_H
#define SMIB_ETH_SERVICE_H

#include <stdint.h>

#include "stm32f4xx_hal.h"

void eth_service_init(void);
void eth_service_poll(void);
uint8_t eth_service_is_ready(void);
ETH_HandleTypeDef *eth_service_hal_handle(void);
const uint8_t *eth_service_mac_addr(void);

#endif
