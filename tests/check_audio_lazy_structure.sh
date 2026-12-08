#!/usr/bin/env bash
#
# check_audio_lazy_structure.sh
#
# R0559 - THE CLOSED SET OF OBSERVATION POINTS OF THE DEFERRED AUDIO
# COUNTDOWN (ADR-0041 Amendment A1 D6, RATIFIED by Francesco 2026-11-15:
# "R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b").
#
# WHAT THIS GUARDS. A1 defers one quantity, the period counter's decrement
# of a non-quiet channel in state 010/011: the stored counter
# aud_percnt_stored is exact only together with aud_lazy_debt, and every
# observer must read it through am_chipset_aud_percnt (O7) or after a
# payment. The design is exact because the set of places that read the
# stored counter, pay the debt, or change the horizon's premises is SMALL
# AND CLOSED (D5, O1-O7). That is a property of WHERE CODE SITS; no test
# that runs the machine can assert it, so it is checked here, at the four
# levels D6 names:
#
#   (a) WHO MAY NAME THE DEFERRED QUANTITY. aud_percnt_stored is named only
#       in am_chipset.c's aud_lazy_pay, am_chipset_aud_percnt, aud_arc,
#       aud_requiet, aud_dat_write_event, aud_tick and am_chipset_reset (init
#       zeroes it by memset), each by a stated count; once in the struct
#       declaration of include/aminds/am_chipset.h; in am_machine.c only in
#       am_chipset_state_equal (offsetof/sizeof, O5: aud_percnt_stored twice,
#       aud_lazy_debt once, aud_lazy_left not at all); and in tests/ and
#       releases/*/tests/ only in R0559's T2 test
#       (releases/R0559_Lazy_Audio/tests/host/test_audio_lazy_diff.c), which
#       reads it to assert invariant 3, a statement about the stored counter.
#       Nowhere else in src/, include/, tools/, tests/ or releases/*/tests/.
#       aud_tick is ONE function (no aud_tick_* split), and in aud_tick no
#       mention of aud_percnt_stored precedes the aud_lazy_pay( call.
#   (b) WHO MAY CALL THE READERS, AND HOW OFTEN (over src/): aud_arc( once,
#       from aud_tick; aud_requiet( once, from aud_tick, immediately after
#       it; aud_dat_write_event( once, from am_chipset_custom_write (and one
#       prototype); aud_tick( once, from am_chipset_tick; am_chipset_tick(
#       once, from am_bus.c's enter_one_cck (D7.1: the debt counts calls).
#       aud_lazy_pay( at exactly three sites in two functions - aud_tick, and
#       the AUDx case and the DMACON clause of am_chipset_custom_write - and
#       defined once (with one prototype); in the AUDx case and in the DMACON
#       clause the statement sequence is pay, left := 0, the aud_quiet
#       assignment (D5 O2/O3: pay BEFORE the non-quiet set changes, D7.5).
#   (c) WHO MAY WRITE THE HORIZON'S PREMISES, by function: aud_quiet (six
#       assignments in four functions), aud_state[...], aud_percnt_stored[...],
#       aud_lazy_debt, aud_lazy_left, dmacon (the SET/CLR tail's *target and
#       reset), aud_per[...] (the AUDxPER case and reset).
#   (d) WHOLE-REPRESENTATION OPERATIONS. Every memcmp(, memcpy(, fwrite( and
#       memset( in src/ (src/hal included) and tools/, unfiltered by operand,
#       is listed below by file and function with its disposition, and every
#       sizeof of am_chipset_t / am_machine_t (and of *chipset, *machine,
#       g_machine, s->m) likewise; a new hit fails. In tests/ and
#       releases/*/tests/ every memcmp(, memcpy( and fwrite( whose operand is
#       a whole or prefix chipset or machine object is listed with one of the
#       stated dispositions: REF (links aminds_reference: no deferred
#       representation exists there), W (a whole-object comparison: it
#       includes the debt, so it can only report a false inequality), C (a
#       whole-object copy: the debt and the horizon travel with the stored
#       counters), and for a PREFIX comparison (it misses the debt at the
#       struct's end) one of D6 (d)'s three:
#       [R0561, 2026-11-15 - ADR-0022 Amendment A1, RATIFIED with his
#       "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a" (Q4 a): "at the struct's
#       end" now reads "after the prefix": the audio debt is no longer the
#       struct's last member - cia_lazy_debt and cia_lazy_left follow it -
#       but a prefix comparison still misses it, and now the CIA debt too.
#       Annotated, not deleted.] (i) identical call histories,
#       hence identical debts; (ii) moved to am_chipset_state_equal (O5);
#       (iii) audio quiet throughout (no audio register written after reset),
#       so debt = left = 0 at both ends and the stored counter is the exact
#       one. A new hit fails. (The hash classification, D6 (d)6, is
#       tests/check_hash_coverage.sh's.)
#   (e) THE HORIZON PASS STOPS AT 0 (P1). [Added 2026-11-15 by R0559's
#       rework after the board visit of 2026-11-15, on Francesco's "Q1 a"
#       ("Prima capisco t=10 sul PC, senza scheda, poi ti chiedo il
#       congelamento. Se la causa e' nel codice di R0559, la correzione va
#       dentro R0559 prima di renderla l'immagine di serie, non dopo."), as
#       received by the session; the cause is the research on branch
#       research-t10, c15c7539, docs/research/t10_spooky/findings.md.] On
#       Spooky Town's t = 10 every channel runs at AUDxPER = 1, the horizon is
#       0 on every colour clock, and the horizon pass walked all four channels
#       after reaching that floor. In aud_tick the minimum's update must be
#       followed at once by `if (horizon == 0u) { break; }` (inside the
#       update's block, or right after it: either placement exits at the
#       first channel that brings the horizon to 0), and aud_tick holds
#       exactly two break statements (the pass's other branch and this one).
#       This is NOT one of D6's four closure levels and amends none of them:
#       D3 states the horizon's VALUE (min(counter) - 1, or 0), which the exit
#       leaves unchanged (no later channel can lower a horizon of 0); the exit
#       is held here only because no behavioural test can see it (T2's family
#       P reads the same trace with and without it), so its removal would
#       otherwise go unnoticed. Its mutant is mutate_structure_r0559.sh (o).
#
# EVERY COUNT IS STATED HERE AS A NUMBER, so that a change is a visible diff
# of this file. COMMENTS ARE STRIPPED BEFORE EVERY GREP (cc -fpreprocessed
# -dD -E), and a missing stripper FAILS LOUDLY (R0387's rule). Functions are
# attributed by this script's own brace-depth parser (string and character
# literals skipped), as check_blitter_structure.sh attributes its writers.
#
# WHAT IT CANNOT SEE, NAMED (D6): aliasing through a pointer taken inside an
# allowed function and used elsewhere; a function pointer or a macro that
# hides a call; whole-struct operations spelled through a void * or a struct
# assignment (*a = *b); a write by code that is not C (assembly, the linker
# script); a read of the stored field after the payment but in the wrong
# order inside an allowed function other than aud_tick; in tests/, a
# comparison of a chipset or machine object spelled under a name the operand
# pattern does not recognise (the pattern: X.chipset / X->chipset, offsetof
# of the two types, sizeof of the two types or of *m, M, g_m, g_a, g_b,
# g_machine, machine, COPY, snap_m, chipset_before). In tests/, memset( is
# not listed: a zeroing reads nothing. The behavioural proofs (T2, the
# per-line hash, T5) are the second line for these, and the check's own
# mutants (releases/R0559_Lazy_Audio/tests/host/mutate_structure_r0559.sh)
# show what it does see.
#
# R0559_CHECK_ROOT, when set, is the tree checked (the mutant runner's copy).

