# Pre-RMII Pin Map Test Plan

This plan covers what can be tested before the board drawing confirms the RMII pins.

## Ready Now

- STM32CubeF4 vendor package is present.
- Required submodules were initialized:
  - `Drivers/CMSIS/Device/ST/STM32F4xx`
  - `Drivers/STM32F4xx_HAL_Driver`
  - `Middlewares/Third_Party/LwIP`
  - `Drivers/BSP/Components/lan8742`
- Bootloader has an `eth_service` layer ready for the future LwIP UDP service.
- PB1/PB2 are reserved as boot/config buttons, pressed = high.
- UDP browse and TCP command modules exist as non-network stubs until LwIP is enabled.
- Network defaults are centralized in `smib_network.h`.
- Bootloader still builds successfully without enabling Ethernet pins.

## Current Expected Hardware Behavior

The current bootloader still will not appear in `SmibConfigTool` Search, because Ethernet/LwIP is intentionally not enabled until the board pin map is confirmed.

On UART, the bootloader should print:

```text
Ethernet: STM32F407 + LAN8720A + RMII selected.
Ethernet: waiting for board pin map before enabling LwIP.
```

## Test Now

1. Build firmware:

```bat
cd "D:\infopeak\requermint smip\Smip_semoulater\firmware"
.\build-firmware.ps1
```

2. Optional UART test:

Send:

```text
browse
```

Expected: bootloader prints JSON browse info.

Send:

```text
ping
```

Expected: bootloader prints JSON ping response with `result: 0`.

## Waiting For Board Drawing

Do not enable real ETH/LwIP before confirming:

- RMII pin map.
- LAN8720A PHY address strap pins.
- LAN8720A reset pin, if connected.
- RMII REF_CLK direction/source.
- Whether the board routes all standard RMII signals.

## Next Code Step After Pin Map

Replace the current `eth_service.c` stub with:

- HAL clock setup for Ethernet.
- GPIO alternate-function setup for confirmed RMII pins.
- ETH MAC + DMA descriptor setup.
- LAN8720A PHY init/link check.
- LwIP static IP netif setup.
- UDP listener on port `30624`.
- UDP callback calling `boot_proto_handle_command_to_buffer()`.
