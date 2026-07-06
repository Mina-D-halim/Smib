# SMIB Bootloader Architecture

## Target MCU

STM32F407VET6, 512KB Flash, 128KB RAM.

## Flash Memory Map

| Region | Start | End | Size | Purpose |
| --- | --- | --- | --- | --- |
| Bootloader | 0x08000000 | 0x0800FFFF | 64KB | Factory bootloader, network discovery, update mode, app validation |
| Config / NVS | 0x08010000 | 0x0801FFFF | 64KB | Persistent board config: IP, MAC, asset, name, flags |
| Application | 0x08020000 | 0x0807FFFF | 384KB | Casino/SAS application firmware |

The Config / NVS sector must not be erased during firmware update.
Only the Application region is erased and rewritten.

## Boot Sequence

1. Boot starts from `0x08000000`.
2. Bootloader initializes board basics and UART debug.
3. Bootloader reads persistent config from `0x08010000`.
4. If config is missing or invalid, bootloader uses factory defaults.
5. Bootloader validates application at `0x08020000`.
6. Bootloader stays in update mode if any condition is true:
   - Force bootloader flag is set.
   - Application is missing.
   - Application vector table is invalid.
   - Application flag is invalid.
7. In update mode:
   - Display should show `FU` on the real 7-segment.
   - UDP browse/search should run on port `30624`.
   - TCP commands/update should run on port `30625`.
8. In normal mode:
   - Bootloader sets VTOR to `0x08020000`.
   - Bootloader loads the application stack pointer.
   - Bootloader jumps to the application reset handler.

## First-Time Factory Flashing

A blank board must be flashed once through SWD using ST-Link V2 or J-Link.
Required SWD pins:

- SWDIO
- SWCLK
- GND
- 3.3V reference

Recommended first image:

```text
firmware/build/bootloader/smib_bootloader.hex
```

After that, application firmware updates should be performed through Ethernet.

## Current Simulation Status

The current Renode milestone runs the bootloader and exercises the same command handlers through UART:

- `browse`
- `network`
- `appsetup`
- `bootloader`
- `fwupdate`

Ethernet UDP/TCP firmware-side transport is the next firmware milestone.
The desktop utility already has UDP/TCP client paths prepared.
