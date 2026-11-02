#!/usr/bin/env bash
# R0551 Gate 1 - every passage docs/adr_0037_a1.md, specs/scroll_delayed_load.md, docs/gate1_photographs.md and docs/domande_ratifica.md quote from the
# AHRM corpus, ADR-0037, the research findings, the Manifest, R0549's amendment, the vAmigaTS test sources, the two emulators' sources, the Denise
# datasheet's PDF or this release's own evidence must be CONTAINED in the file it names (R0460's rule, restated in R0535's, R0543's, R0544's and R0546's
# verify_quotes.sh: "A quotation that does not grep is not a citation."). Matching is on FLATTENED text (newlines, tabs and runs of blanks -> one space;
# markdown emphasis marks and backticks removed on both sides; backslashes before parentheses removed from the PDF text).
#
# GIT FACTS ARE PINNED: repository files are read with `git show <commit>:<path>`, never from the working tree:
#   PIN = da528858  main as R0551's Gate 0 and Gate 1 named it
# This release's own files (the Release Document, the evidence) are read from the working tree.
# FILES OUTSIDE THE REPOSITORY (the AHRM text layer, the vAmigaTS clone, the two emulators' working copy, the datasheet PDF) are read in place from
# the paths below (override by environment); a missing one is a FAIL, never a silent skip. Nothing here copies them into the tree.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
PIN=da528858
AHRM="${R0551_AHRM:-$HOME/ahrm_adcd21/txt}"
VATS="${R0551_VATS:-/home/francesco/aminds-build/r0551-gate0/vats/Denise/Registers/BPLCON1}"
XC="${R0551_XCHECK:-/home/francesco/aminds-build/research-capri-line/xcheck}"
PDF="${R0551_DENISE_PDF:-/home/francesco/aminds-build/r0551-gate0/pdf/denise_specs.pdf}"
REL=releases/R0551_Scroll_Delayed_Load
FAIL=0; N=0
flat_stdin() { tr '\n\t' '  ' | tr -d '*`\\' | tr -s ' '; }
q() { printf '%s' "$1" | tr -d '*`' | tr -s ' '; }
ok_or() { if "$@"; then :; else FAIL=1; fi; }
checkp() {  # checkp <repo file at PIN> <string>
    N=$((N+1))
    if ! git -C "$ROOT" cat-file -e "$PIN:$1" 2>/dev/null; then echo "  [FAIL] $PIN:$1 is missing"; FAIL=1; return; fi
    if git -C "$ROOT" show "$PIN:$1" | flat_stdin | LC_ALL=C /bin/grep -a -q -F -- "$(q "$2")"; then echo "  [PASS] $1 @$PIN: \"$2\""
    else echo "  [FAIL] $PIN:$1 does NOT contain: \"$2\""; FAIL=1; fi
}
checkx() {  # checkx <absolute file outside the repository> <string>
    N=$((N+1))
    if [ ! -f "$1" ]; then echo "  [FAIL] $1 is missing"; FAIL=1; return; fi
    if flat_stdin < "$1" | LC_ALL=C /bin/grep -a -q -F -- "$(q "$2")"; then echo "  [PASS] $(basename "$1"): \"$2\""
    else echo "  [FAIL] $1 does NOT contain: \"$2\""; FAIL=1; fi
}
checkw() {  # checkw <repo-relative file in the working tree> <string>
    checkx "$ROOT/$1" "$2"
}
pdftext() { python3 -I - "$PDF" <<'PY'
import re, sys, zlib
b = open(sys.argv[1], 'rb').read()
out = []
for m in re.finditer(rb'stream\r?\n', b):
    s = m.end(); e = b.find(b'endstream', s)
    try: d = zlib.decompress(b[s:e])
    except Exception: d = b[s:e]
    t = d.decode('latin-1')
    for a in re.finditer(r"\[((?:[^\]\\]|\\.)*)\]\s*TJ|\(((?:[^)\\]|\\.)*)\)\s*(Tj|')|(T\*)|(-?[\d.]+)\s+(-?[\d.]+)\s+Td", t):
        if a.group(1) is not None:
            for p in re.finditer(r"\(((?:[^)\\]|\\.)*)\)|(-?[\d.]+)", a.group(1)):
                if p.group(1) is not None: out.append(p.group(1))
                elif float(p.group(2)) < -300: out.append(' ')
        elif a.group(2) is not None:
            out.append(a.group(2))
            if a.group(3) == "'": out.append('\n')
        elif a.group(4): out.append('\n')
        elif a.group(6) is not None and float(a.group(6)) != 0: out.append('\n')
print(''.join(out))
PY
}
checkpdf() {  # checkpdf <string>
    N=$((N+1))
    if [ ! -f "$PDF" ]; then echo "  [FAIL] $PDF is missing"; FAIL=1; return; fi
    if pdftext | flat_stdin | LC_ALL=C /bin/grep -a -q -F -- "$(q "$1")"; then echo "  [PASS] denise_specs.pdf: \"$1\""
    else echo "  [FAIL] denise_specs.pdf does NOT contain: \"$1\""; FAIL=1; fi
}
gitfact() { N=$((N+1)); local d="$1"; shift; if "$@" >/dev/null 2>&1; then echo "  [PASS] $d"; else echo "  [FAIL] $d"; FAIL=1; fi; }

