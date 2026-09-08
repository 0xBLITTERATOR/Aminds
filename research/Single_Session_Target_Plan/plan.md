# Single-session RPi4 target plan — one sitting, three images

**Purpose:** batch every open target question into ONE physical RPi4 sitting,
so no question needs a second session. Prepared 2026-09-08 (Francesco asked to
prepare the matrix). Target validation is Francesco's alone (Manifest §34.5);
this document is the plan and the pre-declared reading rules, nothing more.

**Reference config for every boot:** `force_turbo=1`, heatsink, cool start;
`config.txt` otherwise unchanged. Each image prints temp/throttle — a boot with
`throttled≠0` at any point is void for that image, re-boot it.

**What one sitting answers:**
1. R0442 (the colour LUT) — does it ship, and does it move RTF-3? (Image A)
2. Is `den_collide` (collision detection) really ~50% of the model on the real
   Cortex-A72, as the host gprof profile found? (Images B, C)
3. Q-DN-COST's gated pre-code number: Denise's in-window per-CCK cost on the
   REPRESENTATIVE playfield (`busy_real`). (Image C)

All three images are verified to BUILD on the dev host as of 2026-09-08.

---

## Image A — R0442 colour LUT + R-PO (the ship/RTF-3 decision)

**Branch:** `release/r0442-display-colour-lut`. Normal build (NOT a profile
image — the R-PO stage is compiled out under `AM_ENGINE_PROFILE`).

```
git checkout release/r0442-display-colour-lut
cmake -B build-rpi4 -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake"
cmake --build build-rpi4        # -> build-rpi4/kernel8.img  (sha256 5d355a1d… as built here)
```

**Capture:**
- A **photo of the eight bands** — they must look **identical** to the current
  32-bpp image. This is a *coherency* check (the LUT output is byte-identical
  by construction, proven host-side 65536/65536); a wrong colour would mean the
  table wiring is broken, nothing about fidelity.
- The **`[R-PO]` block**: the four runs `none` / `+fbeff` / `+lut` /
  `+lut+audio`, plus each step's temp/throttle line.

**Pre-declared reading (ADR-0050):**
- **Validity (D4):** the `none` controls flat within ±1 of each other AND
  `throttled=0x0` throughout — else void, re-boot. NO absolute floor (the R0441
  fix): every reading is a same-image delta.
- **The finding:** `+lut` vs `+fbeff` (same image, same workload). `+lut`
  meaningfully faster → the conversion arithmetic WAS the residual, the LUT
  recovered it. `+lut ≈ +fbeff` → refuted; the residual is loop/store/scan-out,
  and **dirty-line skipping opens** (ADR-0050 D6).
- **Ship (D3):** ships iff bands coherent AND `+lut ≥ +fbeff` (not a
  regression) — a byte-identical improvement is kept regardless of size. If it
  ships, merge the branch to main.
- **RTF-3 (D5):** read `+lut+audio` — ≥ 1.25× closes RTF-3; 1.24-1.25×
  Francesco's margin call; below opens the next presentation lever.

---

## Image B — PMU profile on the busy guest (confirm the compute map on A72)

**Branch:** `main`. Profile build (byte-identical to the shipped image when the
option is OFF — proven, sha256 `d1d4834c…`).

```
git checkout main
cmake -B build-rpi4-pmu -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_ENGINE_PROFILE=ON
cmake --build build-rpi4-pmu    # -> build-rpi4-pmu/kernel8.img
```

This image runs the busy guest once per engine-id in a single boot and prints
the per-engine / per-class `[PMU]` table — now including the **new `dncol`
row** (`den_collide` alone; classes `outwin`/`inwin`).

**Capture:** the whole `[PMU]` table, plus the temp/throttle lines and the
"counter advancing / GHz" header.

**Pre-declared reading:**
- **Confirms the compute map on the A72:** `den` (Denise) should be ~42% of the
  run and `dncol` (collision) should be the bulk of it — the host gprof found
  `den_collide` ≈ 50% of the whole model. Compute `dncol / den` = collision's
  share of Denise on the real core.
- If `dncol` is a small fraction of `den` on the A72 (contra the host), that is
  itself the finding — the host QEMU/M1 result did not transfer, and Q-DN-COST
  re-aims. Either way the ~50% claim is settled on the target.

---

## Image C — PMU profile on the REPRESENTATIVE guest (Q-DN-COST's gated number)

**Branch:** `main`, with the embedded busy guest swapped to `busy_real`
(BPL1MOD −40, the non-uniform playfield, ADR-0049 D6). The swap is a build-time
regeneration of `guest_image_busy.h` — **do NOT commit it** (it would replace
the frozen busy referent on main); revert after building.