set -u
ROOT="${R0559_CHECK_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
STRIP_CC="${CC:-cc}"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
cd "${ROOT}" || { echo "  [FAIL] cannot enter ${ROOT}"; exit 1; }
CHIP="src/machine/am_chipset.c"; MACH="src/machine/am_machine.c"; BUS="src/machine/am_bus.c"; HDR="include/aminds/am_chipset.h"
T2="releases/R0559_Lazy_Audio/tests/host/test_audio_lazy_diff.c"

echo "R0559 audio lazy-countdown structural check (ADR-0041 Amendment A1 D6)"

strip() { "${STRIP_CC}" -fpreprocessed -dD -E "$1" 2>/dev/null; }
for f in "${CHIP}" "${MACH}" "${BUS}" "${HDR}"; do
    if [ -z "$(strip "$f")" ]; then
        echo "  [FAIL] could not strip comments from $f with '${STRIP_CC} -fpreprocessed -dD -E' - the check cannot run,"
        echo "         and is reported as failed rather than silently skipped"
        exit 1
    fi
done

# The brace-depth parser: stripped C on stdin, "function<TAB>text" per line on stdout ("-" at file scope,
# "<scope>" inside a brace at file scope that is not a function body: a struct, an initializer).
FNPL='my ($depth,$instr,$inchr,$hdr,$cur)=(0,0,0,"","-");
while (my $line=<STDIN>) {
  chomp $line; my $lname=$cur;
  if ($line =~ /^\s*#/) { print "$cur\t$line\n"; next; }
  my @c=split //,$line; my $esc=0;
  for (my $i=0;$i<@c;$i++){ my $ch=$c[$i];
    if ($instr){ if($esc){$esc=0;next} if($ch eq "\\"){$esc=1;next} if($ch eq "\""){$instr=0} next }
    if ($inchr){ if($esc){$esc=0;next} if($ch eq "\\"){$esc=1;next} if($ch eq "\x27"){$inchr=0} next }
    if ($ch eq "\""){$instr=1; $hdr.=$ch if $depth==0; next}
    if ($ch eq "\x27"){$inchr=1; next}
    if ($depth==0){
      if ($ch eq "{"){ my $n="<scope>"; my $h=$hdr; $h=~s/\s+/ /g;
        if ($h !~ /=\s*$/ && $h =~ /(\w+)\s*\(((?:[^()]|\((?:[^()]|\([^()]*\))*\))*)\)\s*$/ && $h !~ /\b(struct|union|enum)\s+\w*\s*$/) { $n=$1 }
        $cur=$n; $lname=$n; $depth=1; $hdr=""; next }
      if ($ch eq ";"){ $hdr=""; next }
      $hdr.=$ch; next }
    if ($ch eq "{"){$depth++} elsif ($ch eq "}"){ $depth--; if($depth==0){ $lname=$cur; $cur="-"; $hdr="" } }
  }
  $hdr.=" " if $depth==0;
  print "$lname\t$line\n";
}'
annot() { strip "$1" | perl -e "${FNPL}"; }
# per-function count of a perl regex over an annotated stream: "function count" lines, sorted, preprocessor lines skipped
fcount() {   # fcount <file> <perl-regex>
    annot "$1" | RE="$2" perl -ne 'my ($f,$t)=split /\t/,$_,2; next if $t =~ /^\s*#/; my $re=$ENV{RE}; my $n=0; $n++ while $t =~ /$re/g; $c{$f}+=$n if $n;
        END { print "$_ $c{$_}\n" for sort keys %c }'
}
# the body of one function, joined into one line
fbody() { annot "$1" | awk -F'\t' -v f="$2" '$1 == f { sub(/^[^\t]*\t/, ""); printf "%s ", $0 }'; }
expect() {   # expect <label> <got> <want>
    if [ "$2" = "$3" ]; then pass "$1"; else fail "$1"; echo "         found:    $(printf '%s' "$2" | tr '\n' ';')"; echo "         expected: $(printf '%s' "$3" | tr '\n' ';')"; fi
}

# ---------------------------------------------------------------- (a)
want_a_chip='am_chipset_aud_percnt 1
am_chipset_reset 4
aud_arc 8
aud_dat_write_event 1
aud_lazy_pay 2
aud_requiet 1
aud_tick 5'
expect "(a) aud_percnt_stored is named in am_chipset.c only in aud_lazy_pay (2), am_chipset_aud_percnt (1), aud_arc (8), aud_requiet (1), aud_dat_write_event (1), aud_tick (5) and am_chipset_reset (4) - 22 mentions; am_chipset_init zeroes it by memset" \
    "$(fcount "${CHIP}" '\baud_percnt_stored\b')" "${want_a_chip}"
expect "(a) include/aminds/am_chipset.h names aud_percnt_stored once, in the struct declaration" \
    "$(fcount "${HDR}" '\baud_percnt_stored\b')" "<scope> 1"
expect "(a) am_machine.c names aud_percnt_stored only in am_chipset_state_equal, twice (offsetof and sizeof: O5's ranges)" \
    "$(fcount "${MACH}" '\baud_percnt_stored\b')" "am_chipset_state_equal 2"
expect "(a) am_machine.c names aud_lazy_debt only in am_chipset_state_equal, once (the last range's end), and aud_lazy_left not at all" \
    "$(fcount "${MACH}" '\baud_lazy_(?:debt|left)\b'; fcount "${MACH}" '\baud_lazy_left\b' | sed 's/^/left: /')" "am_chipset_state_equal 1"
# nowhere else: src/, include/, tools/, tests/, releases/*/tests/ (the Frozen Reference's tree is not in scope: it has no such field)
elsewhere=""
while IFS= read -r f; do
    case "$f" in "${CHIP}"|"${MACH}"|"${HDR}"|"${T2}") continue;; esac
    n=$(strip "$f" | grep -c 'aud_percnt_stored' || true)
    [ "${n}" -gt 0 ] && elsewhere="${elsewhere} $f($n)"
