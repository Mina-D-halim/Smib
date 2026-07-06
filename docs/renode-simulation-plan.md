# Renode Simulation Plan

## Goal

Create a Renode simulation of the SMIB board before writing and flashing the
bootloader to physical hardware.

The simulation must let us validate:

- Reset and boot flow.
- Bootloader mode vs application mode.
- Flash memory layout.
- UART console/debug output.
- Ethernet discovery/configuration behavior.
- Application handoff from bootloader.
- Basic peripheral wiring assumptions.

## Simulation Scope

The first Renode model will represent the board at firmware-architecture level,
not perfect analog/electrical level.

Simulate first:

- STM32/Cortex-M CPU once the exact MCU is confirmed.
- Internal flash and SRAM.
- UART for debug console.
- UART for SAS/QCOM machine-side serial link.
- Ethernet MAC or external Ethernet controller placeholder.
- GPIO lines for boot mode, status LED, reset, and optional relay/open collector
  outputs.
- Non-volatile configuration storage placeholder.

Defer:

- Exact RS232 electrical behavior.
- Exact TTL voltage behavior.
- LCD/card-reader protocol details.
- Full SAS/QCOM machine emulator.

## Renode Status

Renode is not currently available in the command PATH in this workspace. Once
installed, the first commands should be:

```powershell
renode simulation/renode/smib-board.draft.resc
```

or, depending on installation:

```powershell
Renode.exe simulation/renode/smib-board.draft.resc
```

A helper script has been added:

```powershell
simulation\renode\run-renode.bat
```

This script searches for `renode`, `Renode.exe`, and the default Windows install
path before reporting that Renode is missing.

## Board Model Strategy

Because the exact MCU is not confirmed yet, the first Renode files are marked
`draft`. They document the target topology and will become runnable once the
actual MCU and supported Renode platform are selected.

Preferred flow:

1. Confirm MCU part number from PCB, schematic, or BOM.
2. Check whether Renode already has this STM32 platform/peripherals.
3. Create or adapt a `.repl` board description.
4. Add a `.resc` script that loads the bootloader ELF.
5. Add test scripts for reset, bootloader shell, firmware update, and app jump.

## Expected Boot Test

```text
reset
  -> bootloader starts
  -> bootloader reads config area
  -> bootloader prints/version announces E2SUF4_BOOT 1.3-compatible mode
  -> bootloader waits for update/discovery window
  -> no update requested
  -> bootloader validates application
  -> bootloader jumps to application
```

## Expected Discovery Test

The screenshot of the SMIB Network Configuration Utility shows the PC sending a
`browse` command and receiving two boards. The simulation should eventually
respond like a board on the network so the configuration utility can discover
it.

Minimum simulated fields:

- SMIB ID
- MAC
- IP
- Mask
- Gateway
- App ID
- Version
- Asset number
- Name
- Card reader status

## Acceptance Criteria For Milestone 1

- Renode starts the simulated machine.
- Bootloader ELF loads into simulated flash.
- UART console shows bootloader version.
- Bootloader can decide bootloader/app mode.
- Bootloader can jump to a placeholder application.
- Network discovery behavior is specified, even if Ethernet emulation is still a
  stub.
