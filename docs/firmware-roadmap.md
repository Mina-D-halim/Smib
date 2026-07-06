# Firmware Roadmap

## Phase 1: Renode Board Simulation

- Confirm exact MCU and memory map.
- Create Renode board model.
- Add flash, RAM, UART, Ethernet/stub, GPIO, and config storage.
- Load bootloader ELF into simulated flash.
- Validate reset, bootloader mode, and application jump.

## Phase 2: Hardware Bring-Up

- Confirm STM32 model and UART pins.
- Confirm SMIB SAS connector pinout.
- Confirm voltage level: RS232 or TTL.
- Add level shifting if required.
- Verify UART at `19200 baud` with a logic analyzer or USB serial adapter.
- Prototype wakeup/address-byte handling before implementing SAS commands.

## Phase 3: Bootloader

- Define flash layout.
- Implement board identity/config storage.
- Implement discovery/update mode.
- Validate application image.
- Jump safely to application.

## Phase 4: UART Driver

- Configure UART baud rate and frame format for SAS.
- Implement interrupt or DMA receive.
- Add a byte ring buffer.
- Add transmit helper with timeout handling.
- Add an abstraction for address/wakeup-marked bytes.

## Phase 5: SAS Frame Layer

- Implement byte-level parser.
- Implement checksum/CRC once confirmed from the target SAS command set.
- Handle SAS wakeup/address-byte behavior.
- Add frame timeout handling.
- Add debug tracing behind a compile-time flag.

## Phase 6: SAS Commands

- Start with identification/address polling.
- Separate GP (general poll) and LP (long poll) handling.
- Add meter/accounting command responses.
- Add handpay flow once meter and persistent-state design is stable.
- Add event and status handling.
- Add validation tests using captured serial frames.

## Phase 7: Network or Host Integration

This depends on the final architecture:

- If STM32 replaces the SMIB, add Ethernet/Wi-Fi or a host protocol.
- If STM32 connects to the SMIB, define the command bridge between STM32 and
  the SMIB.
- If STM32 only monitors SAS, keep the firmware receive-only until the protocol
  behavior is validated.