done < <(grep -rlE 'aud_percnt_stored' src include tools tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | sort)
expect "(a) aud_percnt_stored is named nowhere else in src/, include/, tools/, tests/ or releases/*/tests/ (the one admitted test: ${T2##*/}, invariant 3)" \
    "${elsewhere}" ""
n_t2=$(strip "${T2}" | grep -o 'aud_percnt_stored' | wc -l)
expect "(a) the T2 test names aud_percnt_stored 4 times (invariant 3 once; D3's horizon formula on the evaluated clock's state three times)" "${n_t2}" "4"
split=$(annot "${CHIP}" | awk -F'\t' '{print $1}' | sort -u | grep -E '^aud_tick.' | tr '\n' ' ')
expect "(a) aud_tick is one function: no function aud_tick_* exists in am_chipset.c" "${split}" ""
at=$(fbody "${CHIP}" aud_tick)
pre=$(printf '%s' "${at}" | perl -ne 'my $i=index($_,"aud_lazy_pay("); my $j=index($_,"aud_percnt_stored"); print(($i>=0 && ($j<0 || $j>$i)) ? "after" : "before")')
expect "(a) in aud_tick no mention of aud_percnt_stored precedes the aud_lazy_pay( call" "${pre}" "after"

# ---------------------------------------------------------------- (e)  P1 (2026-11-15, the rework after the board visit; see the header)
# the line markers the comment stripper leaves where a multi-line comment stood (# NNN "file") are dropped first, here only
p1=$(printf '%s' "${at}" | perl -pe 's/#\s*\d+\s+"[^"]*"(?:\s+\d+)*//g' | perl -ne 'my $n=0; $n++ while /horizon\s*=\s*\(uint32_t\)chipset->aud_percnt_stored\[channel\]\s*-\s*1u\s*;\s*(?:\}\s*)?if\s*\(\s*horizon\s*==\s*0u\s*\)\s*\{\s*break\s*;\s*\}/g; print $n')
expect "(e) P1: in aud_tick's horizon pass the minimum's update is followed at once (inside its block or right after it) by if (horizon == 0u) { break; } - the pass stops at the floor (once)" "${p1}" "1"
nbrk=$(printf '%s' "${at}" | grep -oE '\bbreak\s*;' | wc -l)
expect "(e) P1: aud_tick holds exactly two break statements (the pass's other branch, and P1's exit)" "${nbrk}" "2"

