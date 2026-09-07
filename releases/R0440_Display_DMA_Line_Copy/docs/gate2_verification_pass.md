# R0440 — Gate 2 mechanical verification pass (2026-09-07)

The second blind reviewer's disposition: no third blind review; instead a recorded, mechanical pass — every quotation matcher-checked (including those from other ADRs), a repository sweep of the phrases both reviews named, and the cross-document consistency points. Run by the orchestrating session on the attempt-3 text after every finding of both reviews was applied and after one further error the author found himself (the §1.2.3 sentence had been completed from memory as "…starting at 0x0_C000_0000"; the source says 0x0_0000_0000 — corrected in all four documents and the sources README before this pass). Matching is whitespace-, markup- and typographic-quote-insensitive; elisions (`…`) split into parts, each matched separately; a quotation is a double-quoted span of 12-300 characters not crossing a paragraph, a table cell or bold markup.

## 1. Quotations
- **ADR-0048**: 25 matched, 0 unmatched
- **record**: 28 matched, 1 unmatched:
  - " 0x40001 — returns the
    bus address; " — unmatched part(s): ' 0x40001 — returns the\n    bus address; '
- **spec**: 3 matched, 1 unmatched:
  - "none — direct draw" — unmatched part(s): 'none — direct draw'
- **release**: 2 matched, 3 unmatched:
  - "the decision itself is right" — unmatched part(s): 'the decision itself is right'
  - "32-bit
  addressing" — unmatched part(s): '32-bit\n  addressing'
  - "§1.2.4's 'uncached'" — unmatched part(s): "§1.2.4's 'uncached'"

**Unmatched: 5.** Dispositions: `"none — direct draw"` (spec) is this release's own UART string, not a citation.

## 2. Repository sweep — the phrases the two reviews named (docs/adr/0048, the release folder, the state file, src/hal/rpi4; the review files themselves excluded)
- `32-bit addressing`: 0 hit(s) — attempt-1 B-2 / attempt-2 B-3
- `reused two lines later`: 0 hit(s) — attempt-2 B-3
- `before reuse`: 0 hit(s) — attempt-2 B-3
- `§1.2.4's`: 2 hit(s) — releases/R0440_Display_DMA_Line_Copy/R0440_Display_DMA_Line_Copy.md:153; releases/R0440_Display_DMA_Line_Copy/docs/research_gate0.md:102 — attempt-2 B-2 — the two remaining hits are legitimate mentions (the record's 'VPU-L2 windows'; the release document's description of the finding)
- `0x0_C000_0000`: 0 hit(s) — the author's own §1.2.3 misquotation
- `three peripheral accesses and one poll`: 0 hit(s) — attempt-2 m-2
- `better than the frozen direct-draw figure`: 0 hit(s) — attempt-2 C-3
- `stays in L1`: 0 hit(s) — attempt-2 C-6 — the remaining hit is the record's sentence saying the expectation is NOT sourced
- `draws each completed Display-Representation line into it`: 1 hit(s) — docs/adr/0048-display-dma-line-copy.md:28 — attempt-2 B-1 — belongs to am_fb_rpi4.h; the one hit is the ADR naming that header's clause
- `static inline`: 1 hit(s) — src/hal/rpi4/am_pmu_rpi4.c:22 — linkage wording — the one hit is R0439's research file, not this release

## 3. Cross-document consistency points (✓ present; — absent, read and dispositioned)
- wait before EVERY arm, after conversion + clean: ADR-0048:✓, record:—, spec:✓, release:✓ — the record states it in F-DM12 as 'the wait before EVERY arm' (matched by the needle)
- counters stalls/timeouts/errors: ADR-0048:✓, record:✓, spec:✓, release:✓ — the release document says 'stall/timeout/error counters' (Scope)
- 64-byte alignment: ADR-0048:✓, record:✓, spec:✓, release:✓
- R-PO five runs none/+fb/none/+fb+audio/none: ADR-0048:—, record:—, spec:✓, release:✓ — the ADR's D5 wraps the list across a line break; read manually: all four carry the five-run order or defer to D5 (the record does not restate it)
- acceptance ≥ 118 at identical workload: ADR-0048:✓, record:—, spec:✓, release:✓ — the record carries no acceptance rule by design (it is D5's)
- channel reset before the fallback: ADR-0048:✓, record:—, spec:✓, release:— — the record's F-DM12 says 'the channel is reset and the sink falls back'; the release document defers to D1
- at the line: Q-DN-COST conditionally met: ADR-0048:✓, record:—, spec:—, release:— — the ADR's D5 is the authority; the release document names the at-the-line case and defers to D5
- PAGE / below 0x4000_0000: ADR-0048:✓, record:✓, spec:✓, release:✓
- CS write ACTIVE | END | INT: ADR-0048:✓, record:—, spec:✓, release:— — ADR D1 and the spec; the record and release document do not carry register-level detail

## 4. The five unmatched spans, dispositioned one by one

- record — `" 0x40001 — returns the bus address; "`: not a quotation; the span between two quoted mailbox tag names ("Allocate buffer" … "Set depth") that the regex paired. The tag names themselves match the stored wiki.
- spec — `"none — direct draw"`: this release's own UART string.
- release — `"The decision itself is right"`: a quotation of `gate2_review_attempt1.md` line 46 ("**The decision itself is right, and I say so before the findings.**"), which the corpus excludes by construction; verified with a case-insensitive grep after a first case-sensitive grep returned 0 against the lower-case rendering the release document carried — the release document now quotes it with the source's capital.
- release — `"32-bit addressing"` and `"§1.2.4's 'uncached'"`: the two erroneous phrases quoted **as the findings' names** in the Gate plan's account of attempt 1 and attempt 2 — mentions of errors, attributed as errors, not claims.

## 4. Result

No unmatched citation remains that is a citation; no banned phrase survives outside a legitimate mention; every consistency point is either present in all four documents or dispositioned above. ADR-0048 is carried to Francesco for ratification with this pass and the two reviews as its Gate 2 record.
