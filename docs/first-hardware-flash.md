# First Hardware Flash - Safe Test Bootloader

Use this image for the first real-board test:

```text
D:\infopeak\requermint smip\Smip_semoulater\firmware\build\bootloader\smib_bootloader_hwtest.hex
```

## What this build does

- Starts at `0x08000000`.
- Prints bootloader banner on UART if the UART pins are connected correctly.
- Shows the planned memory map.
- Stays in Bootloader Mode.
- Does not jump to the application.
- Does not erase Flash.
- Does not write Config/NVS Flash.
- Does not perform real firmware update.

## ST-Link wiring

Connect only the SWD pins:

```text
ST-Link SWDIO  -> Board SWDIO
ST-Link SWCLK  -> Board SWCLK
ST-Link GND    -> Board GND
ST-Link 3.3V   -> Board 3.3V / VREF
ST-Link NRST   -> Board NRST   optional but recommended
```

Power the board from its normal input or USB-C unless the board manual confirms another safe method.
Do not feed 5V into a 3.3V-only programming header.

## STM32CubeProgrammer

1. Select `ST-LINK`.
2. Interface: `SWD`.
3. Frequency: start with `4000 kHz`; if connection fails, use `1000 kHz` or lower.
4. Press `Connect`.
5. Confirm the MCU is detected as STM32F407 family.
6. Open the HEX file above.
7. Program and verify.
8. Reset the board.

## Expected first result

The board should not be bricked by this image. It should stay in bootloader test mode.
If UART debug is connected to the correct pins, expected output includes:

```text
SMIB bootloader
App.ID: E2SUF4_BOOT
Version: 1.3
MCU: STM32F407VET6
SAFE HARDWARE TEST BUILD: application jump disabled.
SAFE HARDWARE TEST BUILD: flash erase/write disabled.
Display: FU
```
