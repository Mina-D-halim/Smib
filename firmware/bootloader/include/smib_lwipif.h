#ifndef SMIB_LWIPIF_H
#define SMIB_LWIPIF_H

#include "lwip/err.h"
#include "lwip/netif.h"

err_t smib_lwipif_init(struct netif *netif);
void smib_lwipif_input(struct netif *netif);

#endif
