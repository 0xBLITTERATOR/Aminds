# R0374 — Tests

No host test executable: the build targets a freestanding AArch64
environment with no C library, so the project's `CHECK()` harness cannot
run there. `tools/check_rpi4_boot_image.sh` is the static safety net
that fills the same role, as it has since R0123, and R0374 adds three
checks to it.

One piece **was** testable on the host and was tested there: the
freestanding `snprintf`, compiled under renamed symbols and compared
against glibc's on the exact format `am_cpu_dump_state` uses — 20,000
random CPU states, byte-identical, and identical return values and
truncation behaviour across buffer sizes 0 to 80.

The host floor is unchanged and asserted: 25,446 PASS, zero FAIL,
Release configuration clean, MCL68 at `ALL_DONE`.