# ---------------------------------------------------------------- (b)
callrx() { printf '(?<![\\w])%s\\s*\\(' "$1"; }   # a call or a definition/prototype of NAME
calls_only() {   # calls_only <file> <name>: per-function count of NAME( that is not its definition or a prototype
    annot "$1" | NAME="$2" perl -ne 'my ($f,$t)=split /\t/,$_,2; next if $t =~ /^\s*#/; my $n=$ENV{NAME};
        if ($f eq "-" && $t =~ /^\s*(?:static\s+)?(?:inline\s+)?(?:void|int|am_status_t|uint16_t)\s+\**\s*$n\s*\(/) { next }
        my $k=0; $k++ while $t =~ /(?<![\w])$n\s*\(/g; $c{$f}+=$k if $k; END { print "$_ $c{$_}\n" for sort keys %c }'
}
expect "(b)1 aud_arc( is called once, from aud_tick (ADR-0041 D2's \"called from nowhere else\")" "$(calls_only "${CHIP}" aud_arc)" "aud_tick 1"
expect "(b)1 aud_requiet( is called once, from aud_tick" "$(calls_only "${CHIP}" aud_requiet)" "aud_tick 1"
adj=$(printf '%s' "${at}" | perl -ne 'print((/aud_arc\s*\([^;]*\)\s*;\s*aud_requiet\s*\(/) ? "adjacent" : "not adjacent")')
expect "(b)1 in aud_tick the aud_requiet( call immediately follows the aud_arc( call" "${adj}" "adjacent"
expect "(b)1 aud_dat_write_event( is called once, from am_chipset_custom_write" "$(calls_only "${CHIP}" aud_dat_write_event)" "am_chipset_custom_write 1"
expect "(b)1 aud_dat_write_event is declared by one prototype and defined once" \
    "$(strip "${CHIP}" | grep -cE '^static int aud_dat_write_event\(am_chipset_t \*chipset, unsigned channel\);') $(strip "${CHIP}" | grep -cE '^static int aud_dat_write_event\(am_chipset_t \*chipset, unsigned channel\)$')" "1 1"
expect "(b)1 aud_tick( is called once, from am_chipset_tick" "$(calls_only "${CHIP}" aud_tick)" "am_chipset_tick 1"
ct=""
while IFS= read -r f; do
    r=$(calls_only "$f" am_chipset_tick | sed "s|^|$f:|" | tr '\n' ' ')
    ct="${ct}${r}"
done < <(grep -rlE 'am_chipset_tick' src --include='*.c' --include='*.h' | sort)
expect "(b)1 am_chipset_tick( is called once in src/, from am_bus.c's enter_one_cck (D7.1: the debt counts calls)" "${ct}" "src/machine/am_bus.c:enter_one_cck 1 "
expect "(b)2 aud_lazy_pay( is called at exactly three sites in two functions: aud_tick (1) and am_chipset_custom_write (2)" \
    "$(calls_only "${CHIP}" aud_lazy_pay)" "am_chipset_custom_write 2
aud_tick 1"
expect "(b)2 aud_lazy_pay is declared by one prototype and defined once" \
    "$(strip "${CHIP}" | grep -cE '^static void aud_lazy_pay\(am_chipset_t \*chipset\);') $(strip "${CHIP}" | grep -cE '^static void aud_lazy_pay\(am_chipset_t \*chipset\)$')" "1 1"
cw=$(fbody "${CHIP}" am_chipset_custom_write)
seq_audx=$(printf '%s' "${cw}" | perl -ne 'my $n=0; $n++ while /aud_lazy_pay\(chipset\)\s*;\s*chipset->aud_lazy_left\s*=\s*0u\s*;\s*chipset->aud_quiet\s*&=\s*\(uint8_t\)~\(uint8_t\)\(1u << channel\)\s*;/g; print $n')
seq_dma=$(printf '%s' "${cw}" | perl -ne 'my $n=0; $n++ while /\(reg == \(uint8_t\)AM_CHIPSET_CUSTOM_DMACON\)\s*\{\s*aud_lazy_pay\(chipset\)\s*;\s*chipset->aud_lazy_left\s*=\s*0u\s*;\s*chipset->aud_quiet\s*=\s*0u\s*;/g; print $n')
expect "(b)2 the AUDx case: aud_lazy_pay(chipset); then aud_lazy_left = 0u; then the quiet-bit clear - the payment precedes the block's first aud_quiet assignment (O2)" "${seq_audx}" "1"
expect "(b)2 the DMACON clause: aud_lazy_pay(chipset); then aud_lazy_left = 0u; then aud_quiet = 0u - the payment precedes the clause's aud_quiet assignment (O3)" "${seq_dma}" "1"

# ---------------------------------------------------------------- (c)
AS='(?:\+\+|--|[-+*/|&^]?=(?!=))'
expect "(c)3 aud_quiet is assigned six times in four functions: am_chipset_init (1), am_chipset_reset (1), am_chipset_custom_write (2: the AUDx clear, the DMACON zero), aud_requiet (2: set, clear)" \
    "$(fcount "${CHIP}" "\\baud_quiet\\s*${AS}")" "am_chipset_custom_write 2
am_chipset_init 1
am_chipset_reset 1
aud_requiet 2"
other_q=""
while IFS= read -r f; do
    [ "$f" = "${CHIP}" ] && continue
    r=$(fcount "$f" "->aud_quiet\\s*${AS}|\\.aud_quiet\\s*${AS}" | tr '\n' ' ')
    [ -n "$r" ] && other_q="${other_q} $f: $r"
done < <(grep -rlE 'aud_quiet' src tools --include='*.c' --include='*.h' | sort)
expect "(c)3 aud_quiet is assigned nowhere in src/ or tools/ outside am_chipset.c" "${other_q}" ""
expect "(c)4 aud_state[...] is assigned only in am_chipset_reset (4), aud_dat_write_event (1) and aud_arc (8)" \
    "$(fcount "${CHIP}" "\\baud_state\\s*\\[[^]]*\\]\\s*${AS}")" "am_chipset_reset 4
aud_arc 8
aud_dat_write_event 1"
expect "(c)4 aud_percnt_stored[...] is assigned only in am_chipset_reset (4), aud_dat_write_event (1), aud_arc (7), aud_tick (1: the fast path) and aud_lazy_pay (1)" \
    "$(fcount "${CHIP}" "\\baud_percnt_stored\\s*\\[[^]]*\\]\\s*${AS}")" "am_chipset_reset 4
