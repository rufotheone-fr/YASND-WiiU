# User guide

## Controls

- EJECT: navigate through menu entries.
- POWER: select the highlighted entry.

Follow the on-screen instructions.

## MLC backup

1. Prepare an SD card with sufficient free space.
2. Launch YASND-WiiU.
3. Select Dump MLC.
4. Follow the confirmation instructions.
5. Wait until the backup finishes.
6. Follow the shutdown instructions.

Do not remove the SD card or interrupt power.

The progress screen displays written data, percentage,
part count, elapsed time, average speed, estimated
remaining time and read error counters.

Existing MLC backup files are protected against
overwriting. Insufficient free space also prevents
the operation from starting.

## Output files

The MLC image is split into parts of up to 2 GiB:

    mlc.bin.part01
    mlc.bin.part02
    ...
    mlc.log

The tested 32 GB console produced 15 parts,
totalling 31,205,621,760 bytes.

Do not assume that every console has this geometry.

## OTP and SEEPROM

Select Dump OTP + SEEPROM to save:

    otp.bin
    seeprom.bin

Both files contain sensitive console-specific data.

Keep them private and securely backed up.

## System logs

Select Dump Syslogs to copy system log files
into the logs directory.

An existing logs directory is not overwritten.

System logs may contain private information.

## Verifying a backup on a computer

Check the final result displayed by YASND-WiiU,
the MLC journal and all individual part sizes.

Calculate SHA-256 checksums before archiving.

Using Bash, from the backup directory:

    sha256sum mlc.bin.part* mlc.log > SHA256SUMS.txt
    sha256sum -c SHA256SUMS.txt

After checking that all expected parts are present,
correctly numbered and no unrelated files match
the pattern, reconstruct the image in numerical order:

    test ! -e mlc.bin && cat mlc.bin.part[0-9][0-9] > mlc.bin

Verify the reconstructed size against the expected
size recorded in mlc.log.

Use a destination filesystem supporting files
larger than 4 GiB, with sufficient free space.

## Independent WFS validation

WFS Tools can inspect and extract the reconstructed
MLC image using the matching console OTP.

    wfs-info --input mlc.bin --type mlc --otp otp.bin

    wfs-extract --input mlc.bin --type mlc \
        --otp otp.bin --output Extracted

Use a new extraction directory.

WFS Tools:
https://github.com/koolkdev/wfs-tools

Successful extraction is useful evidence of backup
readability, but does not prove restoration safety.

## Failed backups

Do not treat incomplete backups as valid images.

Preserve the journal and incomplete files for analysis.

Move existing backup files to a separate location
before attempting another backup.

Never delete your only backup copy.

YASND-WiiU does not provide NAND restoration.
