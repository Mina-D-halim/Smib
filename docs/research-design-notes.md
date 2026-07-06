# Research Design Notes

Reference paper:

- `Design and Implementation of Casino Slot Machine Accounting Protocol Engine`
- Authors: Sangmin Kim and Heejune Ahn
- Venue: Advanced Science and Technology Letters, Vol.54, Games and Graphics
  2014, pp.65-68
- DOI: `10.14257/astl.2014.54.17`
- Local PDF:
  `D:\infopeak\SMIB DOCMEN + programs\Design_and_Implementation_of_Casino_Slot_Machine_A.pdf`

## Why This Paper Matters

The paper describes a SAS protocol engine that communicates between an EGM
(electronic gaming machine / slot machine) and an SMIB. That is the same core
problem this firmware project needs to solve, except our implementation target is
an STM32-based embedded SMIB.

## System Architecture From The Paper

The paper's system model matches our intended product:

```text
EGM / Slot Machine <---- SAS ----> SMIB <---- Host / Casino System
```

For our project:

```text
Real Slot Machine <---- SAS Serial ----> STM32 SMIB <---- JSON / TCP / Serial ----> PC Server
```

## SAS Layering

The paper treats SAS as three layers:

- Physical layer
- Link layer
- Application layer

For firmware design, that maps cleanly to:

- `board`: UART, GPIO, RS232/TTL level handling.
- `sas_link`: frame boundaries, addressing, ACK/NAK, timeouts, retries.
- `sas_app`: commands, meters, events, handpay, ticketing, player/accounting
  data.

## Physical Layer Notes

The paper discusses SAS serial framing and wakeup-bit behavior. For this project,
the practical implementation reference is the SAS 6.02 document, which indicates
`19.2Kbaud`.

The physical layer requires attention to:

- 1 start bit
- 8 data bits
- wakeup bit behavior
- 1 stop bit

The wakeup bit is important because it marks the frame start/address byte and may
need special handling. On STM32 this must be designed carefully because ordinary
UART receive does not always expose a ninth/wakeup bit in the same way that SAS
expects.

Firmware implication: the UART configuration and frame-start detection must be
decided early, before implementing command parsing.

## Polling Model

The paper describes SAS as a master/slave polling protocol:

- The SMIB/host side polls the EGM.
- Each EGM has a link address.
- Address `0` is used as broadcast.
- Polling may be normal speed or faster when real-time events are supported.

Firmware implication: our STM32 SMIB needs a scheduler/state machine that sends
polls, waits for responses, handles timeout/retry, and updates event queues.

## GP And LP

The paper separates polls into:

- `GP`: General Poll
- `LP`: Long Poll

For our implementation, this suggests two handler groups:

- Fast periodic polling for status/events.
- Command-specific long polls for meters, handpay, validation, ticketing, and
  accounting data.

## Engine Architecture Lesson

The paper favors a simple event-based engine:

- A receiver waits for bytes/events.
- Received bytes are collected into frames.
- A command-specific handler decodes and processes the frame.

For STM32, we should implement this as:

- UART interrupt or DMA ring buffer.
- SAS frame parser.
- Event queue.
- Command dispatch table.
- Non-blocking polling state machine.

## Application Handling Examples

The paper highlights two useful application areas:

- Metering
- Handpay

Metering:

- Many meter codes may exist.
- Machine-level meters and per-game meters can both be needed.
- Game ID `0` is treated as machine-level meter context in the paper.

Handpay:

- Handpay is triggered when win or credit-cancel values exceed configured limits.
- The host queries handpay information using SAS commands.
- Final result should be persisted by the game/firmware side.

Firmware implication: persistent storage support should be designed before final
meter/handpay implementation.

## Proposed Firmware Modules

```text
firmware/App/board/
  board_uart.c
  board_uart.h
  board_time.c
  board_time.h

firmware/App/sas/
  sas_types.h
  sas_link.c
  sas_link.h
  sas_poll.c
  sas_poll.h
  sas_commands.c
  sas_commands.h
  sas_meter.c
  sas_meter.h
  sas_events.c
  sas_events.h
  sas_handpay.c
  sas_handpay.h

firmware/App/host/
  host_protocol.c
  host_protocol.h
  host_json.c
  host_json.h
```

## Design Direction For Our SMIB

Initial embedded design should be:

```text
UART RX ISR/DMA
      |
      v
Byte Ring Buffer
      |
      v
SAS Link Parser
      |
      v
Command Dispatcher
      |
      +--> Meters
      +--> Events
      +--> Handpay
      +--> Ticketing
      |
      v
Host JSON/Event Output
```

## Open Risks

- Exact SAS wakeup-bit handling on the selected STM32 UART.
- Access to full SAS command documentation.
- Whether the target cabinet uses RS232 or TTL level.
- Whether the STM32 is expected to be SAS master, SAS slave, bridge, or monitor.
- Persistent storage requirements for meters, handpay state, and offline events.