aud_arc 7
aud_dat_write_event 1
aud_lazy_pay 1
aud_tick 1"
expect "(c)4 aud_lazy_debt is assigned only in aud_lazy_pay (1), aud_tick (1) and am_chipset_reset (1)" \
    "$(fcount "${CHIP}" "\\baud_lazy_debt\\s*${AS}")" "am_chipset_reset 1
aud_lazy_pay 1
aud_tick 1"
expect "(c)4 aud_lazy_left is assigned only in aud_tick (2: the skip and the horizon), am_chipset_custom_write (2: the two write sites) and am_chipset_reset (1)" \
    "$(fcount "${CHIP}" "\\baud_lazy_left\\s*${AS}")" "am_chipset_custom_write 2
am_chipset_reset 1
aud_tick 2"
other_l=""
while IFS= read -r f; do
    [ "$f" = "${CHIP}" ] && continue
    r=$(fcount "$f" "\\baud_(?:lazy_debt|lazy_left|percnt_stored)\\s*(?:\\[[^]]*\\]\\s*)?${AS}" | tr '\n' ' ')
    [ -n "$r" ] && other_l="${other_l} $f: $r"
done < <(grep -rlE 'aud_lazy_|aud_percnt_stored' src tools tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | sort)
expect "(c)4 aud_lazy_debt, aud_lazy_left and aud_percnt_stored are assigned nowhere outside am_chipset.c (src/, tools/, tests/, releases/*/tests/)" "${other_l}" ""
expect "(c)5 dmacon is assigned directly only in am_chipset_reset (1); its one other writer is the SET/CLR tail's *target, whose address is taken once, in am_chipset_custom_write" \
    "$(fcount "${CHIP}" "->dmacon\\s*${AS}"; fcount "${CHIP}" '&chipset->dmacon\b' | sed 's/^/addr: /')" "am_chipset_reset 1
addr: am_chipset_custom_write 1"
expect "(c)5 aud_per[...] is assigned only in am_chipset_custom_write (1: the AUDxPER case) and am_chipset_reset (4)" \
    "$(fcount "${CHIP}" "\\baud_per\\s*\\[[^]]*\\]\\s*${AS}")" "am_chipset_custom_write 1
am_chipset_reset 4"
other_d=""
while IFS= read -r f; do
    [ "$f" = "${CHIP}" ] && continue
    r=$(fcount "$f" "(?:->|\\.)(?:dmacon\\s*|aud_state\\s*\\[[^]]*\\]\\s*|aud_per\\s*\\[[^]]*\\]\\s*)${AS}" | tr '\n' ' ')
    [ -n "$r" ] && other_d="${other_d} $f: $r"
done < <(grep -rlE 'dmacon|aud_state|aud_per\b' src tools --include='*.c' --include='*.h' | sort)
expect "(c)5 dmacon, aud_state[...] and aud_per[...] are assigned nowhere in src/ or tools/ outside am_chipset.c" "${other_d}" ""

