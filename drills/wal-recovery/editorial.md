Recovery is a loop: read the header if 8 bytes are left, check the length against what remains, check the checksum, and accept the record or stop.

- **The length isn't trusted until it's checked.** Write `length > left - 8`, not `pos + 8 + length > size`. With 32-bit arithmetic, the second can overflow and pass.
- **Stop at the first bad record.** Skipping it and carrying on would replay later changes without an earlier one, which gives a state that never existed.
- **Truncate to `valid_bytes`** before adding new records. Otherwise they'd sit after the garbage, and the next recovery would never reach them.
- **Zeros aren't a valid record.** Some file systems leave a block of zeros after a crash. With a checksum whose value for a zero length isn't 0, an all-zero header fails.

FNV-1a keeps the drill short. Real systems use CRC-32C, which detects more kinds of damage and has its own instruction on x86-64.