```
# from a clean main, with build/busyreal68k.bin present (cmake --build build --target busyreal68k … if needed)
python3 tools/embed_guest.py build/busyreal68k.bin /tmp/gib_real.h
sed -e 's/k_guest_image\b/k_guest_image_busy/g' \
    -e 's/GUEST_IMAGE_SIZE/GUEST_IMAGE_BUSY_SIZE/g' \
    -e 's/AMINDS_HAL_RPI4_GUEST_IMAGE_H/AMINDS_HAL_RPI4_GUEST_IMAGE_BUSY_H/g' \
    /tmp/gib_real.h > src/hal/rpi4/guest_image_busy.h
cmake -B build-rpi4-pmu-real -S src/hal/rpi4 \
      -DCMAKE_TOOLCHAIN_FILE="$(pwd)/tools/rpi4-baremetal.toolchain.cmake" \
      -DAMINDS_ENGINE_PROFILE=ON
cmake --build build-rpi4-pmu-real     # verified to build here (kernel8.img sha256 98356274…)
git checkout src/hal/rpi4/guest_image_busy.h    # revert the swap immediately
```

(`busy_real` = `busyreal68k.bin`, 854 bytes, sha256 `abe15d52…`; golden
`5b1cb0db…`, timing-invariant vs busy — same 134,784,170 CCK.)

**Capture:** the full `[PMU]` table on `busy_real`, temp/throttle.

**Pre-declared reading:**
- **Q-DN-COST's gated pre-code number:** `den:window` cyc/CCK on `busy_real` —
  the current 194 cyc/CCK was measured on the uniform busy guest and understates
  a real bitmap (F-2). This is the number ADR-0049 D6 requires to exist before
  Lever B (Q-DN-COST) may open to code.
- **`dncol` on `busy_real`:** whether collision detection dominates Denise on a
  representative playfield too (host said it is ~50% on both). This tells
  Q-DN-COST precisely what to attack — the collision path, not the
  colour/serialiser path.

---

## After the sitting — what each result triggers

| result | consequence |
|--------|-------------|
| Image A: `+lut ≥ +fbeff`, bands coherent | R0442 SHIPS — merge the branch to main; read D5's RTF-3 rule on `+lut+audio` |
| Image A: `+lut ≈ +fbeff` | LUT ships if not a regression, but recovers little → **dirty-line skipping opens** (D6) |
| Image A: `+lut+audio ≥ 1.25×` | RTF-3 closes |
| Images B/C: `dncol` confirms ~50% | Q-DN-COST's target is fixed (the collision path); its ADR can be drafted against the `busy_real` numbers |
| Image C: `den:window` on `busy_real` in hand | ADR-0049 D6's Lever-B prerequisite is satisfied — Q-DN-COST may open to code |

**Notes on discipline.** The profile images (B, C) are the research instrument:
byte-identical to the shipped kernel when the option is off (proven), model
semantics untouched, Roadmap §6 research. The `busy_real` guest swap for Image
C is a non-committed build-time step. None of this is a release or an ADR; the
only release in flight is R0442 (Image A), whose ADR-0050 is already ratified.
Sending the captures back is the hand-off; reading them against the rules above
is the next session's Gate 5 / decision work.

---

## Addendum (2026-09-08) — R0443 collision LUT SHIPPED; confirm its A72 magnitude

R0443 (the Denise collision LUT) shipped to main. The host measured ~+18% on
the representative guest (busy_real 6.12x->7.45x) and ~0 (a ~1% regression) on
the uniform busy guest; the A72 magnitude is owed. Fold into the same sitting:

- **Images B and C now run on the SHIPPED (LUT) image** — the DENCOL PMU slot
  will show `den_collide` is now small on the A72 (the LUT collapsed it); `den`
  (Denise) total drops on busy_real relative to the pre-R0443 ~42.6%.
- **Image E (optional, the direct A72 delta):** the same PMU/timed image built
  from the pre-R0443 commit (parent of merge 62b80d19) run on busy_real, to
  read the A72 busy_real ratio WITHOUT the LUT, versus the shipped image WITH
  it. This is the clean before/after that confirms the host's ~18% transfers to
  the A72. Skippable if the DENCOL drop in Images B/C is convincing on its own.

Pre-declared reading: if the A72 shows den_collide small on the shipped image
and busy_real materially faster than the pre-R0443 build, R0443's host result is
confirmed on the target. If the A72 shows NO win (the compiler/branch-predictor
on the A72 already made the old branchy loop as cheap as the LUT, as happened on
the uniform host guest), that is recorded — R0443 stays shipped (bit-identical,
not a regression on real content) but the win is host-only, a datum for future
levers. Either way R0443 is already shipped on fidelity grounds; this only sizes
the performance benefit on the target.
