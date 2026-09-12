import subprocess, sys, os, shutil
W, M = sys.argv[1], sys.argv[2]
src = open(f"{W}/src/hal/rpi4/am_pwm_dma_rpi4.c").read()
muts = [
 ("M1 free rule: seq < seq_e -> seq <= seq_e (reuse the slot being played)",
  "if (!(ch->seq[k] == 0u || ch->seq[k] < e.seq_e)) {", "if (!(ch->seq[k] == 0u || ch->seq[k] <= e.seq_e)) {"),
 ("M2 publish barrier removed (link may precede the publish's visibility)",
  "    pt->clean(pt->ctx, hk, (uint32_t)sizeof(*hk));\n    pt->barrier(pt->ctx);", "    pt->clean(pt->ctx, hk, (uint32_t)sizeof(*hk));"),
 ("M3 H_tail not linked (only C_tail)",
  "        ct->nextconbk = link;\n        hold_tail->nextconbk = link;", "        ct->nextconbk = link;"),
 ("M4 C_tail not linked (only H_tail)",
  "        ct->nextconbk = link;\n        hold_tail->nextconbk = link;", "        hold_tail->nextconbk = link;"),
 ("M5 the segment data not cleaned before linking",
  "    pt->clean(pt->ctx, words, ch->spairs * 8u);\n", ""),
 ("M6 h_k filled with the segment's FIRST pair (R1)",
  "    fill_hold(h, words[last], words[last + 1u]);", "    fill_hold(h, words[0], words[1]);"),
 ("M7 watchdog rule 1 at one lap instead of three (re-anchored on ADR-0056 A1's rule)",
  "} else if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {", "} else if (ch->linked[hi] && now - ch->t_seen[hi] > 1u * ch->lap_ticks) {"),
 ("R0 A1 undone: rule 1 timed from the link's dsb (the ratified origin; must fail the zero-trip assertion)",
  "} else if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {", "} else if (ch->linked[hi] && now - ch->t_link[hi] > 3u * ch->lap_ticks) {"),
 ("Ma A1: t_seen = the caller's now, read BEFORE the position read",
  "            ch->t_seen[hi] = pt->now(pt->ctx);    /* after the position read */", "            ch->t_seen[hi] = now;"),
 ("Mb A1: seen not reset at the link (a stale origin across generations)",
  "    ch->seen[th] = 0;          /* A1 P3: reset exactly where linked rises */\n", ""),
 ("Mc A1: the sighting call judges too (the F4 underflow)",
  "        } else if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {", "        }\n        if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {"),
 ("Md A1: threshold at two laps (the margin removed)",
  "} else if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {", "} else if (ch->linked[hi] && now - ch->t_seen[hi] > 2u * ch->lap_ticks) {"),
 ("Me A1: threshold at 400 laps (detection effectively removed)",
  "} else if (ch->linked[hi] && now - ch->t_seen[hi] > 3u * ch->lap_ticks) {", "} else if (ch->linked[hi] && now - ch->t_seen[hi] > 400u * ch->lap_ticks) {"),
 ("M8 watchdog rule 2 removed",
  "            if (now - ch->r2_since > 2u * ch->ms_ticks) {", "            if (0) {"),
 ("M9 rule 2 applied in holds as well (N-2 undone)",
  "        ch->r2_valid = 0;\n        if (ch->linked[hi]", "        if (ch->r2_valid && conblk == ch->r2_conblk && now - ch->r2_since > 2u * ch->ms_ticks) { chain_fail(ch, AM_PWM_DMA_REASON_STALL_SEGMENT, 0u); return; }\n        if (!ch->r2_valid || conblk != ch->r2_conblk) { ch->r2_valid = 1; ch->r2_conblk = conblk; ch->r2_since = now; }\n        if (ch->linked[hi]"),
 ("M10 prefill gate removed (link before TARGET_FILL)",
  "    if (first_link && !src->prefill_ready(src->ctx)) {", "    if (0) {"),
 ("M11 CS.ERROR ignored",
  "    if ((cs & AM_PWM_DMA_CS_ERROR) != 0u) {", "    if (0) {"),
 ("M12 unknown CONBLK_AD ignored",
  "    if (e.kind == POS_UNKNOWN) {\n        chain_fail(ch, AM_PWM_DMA_REASON_UNKNOWN_CB, conblk);", "    if (0) {\n        chain_fail(ch, AM_PWM_DMA_REASON_UNKNOWN_CB, conblk);"),
 ("M13 re-fetch self-test never fails",
  "            if (t - t_l > 3u * ch->lap_ticks) {", "            if (0) {"),
 ("M14 pacing self-test counts the reset value 0 (the judgement call undone)",
  "    first = 0u;\n    for (;;) {", "    first = 0xFFFFFFFFu;\n    for (;;) {"),
 ("M14b (with M14) the zero guard dropped",
  "        if (v != 0u) {\n            if (first == 0u) {", "        if (1) {\n            if (first == 0u) {"),
 ("M15 re-arm does not stop a live engine first",
  "    am_pwm_dma_chain_stop(ch);\n\n    /*\n     * Re-init step 3", "\n    /*\n     * Re-init step 3"),
 ("M16 fallback does not quiesce the engine",
  "        ch->port->quiesce(ch->port->ctx);\n    }\n    ch->state = AM_PWM_DMA_FAILED;", "    }\n    ch->state = AM_PWM_DMA_FAILED;"),
 ("M17 a fallback is not sticky",
  "    if (ch->state == AM_PWM_DMA_FAILED) {\n        return -1;   /* D7: a fallback is sticky", "    if (0) {\n        return -1;   /* D7: a fallback is sticky"),
 ("M18 D6 read without the retry (one triple)",
  "        if (a == b) {\n            break;\n        }", "        break;"),
 ("M19 D6 read counts the remainder in a hold too",
  "    if (e.kind == POS_SEG && a == b) {", "    if (a == b) {"),
 ("M20 queue capped at N instead of N-1",
  "    while (queued < ch->nseg - 1u) {", "    while (queued < ch->nseg) {"),
 ("M21 the time read after the position in the re-fetch self-test (the Gate 3 bug)",
  "            uint64_t t = pt->now(pt->ctx);\n            uint32_t c = pt->conblk_ad(pt->ctx);", "            uint32_t c = pt->conblk_ad(pt->ctx);\n            uint64_t t = pt->now(pt->ctx);"),
]
killed = 0
muts.append(("M1+M20 free rule <= with the N-1 bound relaxed to N (the free rule load-bearing)",
  [("if (!(ch->seq[k] == 0u || ch->seq[k] < e.seq_e)) {", "if (!(ch->seq[k] == 0u || ch->seq[k] <= e.seq_e)) {"),
   ("    while (queued < ch->nseg - 1u) {", "    while (queued < ch->nseg) {")], None))
