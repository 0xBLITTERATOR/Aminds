# How to Build and Verify Aminds (R0001)

This guide assumes no prior experience with C, CMake, or the command
line beyond opening a terminal and typing commands into it. If any step
doesn't work as described, stop and share the exact text you see with
your AI Engineering Partner — don't try to guess a fix.

## What you need installed

1. **A C compiler.**
   - macOS: open Terminal and run `xcode-select --install`.
   - Linux (Debian/Ubuntu): `sudo apt install build-essential`.
   - Windows: install "MSYS2" from msys2.org, then inside the MSYS2
     terminal run `pacman -S mingw-w64-x86_64-gcc`.
2. **CMake**, version 3.20 or newer.
   - macOS: `brew install cmake` (requires Homebrew, brew.sh).
   - Linux (Debian/Ubuntu): `sudo apt install cmake`.
   - Windows: download the installer from cmake.org/download.

To check either is installed, run:

    cc --version
    cmake --version

If both print a version number (not "command not found"), you're ready.

## Building Aminds

From the root of the repository (the folder containing `README.md`),
run:

    cmake -S . -B build
    cmake --build build

The first command prepares the build. The second one actually compiles
the code. If both finish without printing anything containing the word
"error," the build succeeded.

## Running the build check

    ./build/amcheck

You should see something of this shape — **the numbers are computed, so
they will differ from the ones printed here as the model grows**:

    Aminds - Virtual Amiga Platform
    Build check OK
      a machine composes            : yes
      opcodes the CPU decodes       : 54024 of 65536
      opcodes not decoded           : 11512

    This program deliberately does not name a release: it reports
    what it measured, not what it was told. For where the project
    stands, read CORRECTNESS_CAMPAIGN_STATE.md.

Proving it runs at all was the entire point of R0001, and still is.
**R0401 changed what it prints:** it used to end
`Release: R0001_Project_Foundation`, and printed that for four hundred
releases. A program that names a release has to be edited every
release, so it is wrong nearly always — and this was the first thing a
newcomer saw. It now reports what it can attest and computes every
figure, so there is nothing left in it to go stale.

If the opcode counts here differ from what you see, this guide is the
stale one, not your build. The figures asserted exactly live in
`tests/machine/test_cpu_dispatch_index.c`.

## Running the full verification

The two steps above are the minimum. To run everything R0001's
acceptance criteria require in one go:

    bash tests/verify_repository.sh

Read the output top to bottom. Every line starts with `[PASS]` or
`[FAIL]`. The last line tells you the overall result.

## If something fails

1. Copy the entire terminal output, not just the `[FAIL]` line.
2. Share it with your AI Engineering Partner and describe what step you
   were on.
3. Don't try to hand-edit files to make an error message go away unless
   your AI Engineering Partner walks you through why. An error you don't
   understand is more useful *unfixed* until it's explained — a silent
   workaround here is exactly the kind of hidden fix the Manifest (§2.6)
   asks the whole project to avoid, including at this infrastructure
   level.

## Recording the result

Once every check passes, write the outcome into
`releases/R0001_Project_Foundation/host/validation_report_template.md` —
that file becomes this Release's Host-Side Validation Evidence.
