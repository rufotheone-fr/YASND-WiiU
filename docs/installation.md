# Installation

## Requirements

- Nintendo Wii U.
- FAT32-formatted SD card.
- Sufficient free space for the MLC backup.
- A compatible IOSU payload loading method.

## Preparing the SD card

1. Obtain the public YASND-WiiU payload.
2. Back up any existing recovery_menu payload.
3. Copy the YASND-WiiU recovery_menu file to the SD root.
4. Safely eject the SD card.
5. Insert it into the powered-off Wii U.

The recovery_menu filename is required for compatibility
with the existing UDPIH loading mechanism.

## Launching with UDPIH

Follow the official UDPIH instructions:

https://github.com/GaryOderNichts/udpih

Use the YASND-WiiU payload instead of the original
Recovery Menu payload.

Aroma is not required.

## Tested configuration

Hardware validation was performed using:

- European 32 GB Wii U.
- System version 5.5.5E.
- Raspberry Pi Pico running UDPIH.
- FAT32 32 GB SD card.
- Existing ISFShax and minute installation.
- External USB storage disconnected.

The tested boot procedure used the minute option
"Patch (sd) and boot IOS (slc)", followed by UDPIH
activation when the Wii U logo appeared.

ISFShax and minute describe the tested environment;
they are not established requirements for YASND-WiiU.

Other boot configurations remain unverified.

## After use

Use the on-screen shutdown procedure before removing
the SD card.

Restore your usual SD card and USB configuration
while the console is powered off.

See [usage.md](usage.md) for backup instructions.
