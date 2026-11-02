#!/usr/bin/env bash
# R0551 Gate 1 (revision 3: extended for the thirty further photographed tests, the pins, the new evidence, and the second review's C12-C20: the hilo knob file, the two added cases and three mutants, the prefix-pin citations) - every passage docs/adr_0037_a1.md, specs/scroll_delayed_load.md, docs/gate1_photographs.md and docs/domande_ratifica.md quote from the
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
VATSROOT="${R0551_VATSROOT:-/home/francesco/aminds-build/r0551-gate1rev/vats}"   # the Gate 1 revision's sparse checkout of vAmigaTS (read only), pinned below
VATS="${R0551_VATS:-$VATSROOT/Denise/Registers/BPLCON1}"
VATS_PIN=bdbc379862f5a1de6f5e9c8c298597c0079a4942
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
gitfact "vAmigaTS checkout is at $VATS_PIN" test "$(git -C "$VATSROOT" rev-parse HEAD 2>/dev/null)" = "$VATS_PIN"
gitfact "the Denise datasheet PDF has the sha256 the ADR records (ff30d6d3...)" test "$(sha256sum "$PDF" 2>/dev/null | cut -d" " -f1)" = "ff30d6d389737a9774ac521e2e985f47ac49dc6fe153339d585b36bc15c9f978"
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
checkp tests/machine/test_denise_collisions.c "offsetof(am_chipset_t, den_hist)"
checkp tests/machine/test_denise_collisions.c "the prefix memcmp up to offsetof(am_chipset_t, "
checkp tests/machine/test_timing_master_clock.c "offsetof(am_chipset_t, clxdat)"
checkp include/aminds/am_denise.h "uint8_t  den_sr_left;"
checkp src/machine/am_denise.c "&& den->den_sr_left == 0u"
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

echo "=== the thirty further vAmigaTS tests (read in place; B1, C1) ==="
checkx "$VATS/README.md" "Sets DDFSTRT to \$38 + n and runs BPLCON1 through \$00, \$11, \$22, etc."
checkx "$VATS/README.md" "Increases BPLCON1 one by one at high DMA cycles."
checkx "$VATS/README.md" "Decreases BPLCON1 one by one at high DMA cycles."
checkx "$VATS/overscan1/overscan1.s" 'TRIGGER equ $D7'
checkx "$VATS/overscan.i" 'FETCH_STOP equ $D8'
checkx "$VATS/overscan.i" 'dc.w $3900+TRIGGER,$FFFE ; Scroll'
checkx "$VATS/overscan.i" 'dc.w BPLCON1,SCROLL1'
checkx "$VATS/overscan.i" 'dc.w COLOR00, $F00'
checkx "$VATS/overscan2/overscan2.s" 'TRIGGER equ $D9'
checkx "$VATS/overscan6/overscan6.s" 'TRIGGER equ $E1'
checkx "$VATS/overscan1b/overscan1b.s" 'SCROLL1 equ $FF'
checkx "$VATS/overscan1b/overscan1b.s" 'SCROLL15 equ $11'
checkx "$VATS/simple0/simple0.s" 'PAYLOAD equ $0038'
checkx "$VATS/simple0/simple0.s" 'move.w #$AAAA,(a0)+'
checkx "$VATS/simple0/simple0.s" 'dc.w BPLCON0,(1<<12)|$8200 ; 1 bitplanes, hires mode'
checkx "$VATS/simple2/simple2.s" 'PAYLOAD equ $003A'
VB="$VATSROOT/Denise/Registers/BPL0DAT"
checkx "$VB/README.md" "These tests utilize the Copper to manually write into BPL0DAT with varying shift values in BPLCON1."
checkx "$VB/bpl0dat.i" 'PATTERN equ $CCCC'
checkx "$VB/bpl0dat1/bpl0dat1.s" 'BLTCON0_1 equ (2<<12)|$200'
VC="$VATSROOT/Agnus/Copper/copbpl"
checkx "$VC/README.md" "Utilize the Copper to fill the BPLxDAT registers manually."
checkx "$VC/README.md" "Writes different values into BPL1DAT to BPL6DAT in lores mode."
checkx "$VC/README.md" "Writes different values into BPL1DAT to BPL6DAT in hires mode."
VH="$VATSROOT/Denise/Registers/BPLCON0"
checkx "$VH/README.md" "Switches between hires and lores mode inside the last fetch unit."
checkx "$VH/hilo/hilo.s" 'dc.w DDFSTOP,$90'
checkx "$VH/hilo/hilo.s" 'dc.w BPLCON0,$1200 ; Lores'
checkx "$VH/hilo/hilo.s" 'dc.w BPLCON0,$9200 ; Hires'
checkx "$VH/hilo/hilo.s" 'dc.w $4291,$FFFE'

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

