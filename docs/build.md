# YASND-WiiU - Build instructions

## Requirements

Validated development environment:

- MSYS2 on Windows 11
- devkitPro
- devkitARM r68
- ARM GCC 16.1.0
- GNU Make 4.4.1
- Python 3

## Standard build

    make clean
    make -j1 YASND_SELFTEST=0

The resulting recovery_menu payload does not contain
the Format Self-Test diagnostic.

## Diagnostic build

    make clean
    make -j1 YASND_SELFTEST=1

This enables the Format Self-Test menu entry.

Always perform a clean build when switching between
standard and diagnostic configurations.

## Parallel compilation

    make clean
    make -j4 YASND_SELFTEST=0

The MCP symbol header now explicitly depends on the
MCP ELF file.

A clean parallel build was successfully tested on
2026-12-13. Its payload was byte-for-byte identical
to the sequential build.

## Native automated tests

    python3 -u tests/test_format.py

A native GCC compiler is required.

Expected result: 30,378 successful conversions.

## Known build warnings

Some unused legacy functions remain in the source.
These warnings will be addressed during the safety
and source cleanup audit.
