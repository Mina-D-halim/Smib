# SMIB Integration Notes

Based on `agaslots_sas_smib_um_pcb_rev_c.pdf`.

## Board Role

The SMIB is described as a SAS client board with an Ethernet interface. It is
used between a slot machine SAS connection and a server/network connection for
accounting, tracking, and bonus-system style use cases.

## Communication Interfaces

The manual indicates two main communication sides:

- SAS side: serial connection to the machine.
- Network side: Ethernet connection to a server or local network.

The board can be configured through a setup menu. The extracted manual text
mentions hexadecimal address selection and SAS address behavior, so address
configuration is part of the integration work.

## SAS Serial Wiring

For the physical SAS connection, the manual text indicates a 3-wire serial
connection:

- `RX`: data receive
- `TX`: data transmit
- `GND`: ground

The SAS serial signals may be available as either:

- RS232 level
- TTL level

Important: do not wire RS232 and TTL at the same time. Choose the level that
matches the connected machine or interface.

## Connector Information Observed

The extracted PDF text mentions:

- `COM1` / `COM2` connectors
- Ethernet connector
- `12V` power input
- `GND`
- `3V3` auxiliary output
- Serial TX/RX pins for TTL
- Serial TX/RX pins for RS232
- General-purpose I/O connector

The exact pin numbers still need to be confirmed from the PDF tables or board
silkscreen before wiring hardware.

## STM32 Design Implications

The STM32 UART pins are TTL/CMOS logic and must not be connected directly to
RS232 voltage levels.

If using TTL from the SMIB:

- Connect SMIB `TX` to STM32 UART `RX`.
- Connect SMIB `RX` to STM32 UART `TX`.
- Connect grounds together.
- Confirm voltage compatibility, especially whether the SMIB TTL signal is
  3.3 V or 5 V.

If using RS232 from the SMIB:

- Use an RS232 transceiver such as `MAX3232`.
- Connect STM32 UART through the transceiver.
- Do not connect RS232 directly to STM32 GPIO.

## Open Questions

- Which STM32 part will be used?
- Are we connecting directly to the slot machine SAS port, or to the SMIB board
  as an adapter/interface?
- Which connector and pinout on the SMIB PCB will be used for SAS?
- Is the SAS electrical level in the target cabinet RS232 or TTL?
- What baud rate and framing are required by the target SAS implementation?
- Does the firmware need to emulate the SMIB, replace it, or communicate with it?
