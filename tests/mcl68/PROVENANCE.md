# MCL68 opcode test suite — provenance and licence

`Test_Suite.bin` is the assembled MCL68 opcode test suite by **Ted
Fried, MicroCore Labs**, taken unmodified from

    https://github.com/MicroCoreLabs/Projects
    MCL68/MC68000_Test_Code/Test_Suite.bin

created 2020-07-14 and distributed under the **MIT licence**, whose
text is reproduced in the suite's own source header:

> Copyright (c) 2020 Ted Fried
>
> Permission is hereby granted, free of charge, to any person obtaining
> a copy of this software and associated documentation files (the
> "Software"), to deal in the Software without restriction, including
> without limitation the rights to use, copy, modify, merge, publish,
> distribute, sublicense, and/or sell copies of the Software, and to
> permit persons to whom the Software is furnished to do so, subject to
> the following conditions:
>
> The above copyright notice and this permission notice shall be
> included in all copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
> EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
> MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
> NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS
> BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
> ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
> CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
> SOFTWARE.

## Why this one IS vendored, when the reference vectors are not

R0367 deliberately does not commit the SingleStepTests corpus: ~138 MB
of third-party data with its own upstream and its own version. This
binary is **61,480 bytes**, MIT-licensed, and has been stable since
2020. Vendoring it costs nothing, keeps `verify` runnable from a clean
checkout with no network, and pins the exact artefact every recorded
result in this repository was measured against.

`assertion_sites.h` is generated from the suite's own assembler listing
by `tools/mcl68_sites.py`; the listing itself is not vendored because
it is only needed to regenerate that header.

## What this suite is, and is not

It is a 6,730-line self-checking 68000 program with **1,082 assertions
across 58 opcode families**, whose oracle is its author's reading of the
Motorola manual, cross-checked on the Easy68K simulator.

It is **not** an Authorized Technical Ground Truth source (Manifest
§4.3.1) and does not outrank the MC68000 manual. R0367's specification
S-6 governs it exactly as it governs the reference vectors: a
disagreement is a question, not a verdict.

Its own author's experience is recorded here as a calibration: having
passed this suite, he later used the Tom Harte vectors to find subtle
errors it had missed. Passing MCL68 is a weaker statement than passing
the vectors — which is why this project runs **both**, on different
axes. MCL68's axis is integration: real instruction sequences, real
subroutine calls, a populated exception vector table, and a program
that runs rather than 300,000 isolated cases.
