# R0387 — Documentation

## No new ADR

`am_cpu_raise_exception` (ADR-0009) is reused unchanged; ADR-0007's
dispatch is unchanged in mechanism; ADR-0014's central entry-cost
publication gains two vectors in the table it already owns. Two rows
and two cells.

## The open Gate 0 item

**Whether Kickstart 1.3 installs handlers for vectors 10 and 11 is not
answered.** It is recorded as open, with what would close it (the RKM
Exec material, or a real 1.3 boot in the Historical Boot milestone) and
why it blocks nothing (the CPU's behaviour is identical either way).

It is worth being explicit about why it stayed open: a plausible answer
was easy to state from recollection, and §6.4 forbids exactly that.

## A note for whoever resumes

This campaign has run from R0359 to R0387 without a milestone state
file — `MEMORY_SYSTEM_MILESTONE_STATE.md` is current only to R0358.
Creating a campaign state document is a repository-structure decision
and therefore Francesco's (§6.3), so it is **proposed here, not
done**.
