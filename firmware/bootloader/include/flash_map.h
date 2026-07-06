#ifndef SMIB_FLASH_MAP_H
#define SMIB_FLASH_MAP_H

#include <stdbool.h>
#include <stdint.h>

bool flash_map_application_is_valid(void);
void flash_map_jump_to_application(void);
uint32_t flash_map_crc32(const void *data, uint32_t length);

#endif
