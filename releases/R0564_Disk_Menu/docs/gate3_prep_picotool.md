# R0564: a picotool that can save the RP2040's flash (Question 18 (a))

Prepared 2026-11-17, ahead of Gate 3. It is needed for boot 0's step "save the flash before the reflash" (ADR-0086 D8.5, Question 18 (a)).

- **Why a new build.** The picotool that the firmware build fetches is built without USB, so it has no `save` command (ADR-0086 Question 18). This machine now has libusb-1.0 1.0.28 (`pkg-config --modversion libusb-1.0`).
- **Source.** The same picotool source the firmware build fetched: `/home/francesco/aminds-build/r0564-gate0-rp2040/_deps/picotool-src`, commit `6f6458d`, "release picotool version 2.3.0".
- **Build.** The binary is `/home/francesco/aminds-build/picotool-usb/picotool`, sha256 `772646f13e29e349…`. It reports `picotool v2.3.0 (Linux, GNU-14.2.0, Release)`. The command was:

  ```
  PICO_SDK_PATH=/home/francesco/pico/pico-sdk cmake -S <picotool-src> -B /home/francesco/aminds-build/picotool-usb -DCMAKE_BUILD_TYPE=Release
  make -j4
  ```
- **The command exists.** `picotool help save` lists `-a, --all` "Save all of flash memory" and `-v, --verify` "Verify the data was saved correctly".
- **USB access.** No picotool udev rule is installed (`/etc/udev/rules.d/` is empty). The source ships `udev/60-picotool.rules`. So the run sheet must either:
  - run the save with `sudo`, or
  - install that rule first, which also needs `sudo`.

  The run sheet (Gate 3) chooses one and writes the exact steps.
- **Not done.** Nothing was connected or flashed. The board steps are Francesco's.