# ---------------------------------------------------------------- (d)
# Every memcmp/memcpy/fwrite/memset in src/ and tools/: "file function count" with its disposition.
#   Z  a zeroing (memset to 0) of the function's own object before or at init: it reads nothing; am_chipset_init's is O6's init
#   O  an operation on an object that is not a chipset or a machine and does not contain one (the CPU, memory, Paula, bus, Denise,
#      drive, timing, a CIA, a model, a HAL object, a row, a buffer, a file record)
#   E  am_chipset_state_equal's own ranges (O5): the representation fields' bytes skipped, the exact counters through the accessor
#   F  the freestanding implementations of the functions themselves (src/hal/rpi4/freestanding.c)
#   [R0561, 2026-11-15 - ADR-0022 Amendment A1 D7.5 (iii), RATIFIED: two rows of this list changed where they live, because a ratified
#    rule changed them: am_chipset_state_equal's row is restated from 3 to 5 memcmp (R0559's three ranges become four, its second split
#    around cia_a and cia_b, plus the comparison of the two CIAs' exact views, ADR-0022 A1 D5 O6), and one row is added:
#    O8  am_chipset_cia_exact's memcpy of the stored CIA into the caller's copy (ADR-0022 A1 D5 O8) - a CIA, not a chipset.
#    The list is therefore 54 rows. tests/check_cia_lazy_structure.sh (d) carries the same list. Annotated, not deleted.]
#   [R0561's rebase onto main, 2026-12-07 (releases/R0561_Lazy_CIA/docs/rebase_record.txt): R0563 (D-A3.6) had already split the third
#    range around ipl_clock_src (4 memcmp) and R0566 had added the two am_keymap.c rows (59 rows); R0561's two changes compose with them:
#    am_chipset_state_equal 6 memcmp (five ranges plus the CIAs' exact views), and the O8 row - 60 rows.]
#   X  the exporter's state that CONTAINS the machine, zeroed before init (refexport.c rx_run's memset(s, 0, sizeof *s)): harmless
want_d='src/hal/am_disk_io.c am_disk_io_init 1 Z
src/hal/am_input_bridge.c am_input_bridge_init 1 Z
src/hal/am_input_bridge.c process 1 O
src/hal/am_input_port.c am_input_port_boundary 1 O
src/hal/am_input_port.c am_input_port_init 1 Z
src/hal/am_input_port.c am_input_port_push_key 1 O
src/hal/am_input_port.c am_input_port_push_reset 1 O
src/hal/am_input_port.c am_input_port_release_held 1 O
src/hal/am_input_port.c port_take 1 O
src/hal/rpi4/am_disk_menu.c am_disk_menu_counters 1 O
src/hal/rpi4/am_disk_menu.c am_disk_menu_filter_key 1 O
src/hal/rpi4/am_disk_menu.c am_disk_menu_init 1 Z
src/hal/rpi4/freestanding.c - 6 F
src/hal/usbhid/am_keymap.c am_keymap_build 1 O
src/hal/usbhid/am_keymap.c am_keymap_validate 1 Z
src/machine/am_bus.c am_bus_cores_start 4 O
src/machine/am_bus.c am_bus_init 1 Z
src/machine/am_bus.c am_bus_present_start 1 O
src/machine/am_bus.c bus_pres_push_row 1 O
src/machine/am_chipset.c am_chipset_cia_exact 1 O8
src/machine/am_chipset.c am_chipset_init 1 Z
src/machine/am_cia.c am_cia_init 1 Z
src/machine/am_cpu.c am_cpu_init 1 Z
src/machine/am_denise.c am_denise_init 1 Z
src/machine/am_denise.c am_denise_replay 6 O
src/machine/am_denise.c den_sprites 16 O
src/machine/am_drive.c am_drive_init 1 Z
src/machine/am_drive.c synth_sector 1 O
src/machine/am_drive.c synth_track 1 O
src/machine/am_kbd_model.c am_kbd_model_init 1 Z
src/machine/am_kbd_model.c am_kbd_model_reset 1 Z
src/machine/am_machine.c am_chipset_state_equal 6 E
src/machine/am_machine.c am_line_attach 1 O
src/machine/am_memory.c am_memory_init 1 Z
src/machine/am_memory.c am_memory_load_rom 2 O
src/machine/am_paula.c am_paula_init 1 Z
src/machine/am_paula.c am_paula_state_equal 2 O
src/machine/am_pointing_model.c am_pointing_model_init 1 Z
src/machine/am_timing.c am_timing_init 1 Z
tools/oracle/oracle_audio.c ao_audio_run 1 O
tools/oracle/oracle.c ao_compare_field 1 O
tools/oracle/oracle.c ao_frames_run 1 O
tools/oracle/oracle.c ao_rows_open 1 O
tools/oracle/oracle_main.c ob_compare 9 O
tools/oracle/oracle_main.c ob_fold_fields 3 O
tools/oracle/oracle_main.c ob_open 3 O
tools/oracle/oracle_main.c ob_project 7 O
tools/oracle/oracle_progress.c ao_frames_run_range 1 O
tools/oracle/oracle_progress.c ao_progress_run 1 O
tools/oracle/oracle_progress.c rows_equal 1 O
tools/refexport/refexport.c on_barrier 1 O
tools/refexport/refexport.c on_line 1 O
tools/refexport/refexport.c on_sample_raw 1 O
tools/refexport/refexport.c rx_parse_event 2 O
tools/refexport/refexport.c rx_run 8 X
tools/refexport/refexport.c sha256_hex 3 O
tools/refexport/refexport.c write_ppm 1 O
tools/refexport/refexport_main.c main 1 O
tools/refexport/rx_cores.c rx_cores_cfg_default 1 Z
tools/refexport/rx_cores.c rx_cores_start 1 Z
tools/refexport/rx_cores.c rx_watchdog 1 Z'
# [R0563 Gate 3 on ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, D-A3.6): am_chipset_state_equal's third range is split around the
#  wiring pointer ipl_clock_src, as it skips den_rec, so it holds 4 memcmp (was 3), each still an E row (the ranges O5 names). Amended where it lives.]
# [R0566 (ADR-0034 A2, RATIFIED by Francesco 2026-11-22): the portable units moved into src/hal/usbhid/, so am_keymap.c's two memsets enter the sweep; two rows, amended where they live.]
# [R0583 (ADR-0094 D2, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; NP-10.6 (a) names this check): den_sprites' comparator under AM_DENISE_SPR_NEON_SELFTEST (the replay
#  harness's T-REPLAY build only; compiled in no image and no default library) saves, restores and compares Denise's own four sprite arrays around the scalar text and the kernel: 12 memcpy and
#  4 memcmp on Denise's arrays and locals, an O row (the sweep reads the text whatever the #ifdef). One row, amended where it lives (60 rows; 61 after the rebase onto R0561, whose O8 row it joins).]
got_d=""
while IFS= read -r f; do
    r=$(fcount "$f" '\b(?:memcmp|memcpy|fwrite|memset)\s*\(' | sed "s|^|$f |")
    [ -n "$r" ] && got_d="${got_d}${r}
