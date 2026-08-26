# Specification — Machine Profiles (amended)

**Supersedes R0394's `specs/machine_profile_semantics.md` S-2.** R0394
is frozen and Manifest §11.2 forbids editing it, so the amendment lives
here and the frozen text stands as history.

## S-2 (amended) — A profile carries exactly what it controls, plus one identity field

A field that describes without controlling is a second source of truth.
Memory geometry is compile-time by construction, so it is **not** a
profile field until the memory system takes geometry at run time.

**The one exception, closed at one field by construction:** `name`,
which answers Manifest §15.3's *"What real computer configuration did
this represent?"* That question has exactly one answer, so the carve-out
admits exactly one field. Any second non-controlling field has no such
warrant and the rule refuses it.

### Why this had to be amended

As R0394 wrote it, S-2 read *"a profile carries exactly what it
controls"* — and the profile shipped with `name`, which controls
nothing and is read by nothing. **The rule was broken by the struct that
states it, on the day it was written.** Under §11.1 the approved
specification outranks the implementation, so the code was out of
conformance with its own spec until this amendment.

Found by ADR-0020's independent Gate 2 review, finding F-1.

### The repair deliberately NOT made

Softening the rule to *"what it controls **or usefully describes**"*.
That widens instead of sharpening, and would have turned `name` from a
named exception into a precedent — which is exactly how a profile
becomes the "arbitrary collection of independent features" §15.2
forbids. Kickstart selection, memory geometry and chipset generation
will each arrive with a reasonable individual argument; the rule is what
makes each of them prove it controls something.

## S-9 — The profile must outlive the machine

Nothing is copied and nothing is allocated. The machine stores the
pointer and dereferences it whenever a component asks what machine this
is — the same contract `am_bus_trace_attach` states for its own
caller-owned storage.

The review demonstrated the hazard rather than speculating: a machine
composed from an automatic-storage profile and outliving it produces a
stack-use-after-scope under ASan (finding F-2). It is unreachable for
every current caller — both shipped profiles are static and the HAL uses
`static am_machine_t g_machine;` — and it grows when Agnus begins
dereferencing `machine->profile`.

## S-10 — Normative: a number in a comment must be asserted, not written

`am_machine_t`'s size appears in two HAL comments, one of which carries
ADR-0016 C10's rule about never placing a machine on the 16 KiB stack.
R0394 changed the size by sixteen bytes and both comments went on
stating the old figure — **a safety-relevant number that nothing
checked** (finding F-3).

A figure that a reader may act on is now `_Static_assert`-ed at one of
the sites that states it. The build fails the next time the struct
changes, which is the only way a number in a comment stays true.

## S-11 — Normative: a "no HAL change" claim must be checked against documentation, not only code

R0394's `target/NOT_APPLICABLE.md` said "No HAL change" — true of code
and false of documentation, since two HAL comments became wrong in the
same release. **The claim covers whatever is in `src/hal/`, comments
included.**