echo "=== git facts ==="
gitfact "PIN $PIN is a commit" git -C "$ROOT" cat-file -e "$PIN^{commit}"
gitfact "no tracked change under src, include, reference, tests, tools, docs/adr, CMakeLists.txt since HEAD" \
    git -C "$ROOT" diff --quiet HEAD -- src include reference tests tools docs/adr CMakeLists.txt
gitfact "no untracked file under src, include, reference, tests, tools, docs/adr" \
    test -z "$(git -C "$ROOT" ls-files --others --exclude-standard -- src include reference tests tools docs/adr)"

echo "=== the AHRM corpus (text layer) ==="
checkx "$AHRM/node0088.txt" "Delay means that an extra word of data is fetched but not immediately displayed."
checkx "$AHRM/node0088.txt" "In high resolution mode, scrolling is in increments of 2 pixels."
checkx "$AHRM/node0088.txt" "You can have up to 15 pixels of delay."
checkx "$AHRM/node008B.txt" "The amount of delay in horizontal scrolling is controlled by bits 7-0 in BPLCON1."
checkx "$AHRM/node008B.txt" "You set the delay separately for each playfield"
checkx "$AHRM/node01DE.txt" "In playfield horizontal scrolling, specifies how many pixels the picture will shift for each display field."
checkx "$AHRM/node0225.txt" "To move a playfield smoothly in a vertical or horizontal direction."
checkx "$AHRM/node0265.txt" "scrolling, 71"
checkx "$AHRM/node0281.txt" "Scrolling Index"

echo "=== ADR-0037 at the pin ==="
A=docs/adr/0037-denise-playfield.md
checkp $A "b_i := bit (6 + 2·d_i) of den_hist[i]"
checkp $A "den_hist[i] := (den_hist[i] << 1) | out_i."
checkp $A "a queue of pending loads needs per-plane FIFOs and due-times"
checkp $A "The history register is the hardware's own shape"
checkp $A "a serializer feeding a delay line whose tap the scroll register selects"
checkp $A "sets den_sr_left := 16 and refills all six, and the first Case A after a load takes bit 15"
checkp $A "serialized from period 4w and reaches the tap at 4w + 6"
checkp $A "mid-line BPLCON1 change by Copper MOVE takes effect from its colour clock (C-DN1)"
checkp $A "a Denise register write takes effect from the first hires period emitted after it lands"
checkp $A "a BPL1DAT load while serializing replaces the serializers at once, same latency (D3)"
checkp $A "F-DN7's latency rendered as a fixed 6-period tap after the load (D3)"
checkp $A "BPLCON1 delay unit = one lores pixel = two hires periods in both modes (D3)"
checkp $A "A load queue for the scroll delay."
checkp $A "Why a history tap and not a load queue."

echo "=== the research record, R0549's amendment, the Manifest, the Release Document ==="
checkp docs/research/r_capri_line/findings.md "It cites no source for that shape: it is a design choice."
checkp Aminds_Development_Manifest_v2.1.md "only to correct a behaviour shown wrong against the Authorized Technical Ground Truth"
checkp releases/R0549_Blitter_Idle_Correction/docs/adr_0036_a3.md "The Authorized Technical Ground Truth (§4.3.1) includes validated observations."
checkp releases/R0549_Blitter_Idle_Correction/docs/domande_ratifica.md "R0549: B2 i; B3 sì; B4 ristretta; C5 sì"
checkp releases/R0549_Blitter_Idle_Correction/docs/adr_0036_a3.md "the base's context; hunk line numbers as for the sequential application"
checkp reference/include/aminds/am_chipset.h "THEY ARE DECLARED HERE, AFTER den_hist"
checkp reference/include/aminds/am_chipset.h "test_timing_master_clock.c"
checkp tests/check_smp_barrier.sh '"src/machine/am_denise.c"'
checkw $REL/R0551_Scroll_Delayed_Load.md "R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a"
checkw $REL/R0551_Scroll_Delayed_Load.md "ordine: a con aggiunta della rimozione della linea su caprocorn on"

echo "=== R0550's draft sheet (another release's in-flight document, read in place; it may change) ==="
R50="${R0551_R0550_SPEC:-/home/francesco/projects/r0550-wt/releases/R0550_Presented_Area/specs/presented_area.md}"
checkx "$R50" "l'immagine P è quella integrata"
checkx "$R50" "Parte P"

echo "=== the vAmigaTS test sources (read in place) ==="
checkx "$VATS/README.md" "Modifies BPLCON1 at a various positions in the middle of a rasterline."
for s in 'dc.w    $3961,$FFFE  ; Scroll' 'dc.w    BPLCON1,$11' 'dc.w    $39A1,$FFFE' 'dc.w    BPLCON1,$00' 'dc.w    $3F61,$FFFE  ; Scroll' 'dc.w    BPLCON1,$22' 'dc.w    BPLCON1,$FF' \
         'dc.w    DIWSTRT,$2c71' 'dc.w    DIWSTOP,$2cd1' 'dc.w    DDFSTRT,$0038' 'dc.w    DDFSTOP,$00B0'; do
    checkx "$VATS/timing1/timing1.s" "$s"
