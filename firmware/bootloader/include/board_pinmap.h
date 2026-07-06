#ifndef SMIB_BOARD_PINMAP_H
#define SMIB_BOARD_PINMAP_H

/*
 * Confirmed from Schematic.pdf.
 *
 * Ethernet PHY: LAN8720A family, RMII mode.
 * MCU HSE: PH0/PH1, 25 MHz crystal.
 */

#define SMIB_PIN_ETH_REF_CLK_PORT  A
#define SMIB_PIN_ETH_REF_CLK_PIN   1U
#define SMIB_PIN_ETH_MDIO_PORT     A
#define SMIB_PIN_ETH_MDIO_PIN      2U
#define SMIB_PIN_ETH_MDC_PORT      C
#define SMIB_PIN_ETH_MDC_PIN       1U
#define SMIB_PIN_ETH_CRS_DV_PORT   A
#define SMIB_PIN_ETH_CRS_DV_PIN    7U
#define SMIB_PIN_ETH_RXD0_PORT     C
#define SMIB_PIN_ETH_RXD0_PIN      4U
#define SMIB_PIN_ETH_RXD1_PORT     C
#define SMIB_PIN_ETH_RXD1_PIN      5U
#define SMIB_PIN_ETH_TX_EN_PORT    B
#define SMIB_PIN_ETH_TX_EN_PIN     11U
#define SMIB_PIN_ETH_TXD0_PORT     B
#define SMIB_PIN_ETH_TXD0_PIN      12U
#define SMIB_PIN_ETH_TXD1_PORT     B
#define SMIB_PIN_ETH_TXD1_PIN      13U

#define SMIB_PIN_BUTTON1_PORT      B
#define SMIB_PIN_BUTTON1_PIN       1U
#define SMIB_PIN_BUTTON2_PORT      B
#define SMIB_PIN_BUTTON2_PIN       2U

#define SMIB_PIN_SAS_TX_PORT       B
#define SMIB_PIN_SAS_TX_PIN        6U
#define SMIB_PIN_SAS_RX_PORT       B
#define SMIB_PIN_SAS_RX_PIN        7U

#define SMIB_PIN_AUX_TX_PORT       C
#define SMIB_PIN_AUX_TX_PIN        12U
#define SMIB_PIN_AUX_RX_PORT       D
#define SMIB_PIN_AUX_RX_PIN        2U

#endif
