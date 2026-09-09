# Denise cost — findings

## §1 — Where the cost is inside Denise (host, 2026-09-09)

**Environment:** `MEASURED ON QEMU/M1`, gprof, `-O2 -pg -g -fno-omit-frame-pointer`
(no LTO). Denise functions marked `__attribute__((noipa))` so each keeps a
plain symbol (see §2 for why `noinline` was not enough). Workloads: the frozen
busy guest and the representative `busy_real` (landed on main this morning),
both 134,784,170 CCK. Collision is the shipped R0443 LUT.

| function | self % (busy_real) | self % (busy) | calls | reading |
|---|---:|---:|---:|---|
| **`den_tick` own body** | **27.35** | **25.81** | 135,031,661 (1/CCK) | the per-CCK core: six-plane serialiser shift, `den_hist`, priority resolution, the hold, the four-period emit — with every callee separated out |
| `am_chipset_tick` (rest, inlined) | 19.60 | 19.22 | 134,784,170 | bpl/cop/aud/cia glue |
| `den_colour` | 6.09 | 5.81 | ~312M | colour/code lookup — partly per-call overhead |
| `den_collide` | 5.09 | 5.36 | 539,136,680 (4/CCK) | the LUT; **this % is instrumentation overhead** (mcount + a forced call ×539M) — the target measured it net ~0 |
| `den_sprites` | 4.98 | 7.60 | 539,136,680 (4/CCK) | sprite mux — partly per-call overhead |
| `den_load` | 0.00 | 0.11 | 9,743,360 | bitplane load, negligible |
| `den_collide_rebuild` | 0.00 | 0.00 | **2** | init + reset only — confirms the eager rebuild fires exactly as designed |

**Conclusions.**
1. **Denise's cost is concentrated in `den_tick`'s own per-CCK body (~27%)**,
   not in the callees. Colour + sprites together are ~11% and part of that is
   the forced-call overhead of this measurement. This is the research's target.
2. **It is largely content-independent:** busy (uniform) and busy_real
   (non-uniform) give den_tick 25.8% vs 27.4%. The serialiser shifts every CCK
   regardless of the bits; F-2's "the uniform guest understates a real bitmap"
   applied to collision (now free) and the colour shortcut, not to the
   serialiser body.
3. Denise total ≈ 43% here, consistent with the A72's ~40% (`den` classes,
   Boot 2/3). The host split is therefore a usable map of the target.
4. Caveat (standing): per-call gprof overhead inflates the billion-call callees;
   treat `den_colour`/`den_sprites` as *at most* ~5-6% each, and `den_tick`'s
   ~27% as the robust figure (one call per CCK, the same call rate the shipped
   build has).

## §2 — Method lesson: `noinline` is not enough for gprof; use `noipa`

A first pass with `__attribute__((noinline))` produced a nonsensical profile:
`den_collide_rebuild` at ~45% with 135,031,663 calls, and `den_tick`,
`den_colour`, `den_sprites` absent. `nm` showed why: GCC honoured `noinline` but
emitted **IPA clones** (`den_tick.isra.0`, `den_colour.constprop.0`,
`den_sprites.constprop.0`); gprof did not index those local clone symbols, so
every address between `den_collide_rebuild` (0xdbe0) and the next symbol it knew
(`am_chipset_tick`, 0x11280) was attributed to `den_collide_rebuild`. The 135M
"calls" were den_tick's. (A rebuild really running 135M times would take minutes
per run — 37 cycles/call was the tell; the 2-call figure after the fix is the
truth.) **`__attribute__((noipa))`** forbids inlining *and* cloning, yields plain
symbols, and gives the table above. Recorded so the next profile does not
repeat it — the same family of instrumentation artifact that inflated
`den_collide` to "~50%" earlier in this campaign.

## Next measurements (charter §Method)

- A finer split *inside* `den_tick` (serialiser vs priority vs hold vs emit).
- The S2/S3 dependency analysis: every per-CCK Denise input and every
  CPU-readable per-CCK Denise output.