"
done < <(grep -rlE 'memcmp|memcpy|fwrite|memset' src tools --include='*.c' --include='*.h' | sort)
expect "(d) every memcmp/memcpy/fwrite/memset in src/ and tools/ is listed by file and function with its disposition (61 rows since R0583 at its rebase onto R0561, 2026-12-08 (den_sprites' selftest comparator, O, beside R0561's O8); 59 since R0566 (the usbhid keymap's fill (O) and its validation's clear (Z), moved from firmware/, which the sweep did not read); a new hit fails) [R0561, 2026-11-15: one row more, O8, ADR-0022 A1 D7.5 (iii); at its rebase, 2026-12-07: 60 rows]" \
    "$(printf '%s' "${got_d}" | sort)" "$(printf '%s\n' "${want_d}" | awk '{print $1, $2, $3}' | sort)"
# [Amended by ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); spec 9.2: main.c's size assertions gain their
#  AM_EXT_DRIVES arm, 5,099,392 with AM_CORES and 1,524,704 without (file scope, sizeof(am_machine_t) only, no whole-representation operation):
#  five at file scope, was three. Amended where it lives.]
# [R0561's rebase onto main, 2026-12-07: the XD figure without AM_CORES is 1,524,720 since R0561 (ADR-0022 A1 D2); the count of five is unchanged.]
want_s='src/hal/rpi4/main.c - 5
src/machine/am_chipset.c - 1
src/machine/am_chipset.c am_chipset_init 1'
got_s=""
while IFS= read -r f; do
    r=$(fcount "$f" 'sizeof\s*\(?\s*(?:\*\s*)?(?:am_chipset_t|am_machine_t|chipset|machine|g_machine|s->m)\s*\)?(?![\w.\[>-])' | sed "s|^|$f |")
    [ -n "$r" ] && got_s="${got_s}${r}
"
done < <(grep -rlE 'sizeof' src tools --include='*.c' --include='*.h' | sort)
expect "(d) every sizeof of am_chipset_t or am_machine_t (or of *chipset, *machine, g_machine, s->m) in src/ and tools/ is listed: main.c's five size assertions (file scope; R0571: the AM_EXT_DRIVES arm's two), am_chipset.c's assertion that the two representation fields are the struct's last bytes (file scope, O5's premise) and am_chipset_init's memset length [R0561, 2026-11-15, Q4 a: the assertion is restated by ADR-0022 A1 D2 - the four representation fields adjacent, cia_lazy_left the struct's last bytes; the audio pair is no longer last. Annotated, not deleted]" \
    "$(printf '%s' "${got_s}" | sort)" "${want_s}"
