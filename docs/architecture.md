# Architecture

## Definitions

`SMIB` means Slot Machine Interface Board.

It is a physical board plus firmware plus communication protocol. It connects a
slot machine or gaming machine to a casino management system/server.

`STM32` is the microcontroller family used as the embedded controller inside
the SMIB.

## Target System

```text
Real Slot Machine
      |
      | SAS serial or QCOM link
      |
STM32-based SMIB board
      |
      | TCP/IP, serial, or another host protocol
      |
PC software / casino system
```

## SMIB Responsibilities

The SMIB firmware should be designed to handle:

- Machine events: door open, cashbox open, tilt, power lost.
- Meters: coin in, coin out, bill in, games played.
- Ticket and cashout data.
- Player card data, if required by the final hardware.
- Machine status.
- Communication with the casino server.

## Firmware Responsibilities

The STM32 firmware is expected to:

- Receive and transmit machine protocol frames through UART or the required
  machine-side transport.
- Validate frame boundaries and checksums/CRC.
- Handle `ACK` / `NAK` behavior.
- Implement SAS or QCOM commands required by the final requirements.
- Track events, meters, and status.
- Handle polling, timeouts, and retries.
- Expose a clean host protocol to the PC/server, likely JSON over serial or
  TCP/IP depending on the final board.
- Drive display/status outputs if the board includes 7-segment, LCD, or LEDs.

## Development Model

The current PC/Python mimic can be treated as a simulator:

```text
Python mimic -> fake slot events
```

The embedded target should become:

```text
STM32 board -> real SAS frames -> real SMIB behavior
```

## Architecture Decision To Confirm

Before firmware implementation starts, confirm which mode is required:

- `Replace SMIB`: STM32 board is the complete SMIB.
- `Bridge SMIB`: STM32 talks to an existing SMIB and forwards/controls data.
- `Monitor only`: STM32 listens to machine traffic without controlling the
  machine.

The first implementation will assume `Replace SMIB` with `SAS` unless
requirements say otherwise.
