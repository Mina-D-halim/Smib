# Firmware Build Requirements

The firmware project is ready, but these tools must be installed and available in `PATH`:

```text
CMake
Ninja
Arm GNU Toolchain: arm-none-eabi-gcc
```

Build command:

```bat
cd "D:\infopeak\requermint smip\Smip_semoulater\firmware"
build-firmware.bat
```

Expected outputs after a successful build:

```text
firmware/build/bootloader/smib_bootloader.elf
firmware/build/bootloader/smib_bootloader.bin
firmware/build/application/smib_app_dummy.elf
firmware/build/application/smib_app_dummy.bin
```

Then run Renode:

```bat
cd "D:\infopeak\requermint smip\Smip_semoulater"
simulation\renode\run-renode.bat
```
