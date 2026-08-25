# R0394 — Documentation

## ADR-0020 — Accepted subject to ratification

`docs/adr/0020-machine-profiles.md`. Six decisions, four alternatives
rejected with reasons, and its own disclosed review gap.

## The review gap, stated plainly

Francesco requires an **independent** second pass for new-architecture
ADRs. This session cannot spawn review subagents, so that pass was not
run. `adr0020_self_review.md` is a structured self-review, labelled as
not independent, and it ends with the four things an independent
reviewer should attack — including the one it could not judge itself
(profile lifetime versus machine lifetime).

## What ratification would commit to

- A profile is a read-only descriptor, not a settings object.
- A profile carries only what it controls — so memory geometry stays
  out until the memory system takes geometry at run time.
- `am_machine_init` continues to mean "the reference machine", PAL.
- `AM_MACHINE_VIDEO_STANDARD` is gone rather than aliased.

If nothing is done, the code works and the ADR simply stays pending, as
ADR-0015/0016/0017/0018 each did before their ratification.
