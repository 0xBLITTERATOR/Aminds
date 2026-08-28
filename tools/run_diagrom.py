#!/usr/bin/env python3
"""R0417 (ADR-0032 Decision 8) - run the DiagROM instrument.

DiagROM (ChuckyGang/DiagROMV2) is the Custom Chipset milestone's FIRST
EXTERNAL ORACLE: a diagnostic ROM written by somebody who never saw this
project, executed against this machine, whose 9600-8N1 output goes out
through Paula's own serial port - the register set R0417 implements.

WHAT THIS SCRIPT IS AND IS NOT.  It is an INSTRUMENT, run when the image
is available, exactly like the SingleStepTests sweep (tools/vecflat.py)
and the MCL68 track.  It is NOT part of `cmake --build build --target
verify` and must never become part of it: the image is FETCHED, NEVER
COMMITTED, so a gate depending on it would fail on a clean checkout.

Its findings are REPORTED, never auto-corrected.  If it surfaces what
looks like a DiagROM-side defect, that is FRANCESCO'S to report to its
author personally - never an AI-drafted message (R0415's own
recommendation, adopted at ADR-0032 D8).

Usage:
    tools/fetch_diagrom.sh                 # once, into ./diagrom
    python3 tools/run_diagrom.py           # finds the image and the driver
    python3 tools/run_diagrom.py --rom PATH --frames 20

Exit status mirrors the driver's: 0 ran, 1 nothing to run, 2 the image
cannot be placed on the ratified memory map (a finding, printed in full).
"""

import argparse
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

DEFAULT_ROMS = [
    os.path.join(ROOT, "diagrom", "diagrom_nosum.bin"),
    os.path.join(ROOT, "diagrom", "DiagROM"),
]

DEFAULT_DRIVERS = [
    os.path.join(ROOT, "build", "am_diagrom_run"),
    os.path.join(ROOT, "build_verify", "am_diagrom_run"),
]


def first_existing(paths):
    for p in paths:
        if os.path.isfile(p):
            return p
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--rom", help="the DiagROM image (default: ./diagrom/...)")
    ap.add_argument("--driver", help="the built am_diagrom_run executable")
    ap.add_argument("--frames", type=int, default=10,
                    help="PAL frames to run (default 10)")
    args = ap.parse_args()

    rom = args.rom or first_existing(DEFAULT_ROMS)
    if rom is None or not os.path.isfile(rom):
        print("No DiagROM image found.")
        print("  Fetch the official binary first - it is deliberately NOT")
        print("  committed to this repository (ADR-0032 Decision 8):")
        print("")
        print("      tools/fetch_diagrom.sh")
        print("")
        print("  then re-run this script.  Nothing in `verify` depends on it.")
        return 1

    driver = args.driver or first_existing(DEFAULT_DRIVERS)
    if driver is None:
        print("The instrument's driver has not been built.")
        print("  Build it - it is an ordinary CMake target and is NOT part of")
        print("  `verify`:")
        print("")
        print("      cmake --build build --target am_diagrom_run")
        print("")
        return 1

    print("image  :", rom)
    print("driver :", driver)
    print("")
    sys.stdout.flush()
    return subprocess.call([driver, rom, str(args.frames)])


if __name__ == "__main__":
    sys.exit(main())
