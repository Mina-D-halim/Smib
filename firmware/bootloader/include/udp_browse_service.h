#ifndef SMIB_UDP_BROWSE_SERVICE_H
#define SMIB_UDP_BROWSE_SERVICE_H

#include <stdint.h>

void udp_browse_service_init(void);
void udp_browse_service_poll(void);
uint8_t udp_browse_service_is_ready(void);

#endif
