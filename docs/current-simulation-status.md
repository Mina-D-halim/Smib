# Current Simulation Status

## Summary

The SMIB simulation platform now loads in Renode. Bootloader firmware build is pending CMake, Ninja, and Arm GNU Toolchain availability.

Created:

- Renode draft board file.
- Renode draft startup script.
- Bootloader architecture.
- Board inventory.
- Network configuration sample.
- Simulation run helper.

Not yet complete:

- Exact MCU selection: STM32F407VET6 assumed from board photo.
- Renode platform: platforms/cpus/stm32f4.repl with SMIB board wrapper.
- Bootloader C project.
- Bootloader ELF file.
- Network discovery emulator.

## Renode Installation

Renode is now installed and was found at:

```text
C:\Program Files\Renode\renode.exe
```

Available STM32 platform files observed in the Renode installation include:

```text
stm32f103
stm32f4
stm32f429
stm32h743
```

The current draft script starts Renode, but it cannot yet run a real board model because the SMIB MCU has not been confirmed.
## Can We Use It Like A Real Board Now?

Not yet.

Right now it is a documented simulation skeleton. To use it like a real board,
we must first confirm the board MCU and make the Renode `.repl` file match that
MCU.

## Why MCU Confirmation Is Required

Renode does not simulate a generic "STM32 board" in a useful way. It needs a CPU
and peripheral memory map.

Examples:

```text
STM32F103
STM32F407
STM32F429
STM32H743
```

Each chip has different:

- Flash address ranges.
- SRAM size.
- UART addresses.
- Ethernet support.
- GPIO layout.
- Interrupt numbers.

The bootloader memory map also depends on the selected chip.

## How To Start Once Renode Is Installed

Run:

```bat
D:\infopeak\requermint smip\Smip_semoulater\simulation\renode\run-renode.bat
```

Current expected result after installing Renode:

```text
Renode starts but draft platform still needs real MCU definition.
```

## Implementation Status

Implemented now:

```text
simulation/renode/smib-board.repl
simulation/renode/smib-board.platform.resc
simulation/renode/smib-board.resc
firmware/bootloader
firmware/application
```

Build status:

```text
CMake is not currently available in PATH.
arm-none-eabi-gcc is not currently available in PATH.
```

The code is ready for the first build after installing:

```text
CMake
Ninja
Arm GNU Toolchain
```
## Renode Platform Test

This command was run successfully:

```bat
D:\infopeak\requermint smip\Smip_semoulater\simulation\renode\test-platform-load.bat
```

Result:

```text
SMIB platform loaded in Renode from a temporary no-space path.
```

The temporary path workaround is required because Renode script inclusion has trouble with spaces in:

```text
D:\infopeak\requermint smip\Smip_semoulater
```
## Next Engineering Step

Send or capture a clear photo of the main MCU chip on the SMIB board.

We need the exact text printed on the chip.

After that:

1. Select the matching Renode STM32 platform.
2. Finalize `smib-board.repl`.
3. Create `smib-board.resc`.
4. Create the `bootloader` C project.
5. Build `smib_bootloader.elf`.
6. Load it in Renode.
7. Test bootloader console and application jump.



