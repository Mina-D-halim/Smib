# STM32-Based SMIB Firmware

This project is for building and validating an STM32-based Slot Machine
Interface Board firmware.

The first engineering milestone is not SAS code yet. The first milestone is:

```text
SMIB board model in Renode
      -> bootloader architecture
      -> bootloader firmware loaded into the simulated board
      -> application handoff
      -> machine protocol software later
```

The SMIB is the complete hardware/firmware product that sits between a real slot
machine and a casino management system. The STM32 is the microcontroller that
runs the embedded firmware inside that SMIB.

```text
Real Slot Machine <---- SAS/QCOM ----> STM32 SMIB <---- TCP/IP / Serial ----> Casino System
```

## Implemented Now

The first implementation pass created:

```text
simulation/renode/smib-board.repl
simulation/renode/smib-board.platform.resc
simulation/renode/smib-board.resc
simulation/renode/run-renode.ps1
simulation/renode/run-renode.bat
firmware/bootloader
firmware/application
```

The active MCU assumption is:

```text
STM32F407VET6
```

The Renode platform-only test passes. The firmware build requires:

```text
CMake
Ninja
Arm GNU Toolchain
```
## Current Focus

Phase 1 starts with the local board simulation:

- Build a Renode model for the SMIB board.
- Add board peripherals from the SMIB datasheet/manual.
- Define the bootloader architecture for locally manufactured boards.
- Load the bootloader into the simulated board.
- Simulate network discovery/configuration behavior.
- Add the application firmware after the bootloader path is stable.

## Source Documents

- `D:\infopeak\SMIB DOCMEN + programs\smipebadedd ssytem\agaslots_sas_smib_um_pcb_rev_c.pdf`
- `D:\infopeak\SMIB DOCMEN + programs\agaslots_sas_smib_um_pcb_rev_c.pdf`
- `D:\infopeak\SMIB DOCMEN + programs\Design_and_Implementation_of_Casino_Slot_Machine_A.pdf`
- `D:\infopeak\SMIB DOCMEN + programs\alfa\pdfcoffee.com_gsasas60220051115unlocked-.pdf`
- `D:\infopeak\SMIB DOCMEN + programs\alfa\qcom1.6.7-draft-2.pdf`
- `D:\infopeak\requermint smip\config.PNG`

## Planned Structure

```text
docs/
  architecture.md
  bootloader-architecture.md
  renode-simulation-plan.md
  smib-board-inventory.md
  smib-network-config-sample.md
  current-simulation-status.md
  requirements-template.md
  firmware-roadmap.md
  research-design-notes.md
  sas-6.02-implementation-notes.md
  qcom-1.6.7-implementation-notes.md

simulation/
  renode/
    README.md
    smib-board.draft.repl
    smib-board.draft.resc
    run-renode.bat

firmware/
  bootloader/
  application/
```

## Immediate Hardware Rule

Do not connect RS232 and TTL serial pins at the same time. The SMIB manual
indicates the SAS port exposes corresponding TX/RX pins for both levels, and the
correct level must match the machine/interface being used.

## Current Unknowns

- Exact MCU part number on the SMIB board.
- Exact Ethernet controller/MAC peripheral.
- Exact flash/RAM sizes.
- Exact bootloader transport and update packet format.
- Whether the board will use the original SMIB network protocol, a compatible
  clone, or a new local bootloader protocol.

