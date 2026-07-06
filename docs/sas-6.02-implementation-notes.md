# SAS 6.02 Implementation Notes

Source document:

- `pdfcoffee.com_gsasas60220051115unlocked-.pdf`
- Local path:
  `D:\infopeak\SMIB DOCMEN + programs\alfa\pdfcoffee.com_gsasas60220051115unlocked-.pdf`
- Document title observed in the PDF: `Slot Accounting System Protocol Version
  6.02`

This file is an implementation-oriented summary for the STM32 SMIB project. It
does not replace the protocol document; use the source PDF for exact command
tables, meter codes, exception codes, and field layouts.

## Why This File Helps

This appears to be the practical SAS protocol reference we need for firmware
implementation. It includes:

- Physical and logical machine interface.
- Wakeup mode.
- General poll and long poll behavior.
- Timing requirements.
- Gaming machine response rules.
- Link down and loop break behavior.
- ROM signature support.
- Long poll response specifications.
- Metering, handpay, ticketing, AFT, progressive, RTE, bonus, multi-denom, and
  component authentication sections.
- Appendices for exception codes, long poll codes, game data tables, meter code
  values, and figures/schematics.

## Architecture Impact

The STM32-based SMIB should be treated as the SAS host/master side when it is
connected directly to the gaming machine:

```text
STM32 SMIB host/master -> polls -> Gaming machine / EGM
Gaming machine / EGM -> responses/exceptions -> STM32 SMIB
```

The host side sends:

- General polls for event/exception discovery.
- Long polls for specific data, configuration, meters, ticketing, handpay, and
  optional features.

The gaming machine responds with status, exceptions, requested data, or
acknowledgement behavior depending on the poll type.

## Physical Layer Decisions

Observed from the extracted text:

- SAS communication is serial.
- The document references `19.2Kbaud`.
- The protocol uses wakeup mode.
- The link is commonly RS232 at the machine interface.

Firmware decisions:

- Default project assumption should be `19200 baud`.
- UART framing must support SAS wakeup/address behavior.
- If the cabinet side is RS232, STM32 must use an RS232 transceiver such as
  `MAX3232`.
- If we use TTL pins from an interface board, confirm whether the logic level is
  3.3 V or 5 V.

## Wakeup Mode

Wakeup mode is a key implementation detail. The first/address byte of a host
message is marked differently from the remaining bytes. The gaming machine uses
that mark to decide whether a byte starts a new message or belongs to the current
message.

STM32 implementation options to evaluate:

- Use 9-bit UART mode if it can represent the SAS wakeup/address bit cleanly.
- Use parity mark/space behavior if the selected STM32 UART and HAL/LL support
  changing parity per byte reliably.
- Use a small external UART/line-interface solution if STM32 UART limitations
  make wakeup-bit handling unreliable.
- For monitor-only mode, capture the line with enough metadata to detect the
  address byte.

This should be prototyped before implementing command logic.

## Addressing

The extracted text indicates gaming machine addresses are in the range `0..127`,
with address `0` used specially. For practical firmware, treat non-zero addresses
as target machine addresses and reserve broadcast/special behavior until the full
addressing section is implemented.

## Polling

The protocol uses two primary host poll categories:

- General polls: request pending event/exception information.
- Long polls: request specific data or perform configuration/control commands.

The polling engine should be non-blocking:

```text
idle
  -> send poll
  -> wait for response start
  -> receive response
  -> validate response
  -> dispatch result
  -> schedule next poll
```

## Timing

The extracted text shows a timing section and indicates:

- The gaming machine has a response-time window after a host message.
- The host must not poll a single gaming machine too quickly.
- The slowest allowable polling rate is referenced as `5000 ms`.
- Faster polling is relevant for features such as RTE.

Implementation note: keep timing values in a config header, not hard-coded in
the parser.

```c
#define SAS_DEFAULT_POLL_INTERVAL_MS      200U
#define SAS_SLOW_POLL_INTERVAL_MS        5000U
#define SAS_RTE_POLL_INTERVAL_MS           40U
```

The exact response timeout value must be confirmed from the timing table before
we freeze the firmware behavior.

## Response Validation

Long-poll responses may include:

- Machine address.
- Command/long-poll code.
- Optional data.
- CRC.

Firmware modules should keep CRC validation in `sas_link`, not in each command
handler. Command handlers should receive already-validated payloads.

## Exceptions

General poll responses are used for exception/event reporting. The spec includes
an exception-code appendix. The extracted text also mentions a FIFO exception
queue concept.

Firmware implication:

- Maintain an internal event queue for host output.
- Map SAS exception codes to normalized JSON event names.
- Preserve raw exception code in every event for debugging and audit.

Example host event shape:

```json
{
  "type": "sas.exception",
  "machine": 1,
  "code": "0x3D",
  "name": "cashout_ticket_printed",
  "ts_ms": 123456
}
```

## Long Poll Tables

The PDF appendices are important for implementation:

- Long poll codes.
- Exception codes.
- Game identification and denomination tables.
- Meter code values.

Implementation approach:

- Start with a small subset of long polls.
- Add a generated or manually curated command table later.
- Keep command metadata separate from command behavior.

Suggested first command groups:

- Identification/version.
- General poll exception handling.
- Basic meters.
- Machine status.
- Handpay status.
- Ticket/cashout status if required.

## Reliability Requirements

The firmware needs persistent state for:

- Last meter snapshot, if the host needs deltas.
- Pending events not yet sent to PC/server.
- Handpay/ticket state if these features are enabled.
- Link-down state and reconnect recovery.

Use flash carefully. Add wear-leveling or an external EEPROM/FRAM if persistent
event storage is required.

## Implementation Order

1. UART electrical test at `19200 baud`.
2. Wakeup/address-byte prototype.
3. General poll transmit.
4. Response receive with timeout.
5. CRC/check validation.
6. Exception-code decode.
7. First JSON event output.
8. Basic long poll command.
9. Meter decode.
10. Handpay/ticketing features.

## Open Questions

- Which STM32 UART supports the cleanest wakeup-bit implementation?
- Are we implementing host/master mode only, or also EGM simulator mode for
  testing?
- Which SAS feature subset is required for the first milestone?
- Do we have captured frames from the real machine?
- Does the target machine require RTE, ticketing, AFT, or bonus features?
