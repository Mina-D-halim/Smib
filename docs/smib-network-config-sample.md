# SMIB Network Configuration Sample

Source image:

- `D:\infopeak\requermint smip\config.PNG`

The screenshot shows `SMIB Network Configuration Utility` finding two boards.
This is important for bootloader discovery and board identity requirements.

## Observed Utility

- Window title: `SMIB Network Configuration Utility`.
- Utility version in log: `1.29.0.0`.
- Server started on `0.0.0.0:30593`.
- JSON server started on `0.0.0.0:58970`.
- Search command uses broadcast.
- Log shows `cmd: browse`.
- One selected device reports `bootloader`.

## Device 1

```text
No:       1
SMIB ID:  002A004B:3233510D:32353233
MAC:      10:20:30:2C:63:75
IP:       192.168.10.116
Mask:     255.255.255.0
Gateway:  192.168.10.1
App.ID:   E2SUF4_BOOT
Version:  1.3
Asset No: 1016
Name:     nader
Card:     no reader
```

This device appears to be in bootloader mode.

## Device 2

```text
No:       2
SMIB ID:  00240053:323351D2:36333835
MAC:      10:20:30:24:69:64
IP:       192.168.10.98
Mask:     255.255.255.0
Gateway:  192.168.10.1
App.ID:   E2SUF4_JSMIB
Version:  1.7
Asset No: 1098
Name:     Moussa
Card:     no reader
```

This device appears to be running the application.

## Bootloader Requirements Derived From Screenshot

- Bootloader must be discoverable by the PC utility.
- Bootloader must report App.ID as a bootloader identity, e.g. `E2SUF4_BOOT`.
- Application must report its own App.ID, e.g. `E2SUF4_JSMIB`.
- Version field distinguishes bootloader/application builds.
- Device identity includes MAC, SMIB ID, IP configuration, asset number, name,
  and card-reader status.

## Protocol Questions

- Is `browse` UDP broadcast, TCP, or JSON-over-UDP?
- What is the exact packet format for `browse`?
- What packet causes the utility log entry `bootloader`?
- Does firmware upload use the same server port `30593`, JSON port `58970`, or
  another channel?
- Does bootloader accept static IP configuration before application exists?
