# Requirements Template

Fill this document as requirements become available.

## 1. Product Goal

- Target product:
- Cabinet/slot machine type:
- Machine protocol: `SAS` / `QCOM` / both / unknown
- Is STM32 replacing an SMIB, bridging to one, or monitoring only?
- Required casino-system output:

## 2. STM32 Hardware

- STM32 part number:
- Development board or custom PCB:
- Clock source:
- Flash/RAM constraints:
- Debug interface:

## 3. Machine Electrical Interface

- Connector:
- Pinout:
- Electrical level: `RS232` / `TTL 3.3V` / `TTL 5V`
- Level shifter/transceiver:
- UART instance:
- Baud rate: `19200` unless target machine requires otherwise
- Framing:
- Wakeup/address-bit handling:

## 4. SAS Protocol Scope

- SAS version:
- Machine address behavior:
- GP/general poll support:
- LP/long poll support:
- Required commands:
- Required meters:
- Required events:
- Ticket/cashout support:
- Player card support:
- Bonus/jackpot support:
- Handpay support:

## 4B. QCOM Protocol Scope

- QCOM version:
- Transport/electrical layer:
- Data link requirements:
- CRC rules:
- Required CDCs:
- Required EGM parameters:
- Required meters:
- Ticket input/output support:
- Progressive/jackpot support:
- Game hash/authentication support:
- Jurisdictional checklist:

## 5. Host Interface

- Host link: `UART` / `Ethernet` / `WiFi` / `USB`
- Host protocol: `JSON` / binary / custom text
- Message examples:
- Required reconnect behavior:
- Server IP/port configuration:

## 6. Display and I/O

- LEDs:
- 7-segment display:
- LCD:
- Buttons:
- Door/cashbox inputs:
- Relay/open collector outputs:

## 7. Reliability

- Power-loss behavior:
- Watchdog:
- Event persistence:
- Meter persistence:
- Handpay persistence:
- Retry policy:
- Timeout policy:

## 8. Test Plan

- PC simulator:
- Captured SAS frames:
- Hardware loopback:
- Real machine test:
- Acceptance criteria:
