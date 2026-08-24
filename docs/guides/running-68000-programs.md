# How to Write, Build and Run Your Own 68000 Programs (R0359)

This guide is for playing with the machine by hand: writing a small
MC68000 program, compiling it, and watching Aminds execute it on your
Debian ARM64 development machine. It assumes you can open a terminal;
it assumes nothing about m68k assembly.

Everything here is **host-side**. Running the same binaries on the
physical Raspberry Pi 4 is a separate exercise that stays yours alone.

Every command below was executed exactly as written before this guide
was committed.

## What you need

The m68k cross toolchain, already installed in your home directory at
`~/m68k-cross/root/usr` (official Debian trixie packages, extracted
user-space because this machine has no root available — see R0359's
Release Document, disclosure 2). Nothing else: the Aminds runner is
built by the ordinary project build.

If the toolchain directory is ever lost, recreate it with:

```bash
mkdir -p ~/m68k-cross/debs && cd ~/m68k-cross/debs
apt-get download gcc-14-m68k-linux-gnu cpp-14-m68k-linux-gnu \
    binutils-m68k-linux-gnu libgcc-14-dev-m68k-cross \
    libgcc-s2-m68k-cross gcc-m68k-linux-gnu
cd ~/m68k-cross && for d in debs/*.deb; do dpkg -x "$d" root/; done
```

## Step 0 — set up your terminal

Run these four lines once per terminal, or put them in `~/.bashrc`:

```bash
export M68K=$HOME/m68k-cross/root/usr
export PATH=$M68K/bin:$PATH
export LD_LIBRARY_PATH=$M68K/lib/aarch64-linux-gnu
export AMINDS=$HOME/projects/Aminds
```

`LD_LIBRARY_PATH` is not optional: the assembler and linker look for
their own private libraries there, and without it you get
`error while loading shared libraries: libopcodes-...so`.

## Step 1 — compile an assembly program

```bash
m68k-linux-gnu-gcc -m68000 -ffreestanding -nostdlib -O2 \
    -T $AMINDS/tests/execution/link.ld prog.s -o prog.elf
m68k-linux-gnu-objcopy -O binary prog.elf prog.bin
```

The linker warns `.note.gnu.build-id section discarded` — harmless,
the linker script drops sections the guest has no use for.

## Step 2 — compile a C program

```bash
m68k-linux-gnu-gcc -m68000 -ffreestanding -fno-builtin -nostdlib -O2 \
    -fomit-frame-pointer -Wall -Wextra \
    -T $AMINDS/tests/execution/link.ld \
    $AMINDS/tests/execution/crt0.s prog.c \
    $AMINDS/tests/execution/runtime68k.c \
    -o prog.elf
m68k-linux-gnu-objcopy -O binary prog.elf prog.bin
```

Three project files do the work around your `prog.c`:

- `crt0.s` — installs the hostcall vector, calls `main`, halts with
  `STOP` when `main` returns.
- `runtime68k.c` — 32-bit multiply and divide helpers. The plain 68000
  multiplies and divides only 16 bits, so gcc emits calls to
  `__mulsi3`, `__udivsi3` and friends. libgcc is deliberately NOT
  linked (its default build may contain 68020+ instructions), so these
  come from the repository instead.
- `link.ld` — the memory layout: the hostcall stub at `$000FFC`, code
  from `$001000`, stack top `$078000`.

The linker warns `LOAD segment with RWX permissions` — expected for a
freestanding image with no memory protection.

## Step 3 — run it on Aminds

```bash
$AMINDS/build/am68k_host_run prog.bin
```

Full form: `am68k_host_run <image.bin> [load_address [entry]]`,
defaulting to `0xFFC` and `0x1000` — the addresses the linker script
uses. You only need the extra arguments if you write your own layout.

The runner prints diagnostics on **stderr** and your program's output
on **stdout**, so you can separate them:

```bash
$AMINDS/build/am68k_host_run prog.bin > output.txt 2> trace.txt
```

Exit codes: `0` the guest reached `STOP`; `2` an instruction failed
(the runner prints pc, sr and the opcode word); `3` the 100-million
step cap was hit; `4` a usage or load error.

If you have changed the machine model, rebuild the runner first:

```bash
cmake --build $AMINDS/build --target am68k_host_run
```

And to re-run the two official R0359 guests with their golden checks:

```bash
cmake --build $AMINDS/build --target execution68k
```

## The hostcall ABI, in four lines

There is no serial hardware involved. The guest talks to the outside
world through one instruction:

- **`TRAP #15`** — emit the character in `D0.B` on the host's stdout.
- **`STOP #$2700`** — exit; the runner stops when the CPU halts.
- The TRAP vector (number 47, address `$BC`) must point at the `rte`
  stub the linker script places at `$000FFC`. `crt0.s` does this for
  C programs; an assembly program does it itself.
- Everything else is a real 68000 executing real instructions through
  the ratified memory map. The character is emitted by the *runner*,
  which watches for the handler stub — the machine model knows nothing
  about the host (Manifest Sec 15.7).

## Template: assembly

Save as `ciao.s`, build with Step 1, run with Step 3. This exact file
prints `Ciao dal 68000!` in 85 instructions and 757 colour clocks.

```gas
    .section .hoststub,"ax"
_hoststub:
    rte

    .section .text.start,"ax"
    .global _start
_start:
    move.l  #_hoststub, 0xBC        | vector 47 = TRAP #15 -> the stub
    lea     msg, %a0
loop:
    move.b  (%a0)+, %d0             | MOVE sets Z on the byte moved
    beq     fine
    trap    #15                     | emit D0.B
    bra     loop
fine:
    stop    #0x2700

    .section .rodata
msg:
    .asciz  "Ciao dal 68000!\n"
```

## Template: C

Save as `ciao.c`, build with Step 2, run with Step 3. This exact file
prints its two lines in 2,006 instructions and 12,372 colour clocks —
about 1.7 milliseconds of Amiga 500 time.

```c
#include <stdint.h>

static void putc68k(char c)
{
    register char d0 __asm__("%d0") = c;
    __asm__ volatile ("trap #15" : : "d"(d0) : "memory");
}

static void print(const char *s)
{
    while (*s) putc68k(*s++);
}

static void print_u32(uint32_t v)      /* recursive: needs no buffer */
{
    if (v >= 10u) print_u32(v / 10u);
    putc68k((char)('0' + (v % 10u)));
}

int main(void)
{
    uint32_t i, s = 0;
    print("Ciao dal C compilato per 68000!\n");
    for (i = 1; i <= 10; i++) s += i * i;
    print("somma dei quadrati 1..10 = "); print_u32(s); putc68k('\n');
    return 0;
}
```

## What works today, and what does not

**Assembly is unrestricted in practice.** Write what you like.

**C works as long as your program keeps its data in registers.** The
CPU model does not yet decode most MOVE forms whose *destination is
memory*, and that is the one thing a C compiler does constantly. The
gap, measured against the dispatch table:

| Area | Legal forms | Missing |
|---|---|---|
| The MOVE matrix | 280 | **218 (78%)** |
| ADD / SUB / AND / OR / CMP `<ea>` forms | 280 | 9 (3%) |

So the arithmetic and logic families are essentially complete; the
hole is concentrated in "store something into memory". Concretely, all
three of these will stop your program today:

```c
char buf[12];            /* a local array -> MOVE.W #imm,(A7)      */
static char buf[12];     /* a static one  -> MOVE.W #imm,(xxx).W   */
*ptr = 0;                /* storing a constant through a pointer   */
```

This is not a defect in your program. It is a real, registered gap in
the CPU model: R0360 implemented the eleven forms the first compiled
binaries needed and *registered the remainder* (R0360 Release Document
Sec 5) rather than pretending the matrix was complete. Closing it
systematically is an open decision.

### Diagnosing a stop

When a program stops early you get a line like:

```
[am68k] step 303 failed: status=4 pc=0x00103C sr=0x2704 opcode=0x3EBC
```

`status=4` is `AM_ERROR_OPCODE_NOT_IMPLEMENTED`. To see which
instruction that opcode is:

```bash
m68k-linux-gnu-objdump -d prog.elf | grep -A2 103c
```

To find *every* undecoded instruction in a binary before running it,
the audit R0359 used is a short Python script comparing each opcode
word against the dispatch table — ask your AI Engineering Partner to
run it on your binary rather than reconstructing it by hand.

### Working around the gap

- Keep loop counters, accumulators and pointers in local scalar
  variables; gcc keeps those in registers at `-O2`.
- Print numbers recursively (as the template does) instead of
  formatting into a buffer.
- Read from arrays freely — reads are well covered. It is *writing*
  constants into memory that is missing.
- Or write the hot part in assembly and call it from C.

## Where the pieces live

| Path | What it is |
|---|---|
| `tests/execution/link.ld` | guest memory layout |
| `tests/execution/crt0.s` | C startup (vector, `main`, `STOP`) |
| `tests/execution/runtime68k.c` | 32-bit multiply/divide helpers |
| `tests/execution/smoke.s` | the official assembly guest |
| `tests/execution/cpu_test_suite.c` | the official 11-test C guest |
| `tests/execution/am68k_host_run.c` | the runner's source |
| `build/am68k_host_run` | the runner you invoke |

The runner boots the machine the way the hardware does: it builds an
8-byte ROM image holding the initial SSP and PC, calls
`am_machine_reset`, and lets the CPU fetch its own reset vectors
through the ROM overlay on the timed bus before clearing the overlay
the way real software would. Your first instruction is fetched by a
CPU that booted itself.
