# Known limitations

## Scope

YASND-WiiU is a specialized backup utility.

It does not provide:

- NAND restoration.
- SLC or SLCCMPT backups.
- General-purpose console unbricking.
- USB storage backups.

An MLC image alone is not a complete NAND backup.

## Hardware compatibility

Validation was performed on one European 32 GB
Wii U running system version 5.5.5E.

Other hardware revisions, regions, system versions
and 8 GB consoles remain unverified.

## Backup integrity

The MLC dumper checks write results, output sizes,
reported read errors and synchronization results.

It does not calculate cryptographic checksums
of the MLC data on the console.

Users should calculate and verify SHA-256 checksums
on a computer.

The overwrite protection is based on preflight
destination checks, not atomic exclusive creation.

Successful synchronization and readback cannot
guarantee physical SD card durability.

## Error handling

Not every hardware failure has been reproduced
during real-console testing.

The complete MLC dump was tested using the
diagnostic build.

The public build passed separate functional
and overwrite protection tests.

## Restoration

Physical NAND restoration has not been tested.

Independent WFS extraction demonstrates that
the tested image is readable and decryptable.

It does not establish restoration compatibility,
including consistency requirements involving
other NAND regions and SCFM.

## Timing

The ETA is an estimate based on average throughput.

Long blocking operations may affect timing accuracy.

## Privacy

Never publish OTP, SEEPROM, raw NAND images,
unreviewed system logs or console identifiers.

Review screenshots before sharing them publicly.

## Recommended precautions

Keep multiple verified backup copies.

Use reliable SD cards and stable power.

Never interrupt an active backup operation.

Treat failed or incomplete dumps as invalid.
