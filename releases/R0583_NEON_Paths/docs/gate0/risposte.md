# R0583 Gate 0: Francesco's answer (2026-12-07), word for word

The question as asked (AskUserQuestion, header "NEON"; text in `domanda.md`):
"SIMD Paths, studio NEON (R0583): oggi nessun ritardo misurato che il NEON chiuderebbe. Spooky passa la regola L (peggiore -1920 µs). Il punto più pesante di Denise sono gli sprite (circa metà, stima dal PC), non i pixel e la palette che dice la Roadmap. Come procedo?"

The options as put:
- "a: non apro il NEON (Recommended)"
- "b: prova solo sul PC sugli sprite"
- "c: prima una lettura dei core sulla scheda"
- "d: apro una release NEON": "Sugli sprite o su Paula: ADR, esame su Opus, tua ratifica, poi codice. Guadagno non stimabile oggi."

**Answer: "d: apro una release NEON"**

## What follows
- A NEON release opens, inside SIMD Paths, with no Roadmap edit. Its path follows the option text: an ADR, Gate 2 on Opus (this Gate 0's escalation decision: new architecture in the build flag and the scan), his ratification, then code.
- His words do not say which path, sprites or Paula ("Sugli sprite o su Paula"). That is asked next, before Gate 1.

## The path (asked next, the same day)
Question as asked (header "Strada"): "Release NEON (R0583): su quale strada? Sprite di Denise: circa metà del lavoro di Denise nei punti pesanti di Spooky (stima dal PC), 8 corsie NEON, ma su State of the Art e Capricorn One pesano solo il 4-6%. Paula (mix e filtro): circa l'1,5% di un core, il filtro usa solo 2 corsie (sinistra e destra)."
Options:
- "a: gli sprite di Denise (Recommended)"
- "b: Paula"
- "c: tutte e due": "Una release sola: più lavoro e più esame, una ratifica sola."

**Answer: "c: tutte e due"**

So one NEON release covers both Denise's sprite phase and Paula's mix and filter: one ADR set, one Gate 2 on Opus, one ratification. Planar-to-pixel and the palette (the per-word restructure) are not in it.
