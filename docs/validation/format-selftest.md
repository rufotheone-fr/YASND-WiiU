# YASND-WiiU - 64-bit formatting validation

## Identification

- Project: YASND-WiiU
- Version: v0.02-alpha development build
- Author: RuFo_ThE_oNe
- Test date: 2026-12-13
- Hardware: Nintendo Wii U, 32 GB, EUR
- System version: 5.5.5E

## Background

The v0.01-alpha MLC backup produced correctly sized
output files, but several numeric fields in mlc.log
were incorrectly formatted.

The suspected cause was the handling of 64-bit
variadic arguments by the IOSU formatting functions.

A dedicated integer conversion module was implemented
to avoid passing 64-bit values to these functions.

## Implementation

- Unsigned 64-bit decimal conversion
- Zero-padded decimal conversion
- Uppercase hexadecimal conversion
- Fixed-size output buffers
- No standard C formatting dependency in the
  conversion module

## Native automated tests

- Known boundary values
- 10,000 deterministic random values
- Multiple padding widths
- Buffer guard verification
- String terminator verification

Result: 30,378 conversions passed.

## Wii U hardware tests

| Test | Result |
| --- | --- |
| Sector count | PASS |
| MLC bytes | PASS |
| Geometry log | PASS |
| MLC MiB | PASS |
| Padded decimal | PASS |
| Progress text | PASS |
| Sector hex | PASS |
| Retry log | PASS |
| Read error log | PASS |
| Complete summary | PASS |
| Incomplete summary | PASS |
| UINT64_MAX decimal | PASS |
| UINT64_MAX hex | PASS |

Result: 13/13 passed.

## Visual formatting checks

    Progress: 02147483648 / 31205621760
    Errors: 7 - Bad sectors: 0
    Result: COMPLETE - Hex: FFFFFFFFFFFFFFFF

Result: 3/3 passed.

All values above were simulated.

## General hardware checks

- Payload startup: PASS
- Self-test menu entry: PASS
- Diagnostic execution: PASS
- Automated result display: PASS
- Progress display: PASS
- Error counter display: PASS
- Result and hexadecimal display: PASS
- Return to main menu: PASS
- Normal shutdown: PASS

Result: 9/9 passed.

## Tested payload SHA-256

    ab72a09deb8b05a4e4d180b6c82fa115249e79937972cc4652dd632fb425306c

## Limitations

The self-test validates numeric conversions and
representative IOSU formatting operations.

It does not perform a NAND backup, raw NAND access,
filesystem unmounting or backup file creation.

End-to-end validation of the corrected mlc.log
requires a subsequent complete MLC backup.

NAND restoration was not tested.

## Development transparency

Project objectives, compilation, hardware testing
and result validation: RuFo_ThE_oNe.

Source analysis, code generation, debugging,
test design and documentation assistance: ChatGPT.

## Follow-up build validation

After the hardware test, the diagnostic string
comparison was updated to use explicit buffer bounds.

The diagnostic was made optional through the
YASND_SELFTEST build flag.

Results:

- Diagnostic build: PASS
- Diagnostic strings present: PASS
- Standard build: PASS
- Diagnostic strings absent: PASS
- Diagnostic function symbol absent: PASS
- Clean parallel build: PASS
- Required MCP symbols generated: PASS
- Sequential and parallel payloads identical: PASS
- Native regression tests: 30,378/30,378 PASS

Updated diagnostic payload SHA-256:

    e0f4c165bb2d9b18060d693fb80b756ceb4832f51c24d8d080fd50549244844d

Standard payload SHA-256:

    1e65cc5c14d352657809dd2e6580e2ab0e9e7c7358f72cb58588df38f6d18545

The updated bounded diagnostic and the standard
payload have not yet been retested on hardware.

The original hardware validation remains associated
with the original diagnostic payload hash.
