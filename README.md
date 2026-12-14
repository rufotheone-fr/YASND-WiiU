# YASND-WiiU

**Yet Another Simple NAND Dumper**

A dedicated MLC backup utility for the Nintendo Wii U,
running directly on the IOSU.

Developed by **RuFo_ThE_oNe** with assistance from
OpenAI's ChatGPT.

[French documentation](README.fr.md)

## Screenshots

Actual photographs from the v0.02-alpha hardware validation.

![Main menu - public build](screenshots/main-menu.png)

![MLC backup in progress](screenshots/mlc-progress.png)

![MLC backup completed](screenshots/mlc-success.png)

## Why YASND-WiiU?

YASND-WiiU originated from practical Wii U repair,
recovery and backup work.

During these operations, a specific need emerged:
being able to create a standalone MLC backup using
a standard 32 GB SD card, with clear progress
information and stronger backup integrity checks.

The original Wii U Recovery Menu by GaryOderNichts
and its extended fork by jan-hofmeier provided an
excellent technical foundation for this project.

However, their primary purpose is console recovery
and maintenance rather than dedicated MLC backups.

YASND-WiiU takes a different approach by focusing
exclusively on backup-related operations.

It is not intended to replace Recovery Menu or
other existing Wii U NAND dumping utilities.

Instead, it provides a specialized alternative
for users who need a straightforward and carefully
controlled MLC backup process.

## What makes it different?

Compared with the Recovery Menu source revision
used as its starting point, YASND-WiiU introduces:

- Standalone MLC dumping without mandatory SLC dumps.
- A redesigned graphical progress screen.
- Written data and total backup size.
- Progress percentage and current part count.
- Elapsed time and average transfer speed.
- Estimated remaining time (ETA).
- Preflight SD card capacity checks.
- Protection against overwriting existing backups.
- Strict handling of read and write errors.
- Sector-by-sector fallback after failed block reads.
- Backup abortion if an unreadable sector remains.
- Individual part size verification.
- Explicit file and volume synchronization checks.
- Detailed MLC backup logging.
- Hardened OTP, SEEPROM and system log backups.
- Explicit success and failure states.

Many unrelated recovery features have been removed
to reduce the scope and complexity of the project.

The underlying IOSU execution environment, graphics
foundation and several low-level interfaces originate
from the Recovery Menu project.

## Development philosophy

YASND-WiiU follows several principles:

- Keep the interface simple.
- Avoid unnecessary operations.
- Never silently overwrite existing backups.
- Never silently ignore unrecoverable read errors.
- Never report success after a detected backup failure.
- Preserve incomplete files for further investigation.
- Make the backup process understandable to the user.
- Validate results using independent tools whenever possible.

A backup utility should clearly distinguish between
a completed backup and a failed or incomplete one.

These principles guide the implementation but do
not constitute a guarantee against every possible
hardware or software failure.

## Features

### Dump MLC

Creates a standalone backup of the internal MLC
storage on the SD card.

The backup is automatically split into parts of
up to 2 GiB for FAT32 compatibility.

Output files:

    mlc.bin.part01
    mlc.bin.part02
    ...
    mlc.log

The number of parts depends on the detected MLC
geometry.

The progress screen displays:

- Progress bar and percentage.
- Written data and total size.
- Part count.
- Elapsed time.
- Average transfer speed.
- Estimated remaining time.
- Fallback block count.
- Unreadable sector count.
- Current operation status.

A successful operation requires the expected
amount of data to be written, all part sizes to
be checked and the required synchronization
operations to succeed.

### Dump OTP + SEEPROM

Creates the following files on the SD card:

    otp.bin
    seeprom.bin

Both files are checked after writing.

Existing backups are protected against overwriting.

These files contain console-specific sensitive data.
Keep them private and store them securely.

### Dump Syslogs

Copies system log files into the following directory:

    logs/

The operation checks file sizes and reports detected
read, write and synchronization errors.

An existing logs directory is not overwritten.

### System Information

Displays information about the console, including:

- Console model.
- Manufacturing information.
- System region.
- System version.
- Memory information.
- Internal storage information.

Some displayed information uniquely identifies
the console and should not be shared publicly.

### Shutdown

Provides a controlled shutdown procedure, including
SD card synchronization and unmounting.

## Requirements

- A compatible Nintendo Wii U console.
- A FAT32-formatted SD card.
- Sufficient free space for the detected MLC size.
- A compatible method of launching an IOSU payload,
  such as UDPIH.

A 32 GB SD card was successfully used for the
standalone MLC backup of the tested 32 GB Wii U.

