#!/usr/bin/env bash
#
# check_r0555_structure.sh - R0555 T-PUB and the structural pins (specs/denise_behind_by_the_queue.md section 2; ADR-0085 D2.2, D4.3, D4.5,
# D4.7, D7.1, D8.2, RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a").
#   S1 (T-PUB, D7.1) ks_boundary (main.c) calls am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub) under if (g_fc_active), inside
#      #ifdef AM_CORES_FLIP_CUT; under the cut the publication's clean is fb_clean_lines_nohook (am_fb_rpi4.c), not the hooked one;
#      [AMENDED BY NAME, R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; releases/R0582_Clean_Core2/
#      specs/clean_core2.md CC-15.12 row 1): the publication cleans nothing now (the flip worker on core 2 cleans it); S1's second clause reads "the
#      publication contains no clean call (no fb_clean_lines*)", its first clause unchanged]
#   S2 (D2.2) am_bus_clx_read_sync is called once in src/, by am_memory.c's custom_read_word, under the CLXDAT select, before the line that
#      calls am_chipset_custom_read_effect; machine_merge exists nowhere;
#   S3 (D4.3) in am_machine_step the push am_bus_present_mark(&machine->bus); is the statement immediately before the step's
#      am_bus_present(&machine->bus); and am_bus_present_mark's body calls no drain;
#   S4 (D4.5) am_bus_pres_entry( is called once each from am_machine_step, am_machine_line_advance, machine_reset, am_bus_display_attach,
#      am_bus_display_detach and bus_audio_change, and from nowhere else;
#   S5 (D3) no cores_spin(..., AM_CORES_W_WRAP, ...) call remains;
#   S6 (D8.2) src/hal/rpi4/CMakeLists.txt refuses AMINDS_CORES_K_ALLP without AMINDS_CORES_K, and defines AM_CORES_K_ALLP only inside the
#      AMINDS_CORES_K block; board_cores_k_class returns 1 under it.
# Then every rule's mutant is planted in a scratch copy and must fail it.
# Usage: bash check_r0555_structure.sh [repo-root]
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
check() {   # <root> -> prints the rules, exit 0 iff all hold
python3 -I - "$1" <<'PY'
import re, sys, os
R = sys.argv[1]
def read(p): return open(os.path.join(R, p)).read()
def body(src, name):
    m = re.search(r"\n[a-z][^\n;]*\b%s\s*\([^;{]*\)\s*\{" % re.escape(name), src)
    if not m: return None
    i = m.end(); d = 1
    while d and i < len(src):
        d += {"{": 1, "}": -1}.get(src[i], 0); i += 1
    return src[m.end():i - 1]
ok = True
def rule(n, good, msg):
    global ok
    print("  [%s] %s %s" % ("PASS" if good else "FAIL", n, msg)); ok = ok and good
mn = read("src/hal/rpi4/main.c"); fb = read("src/hal/rpi4/am_fb_rpi4.c")
kb = body(mn, "ks_boundary") or ""
m = re.search(r"#ifdef AM_CORES_FLIP_CUT\s*(?:/\*.*?\*/\s*)?if \(g_fc_active\) \{\s*am_fb_rpi4_fc_publish_closing\(&g_fb, &g_flip_shared\.pub\);\s*\}\s*#endif", kb, re.S)
pc = body(fb, "am_fb_rpi4_fc_publish_closing") or ""
# R0582 (A-4.D1, CC-15.12 row 1): the second clause, amended by name - the publication (comments stripped) calls no fb_clean_lines* clean
rule("S1", bool(m) and bool(pc) and not re.search(r"\bfb_clean_lines\w*\s*\(", re.sub(r"/\*.*?\*/", "", pc, flags=re.S)),
     "ks_boundary publishes the closing buffers under g_fc_active (AM_CORES_FLIP_CUT); the publication contains no clean call (no fb_clean_lines*: R0582, A-4.D1)")
srcs = []
for d in ("src/machine", "src/hal/rpi4", "include/aminds"):
    for f in sorted(os.listdir(os.path.join(R, d))):
        if f.endswith((".c", ".h")): srcs.append(os.path.join(d, f))
calls = [(p, len(re.findall(r"\bam_bus_clx_read_sync\s*\(\s*memory", read(p)))) for p in srcs]
calls = [c for c in calls if c[1]]
mem = read("src/machine/am_memory.c"); crw = body(mem, "custom_read_word") or ""
mm = re.search(r"if \(reg == \(uint8_t\)AM_CHIPSET_CUSTOM_CLXDAT && memory->bus != NULL\) \{\s*am_bus_clx_read_sync\(memory->bus\);\s*\}\s*\(void\)am_chipset_custom_read_effect\(", crw)
nomerge = all("machine_merge(" not in read(p) for p in srcs)
rule("S2", calls == [("src/machine/am_memory.c", 1)] and bool(mm) and nomerge,
     "the read's sync: one call, custom_read_word, under the CLXDAT select, immediately before the read effect; no machine_merge")
ma = read("src/machine/am_machine.c"); st = body(ma, "am_machine_step") or ""
s3a = re.search(r"am_bus_present_mark\(&machine->bus\);[^;]*?\*/\s*#endif\s*am_bus_present\(&machine->bus\);\s*return AM_OK;\s*$", st, re.S)
bu = read("src/machine/am_bus.c"); pm = body(bu, "am_bus_present_mark") or "x am_bus_present("
rule("S3", bool(s3a) and not re.search(r"\bam_bus_present\s*\(", pm), "the push immediately before the step's drain; the push calls no drain")
want = {"src/machine/am_machine.c:am_machine_step", "src/machine/am_machine.c:am_machine_line_advance", "src/machine/am_machine.c:machine_reset",
        "src/machine/am_bus.c:am_bus_display_attach", "src/machine/am_bus.c:am_bus_display_detach", "src/machine/am_bus.c:bus_audio_change"}
got = {}
for p in ("src/machine/am_machine.c", "src/machine/am_bus.c"):
    s = read(p)
    for fn in re.findall(r"\n[a-z][^\n;]*\b(\w+)\s*\([^;{]*\)\s*\{", s):
        b = body(s, fn) or ""
        n = len(re.findall(r"\bam_bus_pres_entry\s*\(", b))
        if n: got["%s:%s" % (p, fn)] = n
others = [p for p in srcs if p not in ("src/machine/am_machine.c", "src/machine/am_bus.c", "include/aminds/am_bus.h") and "am_bus_pres_entry(" in read(p)]
rule("S4", got == {k: 1 for k in want} and not others, "am_bus_pres_entry's callers are the seven entry points (%s)" % ", ".join(sorted(k.split(":")[1] for k in got)))
rule("S5", not re.search(r"cores_spin\s*\([^;]*AM_CORES_W_WRAP", bu), "no wrap wait remains (D3)")
cm = read("src/hal/rpi4/CMakeLists.txt"); bc = read("src/hal/rpi4/board_cores.c")
s6 = re.search(r"if\(AMINDS_CORES_K_ALLP AND NOT AMINDS_CORES_K\)[^\n]*\n\s*message\(FATAL_ERROR", cm) and \
     re.search(r"if\(AMINDS_CORES_K\)\s*\n(?:[^\n]*\n){1,4}?\s*add_compile_definitions\(AM_CORES_SWITCH=1\)\s*\n\s*if\(AMINDS_CORES_K_ALLP\)\s*\n\s*add_compile_definitions\(AM_CORES_K_ALLP=1\)", cm) and \
     re.search(r"#ifdef AM_CORES_K_ALLP(?:.|\n)*?return 1;\n#else", body(bc, "board_cores_k_class") or "")
rule("S6", bool(s6), "AMINDS_CORES_K_ALLP: refused without AMINDS_CORES_K; AM_CORES_K_ALLP defined in the K block only; every interval P")
sys.exit(0 if ok else 1)
PY
}
echo "=== R0555 check_r0555_structure.sh (${ROOT}) ==="
check "${ROOT}"; RC=$?
X="$(mktemp -d "${TMPDIR:-/tmp}/r0555_struct.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
plant() {   # <rule> <file> <python old> <python new>
    rm -rf "${X}/t"; mkdir -p "${X}/t"
    ( cd "${ROOT}" && tar -c src include ) | tar -x -C "${X}/t"
    python3 -I -c 'import sys; p=sys.argv[1]; s=open(p).read(); o=sys.argv[2]; assert o in s, "plant text missing"; open(p,"w").write(s.replace(o, sys.argv[3], 1))' "${X}/t/$2" "$3" "$4" || { echo "  [FAIL] mutant $1: cannot plant"; RC=1; return; }
    if check "${X}/t" > "${X}/out" 2>&1; then echo "  [FAIL] mutant $1 survived"; RC=1; else echo "  [PASS] mutant $1 fails the check ($(grep -c '\[FAIL\]' "${X}/out") rule(s))"; fi
}
plant S1-M17 src/hal/rpi4/main.c "        am_fb_rpi4_fc_publish_closing(&g_fb, &g_flip_shared.pub);
    }
#endif
    (void)am_input_port_boundary" "    }
#endif
    (void)am_input_port_boundary"
plant S2-M6 src/machine/am_memory.c "            am_bus_clx_read_sync(memory->bus);" "            (void)0;"
plant S3-M5 src/machine/am_machine.c "    am_bus_present_mark(&machine->bus);   /* R0555" "    /* moved */   /* R0555"
plant S3-M11b src/machine/am_bus.c "    log->mk_last = close;
    log->mk_w++;" "    log->mk_last = close;
    log->mk_w++;
    am_bus_present(bus);"
plant S4-M2 src/machine/am_machine.c "    am_bus_pres_entry(&machine->bus);   /* R0555 (ADR-0085 D4.5, D4.6 (b))" "    /* M2 */   /* R0555 (ADR-0085 D4.5, D4.6 (b))"
plant S6 src/hal/rpi4/board_cores.c "    (void)k_class_table;
    return 1;" "    (void)k_class_table;
    return 0;"
exit ${RC}
