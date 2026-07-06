# SMIB Board Inventory

Source:

- `D:\infopeak\SMIB DOCMEN + programs\smipebadedd ssytem\agaslots_sas_smib_um_pcb_rev_c.pdf`

The PDF extraction is partially damaged, so this is a working inventory. Exact
part numbers must be confirmed visually from the PCB, schematic, or BOM.

## Observed Board Functions

- SMIB client board for slot machine accounting/tracking.
- Ethernet connection to server/network.
- Serial SAS connection to slot machine.
- Configuration through setup/configuration utility.
- Optional additional devices such as card reader or display.

## Observed Connectors / Signals

- Power input: `12V`.
- Ground: `GND`.
- Ethernet interface, likely 10/100.
- Serial connectors: `COM1` / `COM2` mentioned in the manual.
- SAS serial port on `COM1` according to extracted manual text.
- Serial `RX`, `TX`, and `GND` wiring.
- RS232-level TX/RX option.
- TTL-level TX/RX option.
- `3V3` output for peripheral use.
- General-purpose I/O connector.
- Open collector output signal mentioned in extracted text.
- Inputs described as 5V tolerant in extracted text.
- Possible LED/LCD display support.
- Possible magnetic/card reader support.

## Renode Mapping

| Board function | Renode model |
| --- | --- |
| MCU | TBD after chip identification |
| Flash | MCU internal flash |
| RAM | MCU internal SRAM |
| Debug UART | UART peripheral |
| SAS serial | UART peripheral plus protocol model |
| RS232 interface | Modeled as UART; electrical level documented separately |
| Ethernet | Native Renode Ethernet if MCU/controller supported, otherwise stub |
| Config storage | Flash page, EEPROM, or stub storage |
| Boot pin | GPIO input |
| Status LED | GPIO output |
| Relay/open collector | GPIO output |
| Card reader | Deferred peripheral |
| LCD/display | Deferred peripheral |

## Must Confirm

- Exact MCU part number.
- Exact Ethernet controller or MCU Ethernet MAC.
- Flash size and page size.
- RAM size.
- Oscillator/clock source.
- Boot pins and reset circuit.
- Which connector is used for SAS in the actual hardware.
- Whether board firmware update happens over UDP/TCP, serial, or both.
- Whether the existing PC utility protocol must be cloned exactly.