Actual available capacity varies between SD cards.
YASND-WiiU checks available space before dumping.

Aroma is not required to run the payload.

## Controls

- EJECT: move through menu entries.
- POWER: select the highlighted entry.

Follow the instructions displayed on the screen.

Do not remove the SD card or disconnect power
during a backup operation.

## Installation and usage

The executable payload is named:

    recovery_menu

The filename is retained for compatibility with
the existing payload loading mechanism.

Copy it to the root of the SD card and launch it
using a compatible method.

Detailed instructions:

- [Installation guide](docs/installation.md)
- [User guide](docs/usage.md)

## Hardware validation

YASND-WiiU has been tested on a physical European
32 GB Wii U running system version 5.5.5E.

The validation campaign completed in December 2026
included the following results:

| Test | Result |
| --- | --- |
| Automated software checks | 88,834 passed |
| Graphical progress scenarios | 8/8 passed |
| Complete MLC dump | Passed |
| MLC size | 31,205,621,760 bytes |
| MLC parts | 15 |
| Dump duration | 1h 19m 18s |
| Average transfer speed | 6.25 MiB/s |
| Fallback blocks reported | 0 |
| Unreadable sectors reported | 0 |
| PC reconstruction and SHA-256 verification | Passed |
| Independent WFS decryption | Passed |
| WFS file extraction | 2,151 files |
| OTP and SEEPROM backups | Passed |
| System log backup | Passed |
| Public build functional tests | 11/11 passed |
| Return to normal console operation | 11/11 passed |

The reconstructed MLC image was successfully opened
and extracted using independent WFS Tools and the
OTP generated by YASND-WiiU.

The complete backup campaign was performed using
the diagnostic build.

The public build was separately tested for startup,
menu operation, system information, overwrite
protection and shutdown.

A second complete MLC dump was not performed with
the public build.

See the [hardware validation report](docs/validation/hardware-validation.md) for details.

## Limitations and important warnings

YASND-WiiU is a backup utility, not a restoration
or general-purpose console recovery utility.

- NAND restoration has not been tested.
- SLC and SLCCMPT dumping are not provided.
- An MLC backup alone is not a complete NAND backup.
- Not every hardware failure scenario has been tested.
- Hardware validation was performed on one 32 GB console.
- Compatibility with 8 GB consoles remains unverified.
- A successful backup does not guarantee that every
  possible restoration procedure will succeed.

The project does not claim to be the first Wii U
MLC dumping utility.

Always maintain additional verified copies of
important backups.

See [known limitations](docs/limitations.md).

## Building from source

YASND-WiiU uses the devkitPro toolchain.

Public build:

    make clean
    make -j1 YASND_SELFTEST=0

Diagnostic build:

    make clean
    make -j1 YASND_SELFTEST=1

The diagnostic build includes additional test
features that are not intended for normal use.

See [build documentation](docs/build.md).

## Project origins and credits

YASND-WiiU is derived from:

- [Wii U Recovery Menu by GaryOderNichts](https://github.com/GaryOderNichts/recovery_menu)
- [Extended Recovery Menu by jan-hofmeier](https://github.com/jan-hofmeier/recovery_menu)

The project would not have been possible without
their work and the contributions of the wider
Wii U homebrew community.

Original upstream contributors include:

- [Maschell](https://github.com/Maschell)
- [dimok789](https://github.com/dimok789)
- [hexkyz](https://github.com/hexkyz)
- [rw-r-r-0644](https://github.com/rw-r-r-0644)
- [decaf-emu](https://github.com/decaf-emu)
- [GerbilSoft](https://github.com/GerbilSoft)

Independent backup validation was performed using
[WFS Tools](https://github.com/koolkdev/wfs-tools).

See [CREDITS.md](CREDITS.md) for detailed attribution.

## AI-assisted development

YASND-WiiU was developed by RuFo_ThE_oNe with
substantial assistance from OpenAI's ChatGPT.

ChatGPT contributed to source code analysis,
software design, code generation, debugging,
test development and technical documentation.

RuFo_ThE_oNe defined the project objectives,
made development decisions, compiled the software,
performed real-hardware testing and validated
the results on a physical Wii U console.

This project is openly presented as a collaborative,
AI-assisted development effort.

All original upstream contributions and licenses
are acknowledged and preserved.

## License

YASND-WiiU retains the GNU General Public License
version 2 of its upstream project.

See [LICENSE](LICENSE).

Third-party components retain their respective
licenses and copyright notices.

## Disclaimer

This is an unofficial homebrew project.

It is not affiliated with or endorsed by Nintendo.

Use this software at your own risk.