# tests/ and releases/*/tests/: comparisons and copies of a whole or prefix chipset or machine, by file and function, with the disposition
want_t='releases/R0498_Audio_Output_Filter/tests/host/test_audio_output_filter.c main memcmp REF
releases/R0528_Presentation/tests/host/test_present_unit.c battery memcmp W(i)
releases/R0528_Presentation/tests/host/test_present_unit.c battery memcpy C
releases/R0529_Disk_Swap_Amiga_Time/tests/host/rom_crossing.c snapshot_restore memcpy C
releases/R0529_Disk_Swap_Amiga_Time/tests/host/rom_crossing.c snapshot_take memcpy C
releases/R0530_Workbench_Hang/tests/host/r0530_common.h machine_equal memcmp REF
releases/R0541_Denise_Core1/tests/host/test_cores_teardown.c main memcpy C
releases/R0562_Core0_HAL/tests/host/test_digest_skip.c run_arm memcpy C
releases/R0563_Eon_Interrupt_Sampling/tests/host/test_ipl_write_latency.c chipset_equal memcmp REF
releases/R0563_Eon_Interrupt_Sampling/tests/host/test_ipl_write_latency.c machine_state_equal memcmp REF
releases/R0563_Eon_Interrupt_Sampling/tests/host/test_ipl_write_latency.c teq memcmp W(i)
releases/R0563_Eon_Interrupt_Sampling/tests/host/test_ipl_write_latency.c teq memcpy C
tests/machine/test_denise_collisions.c test_group9_invariance memcmp REF
tests/machine/test_denise_collisions.c test_group9_invariance memcmp REF
tests/machine/test_denise_collisions.c test_group9_invariance memcpy REF
tests/machine/test_disk_fifo.c test_the_serializer_clock memcmp W(i)
tests/machine/test_disk_fifo.c test_the_serializer_clock memcpy C
tests/machine/test_disk_fifo.c test_the_serializer_clock memcpy C
tests/machine/test_timing_master_clock.c test_machine_step_is_one_instruction memcmp (iii)
tests/machine/test_timing_master_clock.c test_machine_step_is_one_instruction memcpy C'
# (REF: test_denise_collisions and test_audio_output_filter link aminds_reference; r0530_common.h's memcmp is its Frozen Reference
#  branch, its machine branch compares through am_chipset_state_equal, O5. W(i): test_present_unit's battery and test_disk_fifo's
#  "a query mutates nothing" compare one machine before and after calls that run no colour clock. (iii): test_timing_master_clock's
#  prefix up to offsetof(am_chipset_t, clxdat) compares one machine before and after 100 NOP steps that write no audio register.)
# (Stack of R0559 and R0562 A: C, the second R0562 row: test_digest_skip.c's run_arm copies the chipset into the arm's snapshot; its comparison goes
#  through am_chipset_state_equal on copies (O5), so no whole-chipset memcmp stands in it. The row is R0562's test, added by the stacking.)
# [R0563 / ADR-0023 Amendment A2 (RATIFIED by Francesco 2026-11-18): test_ipl_write_latency.c adds four rows, amended where they live. REF:
#  chipset_equal's and machine_state_equal's memcmp are their Frozen Reference branches (#else of R0563_HAVE_PAULA, r0530_common.h's
#  pattern); the machine branches compare through am_chipset_state_equal (O5). W(i): T-EQ's memcmp compares one chipset before and after
#  three am_chipset_ipl_at calls, which run no colour clock (the purity check, M12). C: T-EQ's memcpy is that check's whole-object copy.]
OPSPL='my %buf; my @order;
while (<STDIN>) { chomp; my ($fn,$t)=split /\t/,$_,2; next if $t =~ /^\s*#/; push @order,$fn unless exists $buf{$fn}; $buf{$fn}.=" ".$t; }
for my $fn (@order) { my $b=$buf{$fn};
  while ($b =~ /\b(memcmp|memcpy|fwrite)\s*\(((?:[^()]|\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\))*)\)/g) { my ($op,$a)=($1,$2);
    if ($a =~ /(?:\.|->)chipset\s*(?:,|$)|offsetof\s*\(\s*am_(?:chipset|machine)_t|sizeof\s*\(?\s*(?:am_chipset_t|am_machine_t)\b|sizeof\s*\(?\s*\*?\s*(?:m|M|g_m|g_a|g_b|g_machine|machine|COPY|snap_m|chipset_before)\s*\)?\s*$/) { print "$ENV{F} $fn $op\n"; } } }'
got_t=""
while IFS= read -r f; do
    r=$(strip "$f" | perl -e "${FNPL}" | F="$f" perl -e "${OPSPL}")
    [ -n "$r" ] && got_t="${got_t}${r}
"
done < <(grep -rlE 'memcmp|memcpy|fwrite' tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | grep -v '/frozen/' | sort)
expect "(d) every comparison or copy of a whole or prefix chipset or machine in tests/ and releases/*/tests/ is listed with its disposition (20 rows: REF, W(i), C, (iii); a new hit fails)" \
    "$(printf '%s' "${got_t}" | sort)" "$(printf '%s\n' "${want_t}" | awk '{print $1, $2, $3}' | sort)"

if [ "${FAIL}" -eq 0 ]; then echo "R0559 AUDIO LAZY STRUCTURE: PASS"; else echo "R0559 AUDIO LAZY STRUCTURE: FAIL"; fi
exit "${FAIL}"
