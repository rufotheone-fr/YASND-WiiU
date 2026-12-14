# Hardware validation report

## Validation campaign

- Date: December 13-14, 2026.
- Project: YASND-WiiU.
- Version: v0.02-alpha-hardened.
- Source commit: 76d2ad2.
- Hardware testing: RuFo_ThE_oNe.

## Test environment

- Nintendo Wii U WUP-101(03).
- European 32 GB model.
- System version 5.5.5E.
- Samsung BGND3R internal storage.
- FAT32 32 GB SD card.
- UDPIH through Raspberry Pi Pico.
- Existing ISFShax and minute environment.

## Automated software validation

| Test suite | Passed checks |
| --- | ---: |
| Integer formatting | 30378 |
| Progress calculations | 10249 |
| Timing and metrics | 31993 |
| Progress controller | 16214 |
| Total | 88834 |

Sequential and parallel public builds produced
identical binaries in the tested environment.

## Hardware tests

| Test | Result |
| --- | --- |
| Startup | PASS |
| Button handling | PASS |
| Integer formatting | 13/13 |
| Hardware timer | PASS |
| Graphical progress scenarios | 8/8 |
| System Information | PASS |
| OTP and SEEPROM backups | PASS |
| System log backup | PASS |
| Overwrite protection | PASS |
| Insufficient space protection | PASS |
| Complete MLC backup | PASS |
| Controlled shutdown | PASS |
| Independent file verification | PASS |
| Reconstruction and WFS extraction | PASS |
| Return to normal operation | PASS |

## Complete MLC backup

| Measurement | Result |
| --- | --- |
| Logical sectors | 60948480 |
| Sector size | 512 bytes |
| Total size | 31205621760 bytes |
| Output parts | 15 |
| Parts 01-14 | 2147483648 bytes each |
| Part 15 | 1140850688 bytes |
| Reported elapsed time | 01:19:18 |
| Average speed | 6.25 MiB/s |
| Fallback blocks | 0 |
| Unreadable sectors | 0 |

All output part sizes were independently checked
on a computer.

SHA-256 checksums were calculated for every part.

Comparison with a previous backup from December 12
showed 12 identical parts and 3 different parts.

Differences may reflect normal changes in system
data between backup operations.

## Independent WFS validation

The reconstructed MLC image was successfully opened
using WFS Tools and the OTP produced by YASND-WiiU.

- WFS filesystem recognition: PASS.
- Complete file extraction: PASS.
- Extracted files: 2151.
- Extracted disk usage: approximately 774 MiB.
- System directory: approximately 763 MiB.
- User directory: approximately 11 MiB.
- Image SHA-256 verification after extraction: PASS.

## OTP, SEEPROM and system logs

- OTP: 1024 bytes.
- SEEPROM: 512 bytes.
- System log files: 17.
- PC archive checksum verification: 19/19 PASS.

## Public build validation

The public payload was 32690 bytes.
The diagnostic payload was 37450 bytes.

The public build passed all 11 functional tests:

- Startup.
- Main menu display.
- Absence of diagnostic options.
- EJECT navigation.
- POWER selection.
- System Information.
- Return to main menu.
- MLC overwrite protection.
- OTP and SEEPROM overwrite protection.
- System log overwrite protection.
- Shutdown.

## Return to normal console operation

All 11 checks passed:

- Automatic startup.
- Aroma startup.
- TV and GamePad display.
- External USB storage recognition.
- Wii U game launch.
- System Settings.
- vWii startup.
- Wii or GameCube game launch.
- Return to Wii U Menu.
- Normal shutdown.
- GamePad startup.

## Validation boundaries

The complete backup campaign used the diagnostic build.
The public build passed separate functional tests.

Only one physical console was tested.

Actual unreadable sectors and every possible
hardware failure were not reproduced.

Physical NAND restoration was deliberately not tested.

Successful WFS extraction demonstrates readability
of the tested backup, not guaranteed restorability.

Private backup files and console identifiers are
excluded from the public repository.

## v1.0.0 release candidate validation

Date: December 14, 2026.

- Version: v1.0.0-rc1.
- Source commit: 4bf72fc.
- Public payload size: 32682 bytes.
- SHA-256:
  14e7393e6c29478b119dc2113bf047fc6caa3cfa44fa2a2325b542ee9fa3fc47

All 11 final hardware checks passed, including
the updated version title and repository URL,
menu navigation, overwrite protection and shutdown.

The complete MLC backup was previously validated
using the hardened alpha diagnostic build.

No additional full MLC dump was performed
with this release candidate.

## v1.0.0 release candidate validation

Date: December 14, 2026.

- Version: v1.0.0-rc1.
- Source commit: 4bf72fc.
- Public payload size: 32682 bytes.
- SHA-256:
  14e7393e6c29478b119dc2113bf047fc6caa3cfa44fa2a2325b542ee9fa3fc47

All 11 final hardware checks passed, including
the updated version title and repository URL,
menu navigation, overwrite protection and shutdown.

The complete MLC backup was previously validated
using the hardened alpha diagnostic build.

No additional full MLC dump was performed
with this release candidate.

## v1.0.0 release candidate validation

Date: December 14, 2026.

- Version: v1.0.0-rc1.
- Source commit: 4bf72fc.
- Public payload size: 32682 bytes.
- SHA-256:
  14e7393e6c29478b119dc2113bf047fc6caa3cfa44fa2a2325b542ee9fa3fc47

All 11 final hardware checks passed, including
the updated version title and repository URL,
menu navigation, overwrite protection and shutdown.

The complete MLC backup was previously validated
using the hardened alpha diagnostic build.

No additional full MLC dump was performed
with this release candidate.
