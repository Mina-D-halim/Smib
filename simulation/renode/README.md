# SMIB Renode Simulation

## Current Status

The active platform is now based on:

```text
STM32F407VET6
Renode: platforms/cpus/stm32f4.repl
```

Main files:

```text
simulation/renode/smib-board.repl
simulation/renode/smib-board.platform.resc
simulation/renode/smib-board.resc
simulation/renode/run-renode.bat
```

## Run

```bat
cd "D:\infopeak\requermint smip\Smip_semoulater"
simulation\renode\run-renode.bat
```

If the bootloader ELF does not exist, the script opens the platform-only Renode
configuration.

After building firmware, the same script loads:

```text
firmware/build/bootloader/smib_bootloader.elf
```

## UART

First milestone uses:

```text
USART2
```

The bootloader prints identity and accepts a text command:

```text
browse
```

Expected response is a JSON-like discovery record containing:

```text
SMIB ID
MAC
IP
Mask
Gateway
App.ID
Version
Asset
Name
Card
```

## Ethernet

The STM32F4 Renode platform includes a `SynopsysEthernetMAC` peripheral. The C
bootloader currently exposes the discovery payload through UART first. Ethernet
packet compatibility with the real `SMIB Network Configuration Utility` needs a
network capture before exact implementation.
