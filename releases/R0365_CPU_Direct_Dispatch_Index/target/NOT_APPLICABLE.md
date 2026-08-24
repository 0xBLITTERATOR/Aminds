# Bare-Metal Target Validation — Not Applicable to this Release

Host-side only, and the machine model is not linked into the Raspberry
Pi 4 build today at all.

Recorded from Gate 3 so a future target release does not have to
re-derive it — what that release must confirm on hardware:

1. `kernel8.img` grows by **zero** bytes. `link.ld` marks
   `.bss (NOLOAD)` and `tools/check_rpi4_boot_image.sh` already guards
   it, its failure message naming NOLOAD explicitly.
2. `boot.S`'s `__bss_start`..`__bss_end` zeroing covers the added
   131,072 bytes before `kernel_main`. The guard's correctness depends
   on it and there is no `memset` in the build path to compensate —
   the builder emits zero calls, verified by disassembly under
   `-ffreestanding -fno-builtin`.
3. The 16 KiB stack, which sits *above* `.bss`, moved rather than
   shrank.
4. A Cortex-A72 re-measurement of the speedup. Every figure in this
   release is from an Apple-silicon VM and says nothing about the
   reference target — and ADR-0018 Alternative E's reopen trigger is
   precisely a Pi 4 measurement after the Custom Chipset milestone.

Bare-Metal Target Validation on physical hardware is performed by
Francesco alone.
