# Changelog

## v1.0.0 - Unreleased

Planned first public release.

### Added

- Standalone MLC backup.
- Graphical progress interface.
- Elapsed time, average speed and ETA.
- Written byte and part counters.
- Read fallback and unreadable sector counters.
- Explicit progress and terminal states.
- SD capacity preflight.
- Backup overwrite protection.
- Individual part size verification.
- Detailed MLC backup journal.
- Automated regression tests.
- Diagnostic build configuration.
- English and French README documentation.

### Improved

- MLC read and write error handling.
- Memory allocation checks.
- Storage geometry validation.
- File and volume synchronization checks.
- OTP and SEEPROM readback verification.
- System log copying and destination checks.
- Button handling.
- Startup and shutdown error handling.
- Integer formatting and timer handling.
- Build dependency handling.

### Removed

- Unrelated general-purpose recovery features.
- SLC and SLCCMPT dumping.
- NAND cloning.
- Network configuration and wupserver.
- WUP installation.
- Parental control editing.
- GamePad pairing.
- System region modification.
- Online system data submission.

### Validation

- 88834 automated checks passed.
- 8 graphical scenarios passed.
- Complete 32 GB console MLC backup.
- Independent WFS extraction of 2151 files.
- Public build functional tests: 11/11.
- Normal console operation checks: 11/11.

### Known limitations

- Tested on one European 32 GB Wii U.
- Complete backup tested with diagnostic build.
- Physical NAND restoration not tested.

## Internal development milestones

- v0.00-baseline: upstream build baseline.
- v0.01-alpha: initial standalone MLC implementation.
- v0.02-alpha-format: integer formatting improvements.
- v0.02-alpha-integration: graphical progress integration.
- v0.02-alpha-hardened: safety and validation improvements.

These milestones were internal development versions,
not public releases.
