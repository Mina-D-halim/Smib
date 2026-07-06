# STM32F407 + LAN8720A + RMII + LwIP Bootloader Plan

## Hardware Direction

Use the STM32F407 internal Ethernet MAC with the external SMSC LAN8720A PHY.

Do not use W5500, ENC28J60, or SPI Ethernet assumptions.

## CubeMX / CubeIDE Setup

Create a new STM32F407 project and configure:

- MCU: STM32F407VETx or the exact STM32F407 part on the board.
- ETH: enabled.
- ETH mode: RMII.
- PHY: LAN8720A or generic LAN8742/LAN8720 compatible PHY.
- LwIP: enabled.
- DHCP: disabled for bootloader first test.
- Static IP: `192.168.0.12`.
- Netmask: `255.255.255.0`.
- Gateway: `192.168.0.1`.
- UDP browse port: `30624`.
- TCP command port: `30625` planned later.

## Values To Confirm On Hardware

- LAN8720A PHY address: start with `0`, then try `1` if link is not detected.
- LAN8720A reset pin: confirm if connected to STM32 GPIO.
- RMII REF_CLK source: confirm whether STM32 receives 50 MHz from PHY.
- RMII pins:
  - `MDC`
  - `MDIO`
  - `REF_CLK`
  - `CRS_DV`
  - `RXD0`
  - `RXD1`
  - `TX_EN`
  - `TXD0`
  - `TXD1`

## Bootloader Memory Map

Keep the existing project memory layout:

- Bootloader: `0x08000000 - 0x0800FFFF`
- Config/NVS: `0x08010000 - 0x0801FFFF`
- Application: `0x08020000 - 0x0807FFFF`

The generated Cube project must use the bootloader linker script layout, not the full-chip default flash layout.

## First Ethernet Test

After LwIP starts and link is up:

1. Bind UDP PCB to port `30624`.
2. Receive JSON:

```json
{"cmd":"browse"}
```

3. Reply with the existing bootloader browse JSON:

```json
{
  "cmd": "browse",
  "net_ip": "192.168.0.12",
  "net_mask": "255.255.255.0",
  "net_gw": "192.168.0.1",
  "app_id": "E2SUF4_BOOT",
  "ver_major": 1,
  "ver_minor": 3,
  "name": "infopeak",
  "udp_port": 30624,
  "tcp_port": 30625,
  "result": 0
}
```

## Code Reuse From Current Bootloader

The current bootloader already has JSON command handling separated from UART:

- `boot_proto_handle_command(...)`
- `boot_proto_handle_command_to_buffer(...)`

The future UDP receive callback should call `boot_proto_handle_command_to_buffer()` and send the returned buffer as the UDP response.

