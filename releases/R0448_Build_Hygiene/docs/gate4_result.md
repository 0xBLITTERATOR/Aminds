# R0448 — Gate 4 result (2026-09-10)

| oracle | reading | verdict |
|---|---|---|
| `verify`, default configuration | exit 0, every suite PASS | PASS |
| `verify`, `CMAKE_BUILD_TYPE=Release` | exit 0, every suite PASS — **the first Release-configuration `verify` in the repository's history** (it did not compile before this release) | PASS |
| default cross build (`src/hal/rpi4`, toolchain file) | `kernel8.img` 528,152 B, sha256 `44c24df8d6390bb4…` — **byte-identical to main's before the `link.ld` change** (same size, same sha); warnings: only the four pre-existing `freestanding.c:113` `-Wstringop-overflow=`; **no "RWX permissions" note** | PASS |
| profile cross build (`-DAMINDS_ENGINE_PROFILE=ON`) | compiles again (main's did not, R0447 erratum): `kernel8.img` 531,356 B, sha256 `b8fdb4639f9c35c4…`; same four warnings; no RWX note | PASS |
| program headers (`readelf -lW`, `tests/host/readelf_before.txt` / `readelf_after.txt`) | before: ONE `LOAD` `RWE` (offset 0x10000, filesz 0x80f18, memsz 0x1f2550); after: THREE — `R E` 0x80000 (0x74d2c), `R` 0xf4d30 (0xc1e8), `RW` 0x101000 (filesz 0, memsz 0x171550 = `.bss` + stack) | as designed |
| diff scope | `tests/machine/test_serial_quiescence.c` (one line), `src/hal/rpi4/link.ld` (PHDRS + three `:segment` annotations + one comment), `src/hal/rpi4/main.c` (`audio_drain_cb` moved before the `#ifndef`), the release folder, one erratum note in R0447's document | §6.5 |

No golden, no header, no model file touched; `sizeof(am_machine_t)`
unchanged by construction (no header edit).