echo "=== the Gate 1 revision: repository facts the ADR and the specification cite (at the pin) ==="
checkp releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "46,724 to 47,194 busy cycles"
checkp releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "T_P 77,609 to 80,625"
checkp releases/R0542_Denise_Core1_Board/docs/gate4_board_sittings.md "CLOSED, MET"
checkp src/machine/am_denise.c "heaviest phase -5.7 %, whole run -5.0 %"
checkp src/hal/rpi4/main.c "_Static_assert(sizeof(am_machine_t) == 1486032u"
checkp src/hal/rpi4/main.c "_Static_assert(sizeof(am_machine_t) == 5060736u"
checkp tests/check_denise_process_structure.sh "every am_denise_t field has a reset line in am_denise_reset"
checkp tests/check_cores_default.sh "main.c's two _Static_asserts (5060736u and 1486032u)"
checkp tests/machine/test_denise_collisions.c "offsetof(am_chipset_t, den_hist)"
checkp docs/adr/0023-interrupt-backbone.md "R-0023-PREV"
checkp include/aminds/am_denise.h "the cores layout. The private image first"
checkw $REL/docs/q_domande.md 'Risposta di Francesco, 2 novembre 2026, testuale: "a".'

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

echo "=== the Gate 1 revision's evidence (docs/gate1_evidence/*_rev.txt, layout_figures.txt) ==="
E=$REL/docs/gate1_evidence
checkw $E/titles_rev.txt "capri fields 12000 base==golden 12000 | frame differs 804 audio 0 other cols 0 first [3673] last [4689]"
checkw $E/titles_rev.txt "sota fields 12800 base==golden 12800 | frame differs 0 audio 0 other cols 0"
checkw $E/titles_rev.txt "wb fields 6000 base==golden 6000 | frame differs 0 audio 0 other cols 0"
checkw $E/titles_rev.txt "capri Reference == machine on 12000 of 12000 fields; END fields 12000 total 26f31b66fe4dd40a"
checkw $E/titles_rev.txt "sota Reference == machine on 12800 of 12800 fields; END fields 12800 total a24f1cbf52f4a301"
checkw $E/titles_rev.txt "wb Reference == machine on 6000 of 6000 fields; END fields 6000 total e1ce9bfd845c532c"
checkw $E/titles_rev.txt "capri revised model against Gate 1 model (every column): fields differing 0 of 12000"
checkw $E/sweep_rev.txt "general seed 551 cases 400 diffs 0"
checkw $E/sweep_rev.txt "interleaved seed 551 cases 400 diffs 0"
checkw $E/mutants_rev.txt "M0 control -> NOT KILLED"
checkw $E/mutants_rev.txt "M12 stale at 128, not 68 -> ['T-STALE']"
checkw $E/mutants_rev.txt "M13 an older pending entry survives a younger load (draft 1 reading) -> ['T-LOST']"
checkw $E/mutants_rev.txt "M11 the shift rate follows BPLCON0 6 periods late -> ['T-HSW-UP d0', 'T-HSW-UP d5', 'T-HSW-DOWN d0']"
checkw $E/cases_rev.txt "T-LOST model==py True | base==model False | [(186, 194), (202, 210)]"
checkw $E/cases_rev.txt "T-REMOVE model==py True | base==model False | []"
checkw $E/cases_rev.txt "T-STALE model==py True | base==model False | []"
checkw $E/cases_rev.txt "T-HSW-UP d0 model==py True | base==model False | [(170, 172), (174, 176), (178, 180), (181, 182), (183, 184), (185, 186), (187, 188), (189, 190)]"
checkw $E/cases_rev.txt "T-ACROSS-HPOS0 model==py True | base==model True | [] [(20, 52)]"
checkw $E/overscan_counts_rev.txt "overscan1   15         9          11         12         13"
checkw $E/overscan_counts_rev.txt "overscan2   15         5          7          8          9"
checkw $E/overscan_counts_rev.txt "overscan3   15         1          3          4          5"
checkw $E/overscan_counts_rev.txt "overscan4   15         0          0          0          1"
checkw $E/overscan_photo_bands.txt "(341, 343, 964.5, 'D')"
checkw $E/hilo_features.txt "base [('top', 'end 14.5', 'gap 8.2'), ('bot', 'end 19.5', 'gap 10.8')]"
checkw $E/hilo_features.txt "model [('top', 'end 3.5', 'gap 0.8'), ('bot', 'end 8.5', 'gap 10.8')]"
checkw $E/hilo_features.txt "PHOTOGRAPH top [((343.0, 352.4), 368.9), ((346.6, 352.4), 368.9)"
checkw $E/hilo_features.txt "m4 [('top', 'end 6.5', 'gap 1.2'), ('bot', 'end 11.5', 'gap 10.8')]"
checkw $E/hilo_features.txt "m5 [('top', 'end 8.5', 'gap 1.2'), ('bot', 'end 13.5', 'gap 10.8')]"
checkw $E/hilo_features.txt "m3 [('top', 'end 12.5', 'gap 7.2'), ('bot', 'end 15.5', 'gap 10.8')]"
checkw $E/hilo_extra.txt "6+2      15.5 /  11.9                        1.1 /   4.5                    (11, 7)   2.8"
checkw $E/hilo_extra.txt "6        3.5 /   8.5                        3.5 /   8.5                    (10, 6)   0.8"
checkw $E/hilo_extra.txt "6+4      27.5 /  31.9                        5.1 /   1.1                    (12, 8)   4.8"
checkw $E/cases_rev2.txt "T-STALE-EDGE         model==py True | base==model False | [(232, 264)]"
checkw $E/cases_rev2.txt "T-DROP-TWO           model==py True | base==model False | [(186, 194), (202, 210)]"
checkw $E/mutants_rev2.txt "M12b stale cut at 67 (an entry may not load at age 68) -> ['T-STALE-EDGE']"
checkw $E/mutants_rev2.txt "M14 a load drops older entries of BOTH parities -> ['T-OVERFLOW']"
checkw $E/mutants_rev2.txt "M14b a load drops only the NEXT-older entry -> ['T-DROP-TWO']"
checkw $E/overscan_counts_rev.txt "count of trigger lines with an anomaly starting at lores x <= 447 (of 15)"
checkw $E/simple_hires_edges.txt "groups within 1.5 hires pixels of the photograph: model 16 of 16, base 8 of 16"
checkw $E/layout_figures.txt "OFF: sizeof(am_denise_t) 15744 | den_dl at 152 | den_sr at 520 | the last own field ends at 15740 | sizeof(am_machine_t) 1486032"
checkw $E/layout_figures.txt "ON (AM_CORES): sizeof(am_denise_t) 1892992 | den_dl at 152 | den_sr at 520 | the last own field ends at 8076 | sizeof(am_machine_t) 5060736"
checkw $E/layout_figures.txt "OFF: sizeof(am_denise_t) 15792 | den_dl at 15740 | den_sr at 520 | the last own field ends at 15788 | sizeof(am_machine_t) 1486080"
checkw $E/layout_figures.txt "Reference am_chipset_t: sizeof 9320, den_hist at 632"

echo
if [ "$FAIL" = 0 ]; then echo "verify_quotes_gate1: $N checks, ALL PASS"; exit 0; else echo "verify_quotes_gate1: FAILURES (of $N checks)"; exit 1; fi
