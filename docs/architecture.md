# Technical architecture

## Upstream foundation

YASND-WiiU derives from the Wii U Recovery Menu
by GaryOderNichts and the extended fork by jan-hofmeier.

It retains the IOSU execution environment,
kernel and MCP integration, graphics foundation
and required low-level interfaces.

Unrelated recovery features have been removed.

## MLC backup pipeline

The backup implementation performs:

1. SD mount and destination checks.
2. Existing backup detection.
3. MLC geometry validation.
4. Available capacity verification.
5. Storage preparation and raw MLC access.
6. Block-based reads and SD writes.
7. Sector-level fallback on failed block reads.
8. Part size verification and file synchronization.
9. Final resource cleanup and volume synchronization.
10. Explicit success or failure reporting.

The implementation uses 512-byte logical sectors
and reads blocks of 128 sectors.

Output parts are limited to 2 GiB.

The free-space preflight includes a 64 MiB margin.

An unrecoverable sector read aborts the backup.

Incomplete output files are retained.

## Progress modules

- yasnd_format: integer formatting without relying
  on unsupported 64-bit printf conversions.
- yasnd_progress: progress and part calculations.
- yasnd_clock: elapsed time tracking.
- yasnd_metrics: transfer speed and ETA.
- yasnd_progress_ui: graphical presentation.
- yasnd_dump_progress: progress state coordination.

Progress states:

    RUNNING
    FINALIZING
    SUCCESS
    FAILED

The progress controller rejects invalid transitions
and regressing data counters.

The FAILED state is terminal.

SUCCESS requires complete written data and no
reported unreadable sectors.

The dumper additionally checks file sizes and
synchronization results before reporting success.

## Timing

The hardware timer is tracked using unsigned
32-bit counter differences accumulated into
a 64-bit elapsed counter.

The timer frequency used is 1,942,400 Hz,
based on hardware measurements.

The counter wraps approximately every 36 minutes
and 51 seconds.

A blocking operation lasting longer than a full
counter period may cause elapsed time undercounting.

## OTP and SEEPROM

Both data sets are read before output creation.

Output files are checked for expected size and
read back for byte-by-byte comparison.

## System logs

Regular files are copied with explicit checks
for read, write, size and synchronization errors.

Directory entries and destination names are checked
before copying.

## Build variants

YASND_SELFTEST=0: public build.

YASND_SELFTEST=1: diagnostic build with additional
formatting, timing and graphical test functionality.

See build.md for compilation instructions.
