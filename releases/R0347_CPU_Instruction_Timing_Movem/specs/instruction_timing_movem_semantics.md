# R0347 — Technical Specification: Table 8-10 MOVEM Timing Data

Release: R0347_CPU_Instruction_Timing_Movem
Authority: ADR-0014 (Accepted, R0326) — Decision 1, Decision 4's
`12+4n`, Decision 5's Class P, and **Sec 8.3's quarantine**, which this
Release discharges by the route that section itself permits.

## 1. Objective

Attach Table 8-10's 28 MOVEM rows, closing the table, and settle the
two cells R0326 quarantined.

## 2. Exact scope and the direction axis

| Direction | Handler shape | Legal modes | Rows |
|---|---|---|---|
| Memory→Register | `_er_` | `ai`, `pi`, `di`, `ix`, `aw`, `al`, `pcdi`, `pcix` | 16 |
| Register→Memory | `_re_` | `ai`, `pd`, `di`, `ix`, `aw`, `al` | 12 |

M→R has no `−(An)`; R→M has neither `(An)+` nor PC-relative. This
matches Table 8-10's own "—" pattern exactly, and was confirmed against
the dispatch table before any constant was written. PC-relative is
legal only for the direction that reads memory — the same structural
reason BTST alone carries PC-relative modes in Table 8-8.

## 3. The formulas

```
M→R Word:  n_base+4n   ( r_base + 1n / 0 )
M→R Long:  n_base+8n   ( r_base + 2n / 0 )
R→M Word:  n_base+4n   ( r_base      / 1n )
R→M Long:  n_base+8n   ( r_base      / 2n )
```

with `n_base`/`r_base` per addressing mode. This is the first form in
the campaign where **all three** of `n`, `r` and `w` scale with the
count — R0343's shifts computed only `n`. A plain
`am_cpu_timing_cell_t` cannot hold that, so one file-local struct
carries six coefficients:

```c
typedef struct am_cpu_movem_timing {
    uint16_t n_base, n_per;
    uint16_t r_base, r_per;
    uint16_t w_base, w_per;
} am_cpu_movem_timing_t;
```

ADR-0014 Decision 4 provides for the shape and names MOVEM's own
formula: *"count- and mask-dependent forms use the documented formulas
(`6+2n`, **`12+4n`** … with `n` supplied by the handler, which alone
knows it)"*. No header change, no new type in the public API, no new
CPU state.

`movem_register_count` counts the mask word bit by bit — the same
iteration the transfer helpers perform — so the published count and the
real transfer cannot disagree.

## 4. The two numbered conventions

R0326 Sec 8.3 forbade attaching these until the page image confirmed
them "or — if the image is unobtainable — until the batch registers a
numbered convention with the proposed value".

**The page image could not be obtained by the orchestrating session.**
Stated plainly: no page-image confirmation was performed. The
convention route was taken.

| Entry | Cell | Printed | Registered value |
|---|---|---|---|
| **X-C3** | MOVEM.L M→R, `(An)+` | 12+8n(3+n/0) | `12+8n(3+2n/0)` |
| **X-C4** | MOVEM.W M→R, `(d16,PC)` | 16+4n(4n/0) | `16+4n(4+n/0)` |

Both publish `kind == CONVENTION`, not `EXACT`.

### 4.1 Corroboration by measurement

The values were not adopted on trust. At n = 8, measured against the
real bus:

| Form | Real reads | Under printed value | Under registered value |
|---|---|---|---|
| MOVEM.L M→R `(An)+` | 18 | 11 → real **exceeds** documented by 7 | 19 → −1 |
| MOVEM.W M→R `(d16,PC)` | 11 | 32 → documented exceeds real by 21 | 12 → −1 |

Every other memory-to-register form shows exactly −1 (Sec 5). The
registered values put these two on that same footing; the printed ones
would make them the only cells in the campaign where the relationship
differs in kind — and for `(An)+` would have the model performing
*more* bus cycles than documented, a direction no prefetch
simplification can produce.

At n = 1 the two readings coincide for `(d16,PC)`, which is exactly why
every form is asserted at n = 1, 8 **and** 16.

## 5. S-3 and X-P12

All four transfer helpers perform exactly one access per set bit and
nothing else. Consequently:

- **R→M matches** documented `r`/`w` exactly, every mode, size, count.
- **Every M→R form is one read short.** The MC68000's MOVEM M→R reads
  one word beyond the last register transferred; this model does not.

That is a **hardware behaviour of the transfer loop, not instruction
prefetch**. Reusing `expect_recorded_difference` would have printed
"the fetch-ahead S-1 does not model" and named the wrong cause — the
trap R0340 avoided for TAS. Registered instead as:

- **S-3** (disclosed simplification): MOVEM M→R's extra-word read is
  not modelled.
- **X-P12** (exception-list entry): 16 forms, uniform −1 read, writes
  identical, with its own helper
  `expect_movem_extra_read_difference` naming the real cause.

## 6. Publication placement

Each handler has exactly one `cpu->pc +=`, reached only after the
transfer has succeeded and any Address-Error trap has returned earlier.
The publish call goes immediately after it — success path only. A
trapped transfer's cost is the exception entry's, published centrally
(X-C2/X-P5).

## 7. Error contract

Unchanged from ADR-0014.

## 8. Out of scope (disclosed)

Every item in the Release Document's Section 5 Excluded list.