muts.append(("M14+M14b pacing counts 0: first sentinel and no zero guard",
  [("    first = 0u;\n    for (;;) {", "    first = 0xFFFFFFFFu;\n    for (;;) {"),
   ("        if (v != 0u) {\n            if (first == 0u) {", "        if (1) {\n            if (first == 0xFFFFFFFFu) {")], None))
muts.append(("M20-only control: N bound relaxed, free rule intact (should be safe; only T2's count sees it)",
  [("    while (queued < ch->nseg - 1u) {", "    while (queued < ch->nseg) {")], None))
for name, old, new in muts:
    d = f"{M}/m"; shutil.rmtree(d, ignore_errors=True); os.makedirs(f"{d}/src/hal/rpi4")
    pairs = old if isinstance(old, list) else [(old, new)]
    ms = src; bad = False
    for o, n in pairs:
        if ms.count(o) != 1:
            print(f"  [ERROR] {name}: anchor found {ms.count(o)}x"); bad = True; break
        ms = ms.replace(o, n)
    if bad: continue
    open(f"{d}/src/hal/rpi4/am_pwm_dma_rpi4.c","w").write(ms)
    shutil.copy(f"{W}/src/hal/rpi4/am_pwm_dma_rpi4.h", f"{d}/src/hal/rpi4/")
    r = subprocess.run(["gcc","-std=c17","-O2","-w","-I",f"{d}/src/hal/rpi4","-I",f"{W}/include","-o",f"{d}/t",
                        f"{W}/releases/R0454_Audio_DMA_Delivery/tests/host/test_pwm_dma_chain.c"],capture_output=True,text=True)
    if r.returncode != 0:
        print(f"  [BUILD?] {name}: {r.stderr[:200]}"); continue
    try:
        p = subprocess.run(["timeout","120",f"{d}/t"],capture_output=True,text=True)
        rc = p.returncode; out = p.stdout
    except Exception as e:
        rc = -1; out = str(e)
    first = next((l.strip() for l in out.splitlines() if "[FAIL]" in l or "VIOLATION" in l), "(timeout)" if rc == 124 else "")
    k = rc != 0
    killed += k
    print(f"  {'KILLED  ' if k else 'SURVIVED'} {name}\n           first: {first[:150]}")
print(f"  {killed}/{len(muts)} killed")
