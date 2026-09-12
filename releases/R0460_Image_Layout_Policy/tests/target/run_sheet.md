# R0460 — the sitting's run sheet (Francesco, on the Raspberry Pi 4)

**Eight boots, about fourteen minutes.** Each boot: power on, wait for
`*** R0375 PASS ***` (about 15 s), copy **the R0375 wall-clock line** and
**the four `[PMU]` lines**. On boots 1 and 3 only, let it run on to the
**R-PO capacity line** (about 40 s more) and copy that too. Power off
between boots.

All eight images are built from one tree: `release/r0460-image-layout-policy`
at `f8770cb7`, which is `main` `7c68b0c2` plus this release's Gate 3.

| # | file to copy to the SD card | read | why this boot exists |
|---|---|---|---|
| 1 | `kernel8-r0460-c0-rpo.img` | R0375 **+ capacity** | control — today's build |
| 2 | `kernel8-r0460-c0-ks.img` | R0375 | the 6.16 % same-source gap, now with counters |
| 3 | `kernel8-r0460-c4-rpo.img` | R0375 **+ capacity** | the candidate: the hot path pinned |
| 4 | `kernel8-r0460-c4-ks.img` | R0375 | with 3, the pair that decides |
| 5 | `kernel8-r0460-c5-rpo.img` | R0375 | the pin under perturbation |
| 6 | `kernel8-r0460-c2-rpo.img` | R0375 | the calibration: this one is **known** to be ~6.9 % slow |
| 7 | `kernel8-r0460-c5-ks.img` | R0375 | the perturbation's own pair |
| 8 | `kernel8-r0460-c0-rpo.img` (again) | R0375 | control, repeated last |

## The images, as built

| file | bytes | sha256 (first 32) |
|---|---|---|
| `kernel8-r0460-c0-rpo.img` | 541,220 | `0348e233a1868410a040357ea7ce320e` |
| `kernel8-r0460-c0-ks.img` | 798,252 | `46de83f62bbbdaf6688d56fa6ee9a5d0` |
| `kernel8-r0460-c4-rpo.img` | 541,396 | `4aa7e15f7a464b8a03a1b758d0fd94f0` |
| `kernel8-r0460-c4-ks.img` | 798,428 | `37b9e18ac4f45e3c83785c357765c789` |
| `kernel8-r0460-c5-rpo.img` | 532,948 | `44211d8a1d79dc35595a5693a3665148` |
| `kernel8-r0460-c5-ks.img` | 788,412 | `ffcb770512b969729d57a7590de9d091` |
| `kernel8-r0460-c2-rpo.img` | 570,308 | `897c5c6e80ceb18a95b6c77cbf57d026` |

C5 is 8,448 B smaller than C4, and its symbol table no longer carries
`k_guest_image_valkyries`: the music stage really did leave.

**These seven images do NOT yet print their own name.** From 2026-09-12
every image announces itself on the UART's first line, by Francesco's
instruction — but these were already built and staged, and he asked that
they not be rebuilt for it. So for this sitting the image is identified by
**the file you copy to the card**, and the hashes above are the check if a
capture ever needs attributing after the fact. Every image built after
this sitting carries the name line.

## What is new on the screen, and what it means

Every image now prints a `[PMU]` block right after the R0375 lines. It is
four lines. **Nothing in it needs interpreting on the day** — copy it as
it comes — but two words in it are worth knowing:

- `probe=ok` — the counters are counting. If it says
  `FAIL - THIS READING IS VOID`, that boot is void and the reading is not
  used;
- `health=ok` — the board answered the temperature and throttle query. A
  `NO REPLY` likewise voids that boot.

Each counter is printed with `(w=…)`, its wrap count. That is deliberate:
on 2026-09-04 this project printed six counters that looked plausible and
were wrong, because nobody counted the wraps.

## What must NOT happen, and what to do if it does

- **`throttled` other than `0x0`** on any boot: stop, let the board cool,
  and start the sitting again. A throttled boot is not comparable.
- **A boot that hangs before `*** R0375 PASS ***`**: send the capture as
  it is. The instrument enables the counters before the run, and a hang
  there is itself the finding.
- **Boots 1 and 8 disagreeing by more than 0.02×**: the sitting is void,
  and no candidate is chosen from it.

## Then

Send the eight captures. The rule that reads them was written before the
sitting and is in `specs/image_layout_policy.md` §4; nothing in it is
decided afterwards, and if the counters attribute nothing, that is a
recorded outcome and not a failure of the sitting.
