# R0478 — The diskette is named at build time, not hardcoded

**OPENED and IMPLEMENTED 2026-09-21** under Manifest §28.3, on **A2-R3** —
registered the moment Francesco's first demo met it. Owner: the boot path.

## The problem, in one line

`main.c` hardcoded `"Wb13_1.adf"`, so **any other diskette had to be renamed to
that on the card**. Trying a demo therefore cost the Workbench image, and the
loader read as broken rather than as a convention.

## The decision, DECLARED and deliberately small

> **The diskette is a configure-time option, `AMINDS_DISK_IMAGE`, defaulting to
> `Wb13_1.adf`.**

**Why configure-time and not a boot-time chooser.** Every bench plan in this
repository already has Francesco run `cmake` with `-DAMINDS_IMAGE_NAME`, so
naming the diskette in the same command **costs him no gesture he is not already
making**. A chooser would have to invent a boot-time UI, a timeout, and a
default-selection rule for a card that — his own capture proves — also carries
macOS `._` resource-fork files that are not diskettes. None of that is needed to
close A2-R3, and §6.5 says so.

**What it does NOT solve, stated plainly:** a **multi-disk** demo still cannot be
handed disk 2, because there is no runtime disk change. That needs a design of
its own — `am_machine_disk_eject` already exists in the model, so the missing
half is the HAL's and the user's gesture, not the machine's. Registered below.

**Reversible with one word**, and the cost is visible: a runtime chooser is a
release, not a flag.

## The diskette goes in the banner, and that is not decoration

Under Francesco's standing rule that **every image announces itself on the UART**
so a capture cannot be attributed to the wrong image, the diskette is now a build
variable exactly as the image name is — so a capture that did not name it could
be attributed to the **wrong disk**. That is the same defect one level down, and
this release would have created it. The banner now reads:

```
=== Aminds IMAGE: r0478-test [layout=default kickstart=yes music=on disk=Capricorn One (Cydonia).adf] ===
```

**A defect caught in my own change, recorded rather than quietly fixed:** the
append was first written *below* the `add_compile_definitions` that freezes
`_img_cfg` into `AMINDS_IMAGE_CONFIG`. It compiled, it built, and the banner
would silently have omitted the diskette — a no-op that looks like a feature.
The ordering is now commented as load-bearing.

## Evidence

| criterion | result |
|---|---|
| a non-default diskette configures, builds and **reaches the image** | `-DAMINDS_DISK_IMAGE="Capricorn One (Cydonia).adf"` → build rc=0, and the shipped `kernel8.img` carries **both** the load name and the banner string |
| the banner names it | `disk=Capricorn One (Cydonia).adf`, verified with `strings` on the image, not assumed |
| **the default is unchanged** | `disk=Wb13_1.adf`, so **no existing bench plan changes** |
| cross build and cross `verify` | rc=0 / rc=0 |
| host `verify` | rc=0, **29,518 `[PASS]`, 0 `[FAIL]`** — unchanged, as it must be: this touches cross-only build plumbing |

## What remains Francesco's

Nothing, for this release — it has no bare-metal criterion of its own, and it
will simply be in force at his next sitting. **At that sitting the gesture is
one extra flag:**

```sh
-DAMINDS_DISK_IMAGE="Capricorn One (Cydonia).adf"
```

and the banner must then read `disk=Capricorn One (Cydonia).adf`. **If it reads
`disk=Wb13_1.adf` the flag did not take and the sitting is testing Workbench.**

## Register

| id | item | owner / trigger |
|---|---|---|
| **R-DS1** | **No runtime disk change.** A multi-disk demo cannot be given disk 2. `am_machine_disk_eject` exists in the model and is exercised by host tests; what is missing is the HAL's gesture and the user's way of asking for it | Historical Validation; trigger: a demo or game that asks for a second diskette — which is the first thing a two-disk demo will do |
| **R-DS2** | The card carries macOS `._` resource-fork files (4,096 bytes) beside the real images, visible in Francesco's own listing. Harmless while the name is exact; **any future "pick a disk automatically" rule must skip them** or it will try to mount one | Historical Validation; trigger: the runtime chooser of R-DS1 |

---

## Gate 5 — FROZEN 2026-09-29 *(block written by R0502 on 2026-09-29, the Frozen Reference disposition sweep; the freeze is dated to its evidence)*

§32.1 functional: the diskette is named at configure time (`AMINDS_DISK_IMAGE`, default `Wb13_1.adf`); a non-default diskette configures, builds and reaches the image (table above); commit `88be452d`, 2026-09-21. §32.3 validation: host and cross `verify` `rc=0`; bare-metal — every bench image since 2026-09-21 was built with a named diskette and booted it on the board (`r0484-bench` 2026-09-22, `r0490-bench` 2026-09-23, `r0496-bench` and `r0498-bench` 2026-09-24; the sittings are in the Platform Input register). §32.4: residuals **R-DS1** (no runtime disk change — delivered afterwards by R0479, frozen 2026-09-21, so the row is closed by it) and **R-DS2** (macOS `._` files beside the images) carried. Frozen on this evidence by R0502.