done
checkx "$VATS/timing2/timing2.s" 'dc.w    BPLCON1,$FF'
checkx "$VATS/timing2/timing2.s" 'dc.w    $3F63,$FFFE  ; Scroll'
checkx "$VATS/timing2/timing2.s" 'dc.w    $4565,$FFFE  ; Scroll'
checkx "$VATS/timing3/timing3.s" 'SCROLL              equ $AA'
checkx "$VATS/timing3/timing3.s" 'dc.w    BPLCON1,SCROLL'
checkx "$VATS/timing4/timing4.s" 'dc.w    BPLCON1,$EE'
checkx "$VATS/timing4/timing4.s" 'dc.w    BPLCON1,$DD'
checkx "$VATS/timing5/timing5.s" 'dc.w    BPLCON1,$99'
checkx "$VATS/timing5/timing5.s" 'dc.w    BPLCON1,$AA'

echo "=== the two emulators (hypothesis-grade; the findings' working copy, no .git) ==="
checkx "$XC/custom.cpp" "int delaymask = fetchmode_mask >> toscr_res;"
checkx "$XC/custom.cpp" "toscr_delay_shifter[0] = (delay1 & delaymask) << LORES_TO_SHRES_SHIFT;"
checkx "$XC/custom.cpp" "int diff = ((delay - delaypos) & shifter_mask) >> toscr_res_pixels_shift;"
checkx "$XC/custom.cpp" "todisplay2[i] = todisplay[i];"
checkx "$XC/AgnusRegs.cpp" "scrollOdd  = (bplcon1 & 0b00001110) >> 1;"
checkx "$XC/AgnusRegs.cpp" "scrollEven = (bplcon1 & 0b11100000) >> 5;"
checkx "$XC/Denise.cpp" "if (armedOdd) {"
checkx "$XC/Denise.cpp" "armedOdd = false;"

echo "=== the Denise datasheet (the PDF's own text; not admitted as a source) ==="
checkpdf "The parallel to serial conversion is triggered whenever bit plane #1 is written, indicating the transmission of all bit planes for the next 16 pixels."
checkpdf "Scroll LSB is 1 pixel @ low res, 2 at HRES, 4 @ SHRES"
checkpdf "PF1Hx= Playfield 1 horizontal scroll code"
checkpdf "Information contained herein is the unpublished, confidential and trade secret property of Commodore Business Machines, Inc."
checkpdf "Commodore P/N 252126-01"
checkpdf "The 4th strobe shown above is used during the second refresh time slot of every other line, to identify lines with long counts (228)"

echo "=== this release's evidence carries the numbers the documents state ==="
checkw $REL/docs/gate1_evidence/titles_final.txt "capri fields 12000 base==golden 12000 | frame differs 804 audio 0 other cols 0 first [3673] last [4689]"
checkw $REL/docs/gate1_evidence/titles_final.txt "sota fields 12800 base==golden 12800 | frame differs 0 audio 0 other cols 0"
checkw $REL/docs/gate1_evidence/titles_final.txt "wb fields 6000 base==golden 6000 | frame differs 0 audio 0 other cols 0"
checkw $REL/docs/gate1_evidence/titles_final.txt "capri END fields 12000 total 26f31b66fe4dd40a"
checkw $REL/docs/gate1_evidence/titles_final.txt "capri END fields 12000 total 15b04598f6018151"
checkw $REL/docs/gate1_evidence/titles_final.txt "capri Reference == machine on 12000 of 12000 fields"
checkw $REL/docs/gate1_evidence/titles_final.txt "capri stage anchors whose S hash equals the final model F hash at that field: 8 of 8"
checkw $REL/docs/gate1_evidence/sweep400.txt "cases 400 diffs 0"
checkw $REL/docs/gate1_evidence/mutants_scratch.txt "M0 control -> NOT KILLED"
checkw $REL/docs/gate1_evidence/mutants_scratch.txt "M8 the fourth landing is dropped, not the oldest -> ['T-OVERFLOW 4 landings in 4 clocks, d=15']"
checkw $REL/docs/gate1_evidence/feature_scores.txt "q6 [(1, 1.0, 1.0, 24, 25), (2, 0.57, 1.0, 7, 5), (3, 0.8, 1.0, 15, 15), (4, 0.5, 1.0, 14, 4), (5, 0.84, 1.0, 43, 12)]"
checkw $REL/docs/gate1_evidence/feature_scores.txt "q0 [(1, 1.0, 0.92, 21, 25), (2, 0.5, 1.0, 8, 5), (3, 0.71, 1.0, 17, 15), (4, 0.35, 1.0, 17, 4), (5, 0.78, 1.0, 46, 12)]"

echo
if [ "$FAIL" = 0 ]; then echo "verify_quotes_gate1: $N checks, ALL PASS"; exit 0; else echo "verify_quotes_gate1: FAILURES (of $N checks)"; exit 1; fi
