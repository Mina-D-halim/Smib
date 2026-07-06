# QCOM 1.6.7 Implementation Notes

Source document:

- `qcom1.6.7-draft-2.pdf`
- Local path:
  `D:\infopeak\SMIB DOCMEN + programs\alfa\qcom1.6.7-draft-2.pdf`
- Document title observed in the PDF: `QCOM Protocol Version 1.6.7`, draft 2.

This file keeps QCOM in the project knowledge base so the final SMIB design can
support the correct gaming-machine protocol rather than assuming SAS only.

## Why This File Matters

QCOM is a gaming-machine communications protocol used in regulated gaming
environments. It overlaps with SAS conceptually because it covers EGM
communication, events, meters, ticket/cashless behavior, configuration, and
regulatory reporting. It is not the same protocol as SAS.

For this project, QCOM should be treated as:

- A possible alternative machine-side protocol.
- A future firmware module family.
- A requirements reference for event/meter/ticket concepts that may also shape
  our host JSON model.

## Relationship To The SMIB Project

Current primary implementation path:

```text
Slot Machine <---- SAS Serial ----> STM32 SMIB <---- JSON/TCP/Serial ----> Server
```

Possible QCOM-capable product path:

```text
QCOM EGM <---- QCOM link ----> STM32 SMIB <---- JSON/TCP/Serial ----> Server
```

The firmware should avoid baking SAS assumptions into the host/event layer. A
clean architecture should allow:

```text
machine_protocol/
  sas/
  qcom/

host_protocol/
  json_events/
```

## Observed Document Areas

The extracted text is partially damaged, but the PDF clearly references these
areas:

- QCOM protocol introduction.
- Definitions and abbreviations.
- Communication Disabling Conditions (`CDCs`).
- EGM parameters.
- Progressive game/jackpot topics.
- Game hash / authentication-style requirements.
- Meters.
- Data link layer.
- Message formats.
- CRC.
- Communication commands and response handling.
- Ticket input/output.
- Jurisdictional requirements.
- EGM manufacturer requirements.
- Evaluation/checklist appendices.

## Implementation Implications

QCOM should not be mixed into the SAS parser. It needs its own link layer,
message framing, CRC rules, command set, and timing model.

Recommended abstraction:

```c
typedef enum {
    MACHINE_PROTOCOL_SAS,
    MACHINE_PROTOCOL_QCOM
} machine_protocol_t;

typedef struct {
    void (*init)(void);
    void (*tick)(uint32_t now_ms);
    void (*on_rx_byte)(uint8_t byte);
    bool (*send_poll)(void);
} machine_protocol_driver_t;
```

SAS and QCOM can then publish normalized events to the same host layer:

```json
{
  "protocol": "sas",
  "type": "machine.event",
  "machine": 1,
  "event": "door_open",
  "raw_code": "0x11"
}
```

```json
{
  "protocol": "qcom",
  "type": "machine.event",
  "machine": 1,
  "event": "door_open",
  "raw_code": "..."
}
```

## Design Decision

For the first firmware milestone, keep SAS as the active implementation target
unless requirements say the target machine uses QCOM.

However, design shared layers so QCOM can be added later:

- Shared event model.
- Shared meter model.
- Shared persistent event queue.
- Shared host JSON output.
- Protocol-specific UART/link parsers.
- Protocol-specific command tables.

## Requirements To Capture Later

- Does the target cabinet use SAS or QCOM?
- If QCOM, what transport/electrical layer is required?
- What QCOM version is required by the target jurisdiction or machine?
- Which QCOM CDCs must be implemented?
- Which EGM parameters must be read/written?
- Which meters and ticketing functions are required?
- Is game hash/authentication required?
- What jurisdictional evaluation checklist applies?

## Open Risk

The local PDF text extraction is imperfect. Before implementing QCOM, we should
use the PDF visually or with a better PDF extraction tool to capture exact frame
formats, CRC, timing, command IDs, and field layouts.
