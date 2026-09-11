# Three Pending Decisions — prepared 2026-08-26

> **Outcomes, recorded 2026-09-11 (R0455).** None of the three is still
> pending as this document frames it.
> - **A2 (ADR-0020):** already decided when this was written, as its own
>   section says.
> - **L2 (Kickstart 1.3 acquisition):** RESOLVED 2026-09-10 ("ho la
>   rom"). The ROM is read in place at
>   `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom` and
>   never copied into the repository or into a built image. The rules are
>   in `HISTORICAL_BOOT_MILESTONE_STATE.md`.
> - **L1 (the license):** carried as **L1-d** and **DEFERRED by
>   Francesco on 2026-09-10** ("posticipiamo L1-d sino a quando non sarà
>   necessario"). It is raised, and work stops, the first time any
>   artefact containing ROM bytes is about to leave his machine, or on a
>   distribution decision (the state file's §3).

**These are Francesco's to make.** This document prepares each so that
deciding is a short act rather than a research project. It decides
none of them.

**What was read.** `releases/R0398_ADR0020_Review_Conditions/` in full,
including the blind review and its nine conditions; ADR-0020 and
R0394's rationale; `README.md`'s `## License`;
`tests/mcl68/PROVENANCE.md`; Manifest §1.9.1, §6.3, §15.2, §15.4,
§22.1, §22.2, §30.7, §31.4, §34.7, §36.9 at the named sections;
`CLAUDE.md` and the active state file as orientation.

`git diff` on `src/`, `include/`, `tests/`: **empty**.

**On stopping.** This prompt instructs a stop against the standing
autonomy grant, justified on §6.3 and the Preface. **I agree with that
reading and record why**: the grant exists so engineering work is not
interrupted, and none of the three below is engineering work. A2 is
architectural authority, which §6.3 reserves explicitly; L1 and L2 are
legal, and §1.9.1's boundary is not delegable. A session that stops
when it need not have is a smaller failure than one that decides what
was not its to decide.

---

## A2 — ADR-0020 — **ALREADY DECIDED**

**The prompt's state description is out of date, and this is the first
finding.**

ADR-0020 reads, in its own Status field:

> **Accepted — RATIFIED by Francesco in writing, 2026-08-26.** Ratified
> after the independent Gate 2 pass returned PASS WITH CONDITIONS,
> after all nine conditions were applied (R0398), and after he chose
> the stricter of the two available repairs for condition 1 — *"togli
> name e ratifica"* — which removed the exception rather than
> documenting it (R0399).

**Nothing is pending.** Two further points the prompt raises are also
overtaken:

- **"The one thing R0398 could not do: a second independent review."**
  It was done. Francesco requested it explicitly, which lifted the
  constraint, and it ran **blind** — the reviewer opened R0394's
  self-review only after freezing its own verdict and thirteen
  findings. Verdict: **PASS WITH CONDITIONS**, all conditions applied
  before ratification.
- **The order was right in the end.** R0398 recorded the process
  deviation (Gate 2 after Gate 5, with R0395 already dependent) and
  changed the rule; R0400 relocated it into
  `CONCURRENT_RELEASE_PROTOCOL.md`; and **R0402 was the first release
  to run its Gate 2 before the freeze**, where it caught a blocking
  error of fact.

### The §15.2 tension the prompt asks about — real, and already named

Read both texts rather than taking the prompt's word.

**Manifest §15.2** does list *memory configuration* among a machine
profile's seven elements. **ADR-0020 Decision 2** excludes it. That is
a genuine tension and it would be wrong to smooth it.

**But it is not unaddressed.** R0398's condition 8 required ADR-0020 to
engage §15.2's enumeration explicitly, and it now does, element by
element: memory configuration is **deferred on a stated trigger** — the
release that gives the memory system a runtime geometry interface — and
five of the remaining six are invariant by construction inside Roadmap
§12's scope. The profile carries the one element that can vary.

The reason for the exclusion is a fact about the code, not a
preference: `am_memory_init` takes no configuration and storage is
statically sized, so a geometry field could **describe but never
control** — a second source of truth that could disagree with the array
that actually exists.

### One correction to the prompt's framing

It says ratification commits the project to profiles being
*"compile-time rather than runtime."* **That is not accurate.** The
profile *objects* are compile-time constants; **selection is at run
time** — `am_machine_init_with_profile` takes a profile as an argument,
which is exactly the capability R0394 added and R0395 immediately used
to compose an NTSC machine.

The commitment that *is* real is different: a profile is a **read-only
descriptor of a machine that existed**, not a settings object, and
there is no API for assembling a machine that never shipped.

**Status: closed.** Recorded here because a campaign ledger that showed
A2 as pending would be wrong.

---

## L1 — The license

**I am not a lawyer and neither is this project. What follows is how
these license families are commonly understood, not legal advice.** For
anything with real stakes, professional advice is the right route.

### Why it is due, in one paragraph

A public repository with no license is, by default, **all rights
reserved**: nobody may legally copy, modify or redistribute it. Set
that against two of the project's own stated aims — Manifest §36.9
(Aminds must remain understandable beyond its original contributors)
and Roadmap §12 (portability to other ARM64 boards, achieved by others
writing new HAL implementations). **Neither is legally possible today.**

Not urgent in the sense of blocking work. It is the kind of decision
that **ages badly**: every additional contributor and every republished
artifact makes a later relicensing harder, because each one's
permission may be needed.

### The families, framed by what each does to those two aims

| family | someone ships a closed derivative on their own board | a port back to the project | patent grant |
|---|---|---|---|
| **Permissive** — MIT, BSD-2/3 | **yes**, and need not publish changes | voluntary | none (MIT/BSD) |
| **Apache-2.0** — permissive | **yes** | voluntary | **explicit grant + retaliation clause** |
| **Weak copyleft** — MPL-2.0 | yes, if their own new files stay separate | **modified Aminds files must be shared**, per-file | explicit grant |
| **Weak copyleft** — LGPL | yes, if linked and relinkable | modified library must be shared | via GPL terms |
| **Strong copyleft** — GPL-3.0 | **no** — the whole derivative must be GPL | **required** | explicit grant |

Framed against the aims: **all five satisfy §36.9.** They differ
entirely on Roadmap §12 — whether a new HAL implementation for another
board must come back.

### The questions his answer turns on

Each answerable in a sentence:

1. **May someone ship a closed-source Aminds derivative on their own
   board?** Yes → permissive or Apache. No → GPL. "Only if they share
   what they changed of *Aminds*" → MPL.
2. **Must a port back to the project be shareable?** If a HAL for a new
   board *must* be publishable, that is copyleft. If it would merely be
   welcome, permissive.
3. **Does patent language matter?** If yes, Apache-2.0 or MPL-2.0 over
   MIT/BSD. For a hardware-modelling project this is a real question,
   not a formality.
4. **Does the preservation aim argue for copyleft?** A preservation
   project may want its reconstruction to stay open in every
   descendant. That is a values question, not a technical one, and it
   is his.

### The Amiga IP boundary is unchanged by any choice

**Stated plainly so the two questions are never confused.** Manifest
§1.9.1's boundary is about **distributing copyrighted Amiga system
software**. Aminds' own source code is a separate work with separate
authorship. **No license choice for Aminds' code touches that
boundary**, and no license choice would permit distributing a Kickstart
ROM.

### A mechanical follow-up

Files carry **no license headers today**. Whatever is chosen implies a
follow-up release adding them, plus a `LICENSE` file and a `README`
change. Small, mechanical, and worth naming so it is not a surprise.

**Nothing is decided here.**

---

## L2 — Kickstart 1.3 acquisition for validation

**Again: not legal advice.** What follows is what the sources cited
below say. Where they conflict or are silent, that is reported as
such.

### The boundary that is NOT in question

**Aminds will never distribute copyrighted Amiga system software.**
Settled, not revisited, and unaffected by everything below. The
question is narrower: how **Francesco himself** legally obtains an
image for validation on his own machine.

### What the sources say

Two routes are described:

1. **A commercially licensed collection.** The Kickstart ROM copyright
   is held by **Cloanto**, which licenses the images and distributes
   them in **Amiga Forever**. Sources describe this as the licensed
   route, and note that Cloanto has issued takedown requests against
   sites offering the ROMs for download. **The licence is reported to
   permit use but not separate redistribution of the images** — which
   aligns exactly with this project's boundary.
2. **Dumping from hardware he owns**, using tools of the
   `TransROM`/`GrabKick` family.

**On Italian jurisdiction specifically, I found nothing.** The sources
consulted do not address Italy, and the legality of personal
back-up/dumping varies by jurisdiction. **That is reported as a gap,
not resolved** — and it is the point on which professional advice would
be worth having if the stakes matter to him.

### What the project must record — distinct from what he does

The image never enters the repository. What the repository carries is a
**provenance record**, following the shape of `tests/mcl68/PROVENANCE.md`,
which is the project's own precedent:

- **what** it is — Kickstart 1.3, version **34.5**, the ratified target;
- **where it came from** — the route, named, without instructions;
- **its SHA-256**, so a validation run can assert it is the same image;
- **its size** and the address it loads at;
- **its licence status**, stated plainly: third-party copyrighted
  material, present on the operator's machine only, **never committed**;
- a `.gitignore` entry, so committing it becomes an act requiring
  deliberate effort rather than an accident.

### How validation works without the ROM in the repository

**This is a real design question and it is worth answering now.**
`verify` must stay runnable on a clean checkout by anyone.

The discipline already exists and is proven: **R0401's oracle
disclosure**. `verify` prints, unconditionally and last, which oracles
it exercised and which it did not, without failing and without hunting
for the missing one. **ROM-dependent tests take exactly that shape**:
gated, skipped by default, and **saying so in the output**. A green run
that silently omitted the boot tests would be the misleading green run
R0387's S-5 exists to forbid.

### What Historical Boot can validate WITHOUT a ROM — more than expected

A meaningful part, and it changes that milestone's scoping:

- **The reset vector fetch.** R0357/ADR-0016 D4 already models the ROM
  **overlay**, and the existing suites exercise it with a *synthetic*
  ROM image: overlay ON after machine reset means vectors come from
  ROM; `am_memory_set_overlay(0)` makes chip RAM visible again; the
  `RESET` instruction re-asserts it. **None of that needs the real
  Kickstart** — it needs *a* ROM image, and a handful of seeded bytes
  suffice.
- **The first bus cycles** — arbitration, the CCK cost of the initial
  fetches — likewise.
- **What genuinely needs the real image** is only what depends on
  Kickstart's *contents*: Exec's initialisation, the vector table it
  installs (including the still-open question of whether it installs
  handlers for vectors 4, 10 and 11), and anything reached by executing
  its code.

**Consequence worth putting in front of him:** Historical Boot could
open and make real progress with a synthetic ROM, and the real image
becomes necessary only at the point where Kickstart's own code must
run. That is a scoping change, and it is his to accept or reject.

**Nothing is decided here.**

---

## Completion Ledger

| Item | Requested | Status | Evidence / Reason | Reopening trigger + owner |
|---|---|---|---|---|
| A2 | ADR-0020 prepared for ratification | **SUPERSEDED** | Overtaken before this prompt ran: the blind review was executed (R0398) and all nine conditions applied. Preparation was performed by R0394/R0398/R0399, not by this document | — |
| A2-d | Francesco's decision recorded | **DONE** | **Ratified in writing 2026-08-26**, recorded in ADR-0020's Status field and in the campaign state file's release ledger (R0399). He chose the stricter repair for condition 1 | — |
| L1 | License options prepared | **DONE** | This document, §L1: five families framed by their effect on §36.9 and Roadmap §12, four one-sentence questions, the IP boundary separated explicitly, the header follow-up named | — |
| L1-d | Francesco's decision recorded | **DEFERRED** | Not decided in session, and not this session's to decide (§6.3, §1.9.1) | **Francesco**; trigger: **a date or event he names** — the standing cost is that relicensing gets harder with each contributor and each republished artifact |
| L2 | ROM acquisition path prepared | **DONE** | This document, §L2: both routes with sources, the Italian-jurisdiction gap reported as a gap, the provenance record specified against `tests/mcl68/PROVENANCE.md`, the gated-test discipline specified against R0401's oracle disclosure, and the ROM-free scope of Historical Boot established | — |
| L2-d | Francesco's decision recorded | **DEFERRED** | Not decided in session | **Francesco**; trigger: **before Historical Boot opens** |

**Two DONE preparations, one DONE decision, one SUPERSEDED, two
DEFERRED.**

### Found while working, not in scope

1. **A2 was already closed** before this prompt ran. Its state
   description, and its question about a missing second review, are
   both overtaken.
2. **The prompt's "compile-time rather than runtime" framing of
   ADR-0020 is inaccurate.** Profile *selection* is at run time; only
   the profile objects are compile-time constants.
3. **Historical Boot needs less of the real ROM than assumed.** Reset
   vector fetch, overlay behaviour and the first bus cycles are already
   validated with a synthetic image. *Owner: Historical Boot's own
   Gate 0.*

**Sources for L2:**
[Cloanto — AmigaOS "Kickstart" ROM Versions](https://cloanto.com/amiga/roms/) ·
[Amiga Forever (Wikipedia)](https://en.wikipedia.org/wiki/Amiga_Forever) ·
[Commodore Amiga Kickstart ROMs FAQ — Retro32](https://www.retro32.com/amiga-resources/051120236576-commodore-amiga-kickstart-roms-faq) ·
[Amiga Forever Essentials — bytesnbits](https://bytesnbits.co.uk/amiga-forever-essentials-kickstart-roms/)
