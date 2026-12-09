#!/usr/bin/env bash
#
# check_cia_lazy_structure.sh
#
# R0561 - THE CLOSED SET OF OBSERVATION POINTS OF THE CIAs' DEFERRED E TICKS
# (ADR-0022 Amendment A1 D6, RATIFIED by Francesco 2026-11-15: "R0561:
# ratifico; Q1 a; Q2 a; Q3 b; Q4 a"), in the counted-set idiom of
# tests/check_audio_lazy_structure.sh (R0559) and check_drive_event_closure.sh.
#
# WHAT THIS GUARDS. A1 defers the pair's E tick on every E clock on which no
# ENABLED source can underflow: cia_a and cia_b, as stored, are exact only
# together with cia_lazy_debt, and every observer must read them through
# am_chipset_cia_exact (O8) or after a payment. The design is exact because
# the places that read a deferred quantity, pay the debt, or change the
# horizon's premises are SMALL AND CLOSED (D5, O1-O8). That is a property of
# WHERE CODE SITS; no test that runs the machine can assert it, so it is
# checked here, at the four levels D6 names:
#
#   (a) WHO MAY NAME THE DEFERRED QUANTITY. The deferred members of am_cia_t
#       (ta, tb, cra, crb, icr_data, icr_mask) are named in src/ only in
#       am_cia.c, by the functions D6 (a) lists (each count stated; the
#       serial seam names cra once, its SPMODE bit only), and in am_machine.c
#       only in hash_cia (the timer members only in hash_cia_timer);
#       cia_lazy_debt / cia_lazy_left only in am_chipset.c's am_chipset_tick,
#       cia_lazy_pay, cia_lazy_arm, am_chipset_cia_exact (the debt only),
#       am_chipset_reset and the file-scope tail _Static_assert, in the
#       header's two declarations, and in R0561's three tests (pinned by
#       name); am_chipset_state_equal names neither, and its offsetof/sizeof
#       name cia_a once and cia_b twice; cia_a and cia_b are named in src/ and
#       tools/ only by D6 (a)'s allow-list, each function by a stated count;
#       in tests/ and releases/*/tests/ no suite reads a deferred field of a
#       chipset's CIA directly or calls a CIA reader or writer on one, but the
#       pinned instances below; am_chipset_tick is ONE function, and in its
#       evaluated branch no mention of cia_lazy_debt precedes cia_lazy_pay(.
#   (b) WHO MAY CALL THE READERS, AND HOW OFTEN (over src/ and tools/):
#       am_cia_e_tick( three times (am_chipset_tick's evaluated branch twice,
#       am_cia_advance once); am_cia_advance( three (cia_lazy_pay twice,
#       am_chipset_cia_exact once); am_cia_horizon( twice (cia_lazy_arm);
#       cia_lazy_pay( at three sites in three functions, before the access;
#       cia_lazy_arm( at two, after the access; am_cia_read( and am_cia_write(
#       once each (the chipset entries); am_chipset_cia_read( and _write( once
#       each, from am_memory.c, with an index; am_chipset_cia_exact( at five
#       textual sites in three functions (state_equal: one loop over `which`,
#       its body calling it for a and for b; line_barrier: unrolled, CIA-A
#       then CIA-B; the drive's pins: once, CIA-B); am_cia_tod_tick( twice;
#       am_chipset_tick( once, from enter_one_cck; am_cia_port_b_pin( from
#       am_chipset_disk_sense (PB3) and am_chipset_disk_drive_pins (on the
#       exact copy) only.
#   (c) WHO MAY WRITE THE HORIZON'S PREMISES, by member name through either
#       spelling, by function: icr_mask, cra/crb, the counters, the latches
#       (am_cia.c), and cia_lazy_debt / cia_lazy_left (am_chipset.c); none of
#       them anywhere else in src/, tools/, tests/ or releases/*/tests/ (the
#       one admitted test write, test_esync_access.c's negative control, is
#       pinned under (a)).
#   (d) WHOLE-REPRESENTATION OPERATIONS. R0559's list, EXTENDED, not
#       restarted: every memcmp(, memcpy(, fwrite( and memset( in src/ (hal
#       included) and tools/, by file and function, with its disposition (a
#       new row for am_chipset_cia_exact's memcpy, O8; am_chipset_state_equal
#       restated at five memcmp: the four ranges and the CIA views); every
#       whole-object sizeof of the chipset or the machine; in tests/ and
#       releases/*/tests/ every comparison or copy of a whole or prefix
#       chipset or machine, with one disposition each, the CIA's added: REF,
#       W(i), C, (i), (ii) and (iii-CIA) - "no CIA timer started after reset,
#       so the stored CIAs equal the exact ones (am_cia_advance on stopped
#       timers with both pulses 0 is the identity) and the two fields lie
#       after the prefix" - which must never be read as "the fields are 0".
#       (The hash classification, D6 (d), is tests/check_hash_coverage.sh's
#       clause (8).)
#
# EVERY COUNT IS STATED HERE AS A NUMBER, so that a change is a visible diff
# of this file; WHAT IS COUNTED is said for the form Gate 3 wrote (call sites
# by function; a loop is counted as its textual call sites). COMMENTS ARE
# STRIPPED BEFORE EVERY GREP (cc -fpreprocessed -dD -E), and a missing
# stripper FAILS LOUDLY (R0387's rule). String literals are NOT stripped: a
# name inside a message counts (the tail assertion's message names the four
# fields, and its counts say so). Functions are attributed by the brace-depth
# parser of check_audio_lazy_structure.sh, reproduced here unchanged.
#
# WHAT IT CANNOT SEE, NAMED (D6): a function pointer or a macro that hides a
# call; whole-struct operations spelled through a void * or a struct
# assignment; a write by code that is not C; a read of a deferred field AFTER
# the payment but in the wrong order inside an allowed function other than
# am_chipset_tick; in tests/, a chipset CIA reached through an alias pointer
# (am_cia_t *p = &m.chipset.cia_a; p->ta.counter) or a comparison under a
# name the operand pattern does not recognise. The behavioural proofs (T2,
# the per-line hash, T5) are the second line for these, and the check's own
# mutants (releases/R0561_Lazy_CIA/tests/host/mutate_structure_r0561.sh) show
# what it does see.
#
# R0561_CHECK_ROOT, when set, is the tree checked (the mutant runner's copy).

set -u
ROOT="${R0561_CHECK_ROOT:-$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)}"
STRIP_CC="${CC:-cc}"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
cd "${ROOT}" || { echo "  [FAIL] cannot enter ${ROOT}"; exit 1; }
CIA="src/machine/am_cia.c"; CHIP="src/machine/am_chipset.c"; MACH="src/machine/am_machine.c"; MEM="src/machine/am_memory.c"
BUS="src/machine/am_bus.c"; HDR="include/aminds/am_chipset.h"; CIAH="include/aminds/am_cia.h"
R61="releases/R0561_Lazy_CIA/tests/host"

echo "R0561 CIA lazy E-tick structural check (ADR-0022 Amendment A1 D6)"

strip() { "${STRIP_CC}" -fpreprocessed -dD -E "$1" 2>/dev/null; }
for f in "${CIA}" "${CHIP}" "${MACH}" "${MEM}" "${BUS}" "${HDR}" "${CIAH}"; do
    if [ -z "$(strip "$f")" ]; then
        echo "  [FAIL] could not strip comments from $f with '${STRIP_CC} -fpreprocessed -dD -E' - the check cannot run,"
        echo "         and is reported as failed rather than silently skipped"
        exit 1
    fi
done

# The brace-depth parser (check_audio_lazy_structure.sh's, unchanged): stripped C on stdin, "function<TAB>text" per line on stdout
# ("-" at file scope, "<scope>" inside a brace at file scope that is not a function body: a struct, an initializer).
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
fcount() {   # fcount <file> <perl-regex>: "function count" lines, sorted, preprocessor lines skipped
    annot "$1" | RE="$2" perl -ne 'my ($f,$t)=split /\t/,$_,2; next if $t =~ /^\s*#/; my $re=$ENV{RE}; my $n=0; $n++ while $t =~ /$re/g; $c{$f}+=$n if $n;
        END { print "$_ $c{$_}\n" for sort keys %c }'
}
fbody() { annot "$1" | awk -F'\t' -v f="$2" '$1 == f && $2 !~ /^[ \t]*#/ { sub(/^[^\t]*\t/, ""); printf "%s ", $0 }'; }   # the stripper's line markers dropped
expect() {   # expect <label> <got> <want>
    if [ "$2" = "$3" ]; then pass "$1"; else fail "$1"; echo "         found:    $(printf '%s' "$2" | tr '\n' ';')"; echo "         expected: $(printf '%s' "$3" | tr '\n' ';')"; fi
}
calls_only() {   # calls_only <file> <name>: per-function count of NAME( that is not its definition or a prototype
    annot "$1" | NAME="$2" perl -ne 'my ($f,$t)=split /\t/,$_,2; next if $t =~ /^\s*#/; my $n=$ENV{NAME};
        if ($f eq "-" && $t =~ /^\s*(?:static\s+)?(?:inline\s+)?(?:void|int|am_status_t|uint8_t|uint16_t|uint32_t)\s+\**\s*$n\s*\(/) { next }
        my $k=0; $k++ while $t =~ /(?<![\w])$n\s*\(/g; $c{$f}+=$k if $k; END { print "$_ $c{$_}\n" for sort keys %c }'
}
calls_tree() {   # calls_tree <name>: "file:function count" over src/ and tools/
    local f r out=""
    while IFS= read -r f; do
        r=$(calls_only "$f" "$1" | sed "s|^|$f:|" | tr '\n' ' ')
        out="${out}${r}"
    done < <(grep -rlE "\\b$1\\s*\\(" src tools --include='*.c' --include='*.h' 2>/dev/null | sort)
    printf '%s' "${out}"
}

# ---------------------------------------------------------------- (a)
DEF='(?:->|\.)(?:ta|tb|cra|crb|icr_data|icr_mask)\b'
# [R0561's rebase onto main, 2026-12-07 (ADR-0022 A2, R0565, A2.5: "re-check ... check_cia_lazy_structure.sh against am_cia_e_tick's new
#  output-mode block"): am_cia_horizon 12 -> 13, its third Timer A condition naming icr_mask (SP) once; the output mode's two fields are
#  deferred quantities too (moved by a Timer A underflow inside am_cia_e_tick) and have their own clause below. Was 12.]
# [R0561's rebase, 2026-12-07, the same dependency: am_cia_write 24 -> 26, R0565's two reads of cra's SPMODE bit in the CRA and SDR cases
#  (A2.2: an SDR write starts a transmission only with SPMODE = 1; A2.4 / CC-44: SPMODE 1 -> 0 abandons it). SPMODE is a register-only
#  bit; am_cia_write is reached only through am_chipset_cia_write, which pays before and re-arms after (O3). Was 24.]
want_a_cia='am_cia_advance 16
am_cia_e_tick 9
am_cia_horizon 13
am_cia_init 2
am_cia_read 10
am_cia_serial_input 1
am_cia_write 26
icr_raise 4
prb_read 8
timer_started 4
timer_step 6
timer_write_high 2'
expect "(a) am_cia.c names the deferred members (ta, tb, cra, crb, icr_data, icr_mask) only in its twelve functions of D6 (a), by count: am_cia_advance 16, am_cia_e_tick 9, am_cia_horizon 13, am_cia_init 2, am_cia_read 10, am_cia_serial_input 1, am_cia_write 26, icr_raise 4, prb_read 8, timer_started 4, timer_step 6, timer_write_high 2" \
    "$(fcount "${CIA}" "${DEF}")" "${want_a_cia}"
# [R0561's rebase onto main, 2026-12-07 (ADR-0022 A2, R0565): THE OUTPUT MODE'S TWO FIELDS, sdr_out_left and sdr_out_pending, are moved by a
#  Timer A underflow inside am_cia_e_tick, so the stored ones are deferred like the timers; they are named in src/ and tools/ only in am_cia.c
#  (am_cia_e_tick 6: the count, SP, the pending reload; am_cia_write 5: the SDR case's start or pending, CC-44's abandon; am_cia_horizon 1:
#  the transmission that makes Timer A's underflow a horizon tick) and in am_machine.c's hash_cia (2, on the exact copies line_barrier passes).]
SDRO='(?:->|\.)(?:sdr_out_left|sdr_out_pending)\b'
expect "(a) am_cia.c names sdr_out_left / sdr_out_pending only in am_cia_e_tick (6), am_cia_write (5) and am_cia_horizon (1)" \
    "$(fcount "${CIA}" "${SDRO}")" "am_cia_e_tick 6
am_cia_horizon 1
am_cia_write 5"
other_sdro=""
while IFS= read -r f; do
    case "$f" in "${CIA}") continue;; esac
    r=$(fcount "$f" "${SDRO}" | tr '\n' ' ')
    [ -n "$r" ] && other_sdro="${other_sdro} $f: $r"
done < <(grep -rlE 'sdr_out_(left|pending)' src tools --include='*.c' --include='*.h' 2>/dev/null | sort)
expect "(a) outside am_cia.c, src/ and tools/ name sdr_out_left / sdr_out_pending only in am_machine.c's hash_cia (2)" "${other_sdro}" " src/machine/am_machine.c: hash_cia 2 "
si=$(fbody "${CIA}" am_cia_serial_input)
expect "(a) am_cia_serial_input names cra once, and only its SPMODE bit (the literal AM_CIA_CRA_SPMODE; no underflow writes bit 6)" \
    "$(printf '%s' "${si}" | perl -ne 'my $n=0; $n++ while /\(cia->cra & AM_CIA_CRA_SPMODE\)/g; print $n')" "1"
expect "(a) am_machine.c names the deferred members only in hash_cia (6)" "$(fcount "${MACH}" "${DEF}")" "hash_cia 6"
expect "(a) am_machine.c names the timer members (counter, pb_pulse, pb_toggle) only in hash_cia_timer (3)" \
    "$(fcount "${MACH}" '(?:->|\.)(?:counter|pb_pulse|pb_toggle)\b')" "hash_cia_timer 3"
other_def=""
while IFS= read -r f; do
    case "$f" in "${CIA}"|"${MACH}") continue;; esac
    r=$(fcount "$f" "${DEF}" | tr '\n' ' ')
    [ -n "$r" ] && other_def="${other_def} $f: $r"
done < <(grep -rlE '(->|\.)(ta|tb|cra|crb|icr_data|icr_mask)\b' src tools --include='*.c' --include='*.h' 2>/dev/null | sort)
expect "(a) no other file in src/ or tools/ names a deferred member of am_cia_t" "${other_def}" ""
want_a_lazy='- 6
am_chipset_cia_exact 1
am_chipset_reset 2
am_chipset_tick 3
cia_lazy_arm 1
cia_lazy_pay 4'
expect "(a) am_chipset.c names cia_lazy_debt / cia_lazy_left only at file scope (6: the tail _Static_assert, four in its conditions and two in its message), in am_chipset_cia_exact (1), am_chipset_reset (2), am_chipset_tick (3), cia_lazy_arm (1) and cia_lazy_pay (4); am_chipset_init by its memset only" \
    "$(fcount "${CHIP}" '\bcia_lazy_(?:debt|left)\b')" "${want_a_lazy}"
expect "(a) am_chipset_cia_exact names the debt only, never cia_lazy_left" "$(fcount "${CHIP}" '\bcia_lazy_left\b' | grep '^am_chipset_cia_exact ' || true)" ""
expect "(a) include/aminds/am_chipset.h names each of the two fields once, in the struct declaration" "$(fcount "${HDR}" '\bcia_lazy_(?:debt|left)\b')" "<scope> 2"
elsewhere=""
while IFS= read -r f; do
    case "$f" in "${CHIP}"|"${HDR}") continue;; esac
    n=$(strip "$f" | grep -oE 'cia_lazy_(debt|left)' | wc -l)
    [ "${n}" -gt 0 ] && elsewhere="${elsewhere} $f($n)"
done < <(grep -rlE 'cia_lazy_(debt|left)' src include tools tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | sort)
expect "(a) cia_lazy_debt / cia_lazy_left are named nowhere else in src/, include/, tools/, tests/ or releases/*/tests/ but R0561's three tests, which assert the invariants (test_cia_lazy_barrier 3, test_cia_lazy_diff 4, test_cia_lazy_equal 16)" \
    "${elsewhere}" " ${R61}/test_cia_lazy_barrier.c(3) ${R61}/test_cia_lazy_diff.c(4) ${R61}/test_cia_lazy_equal.c(16)"
expect "(a) am_chipset_state_equal names neither cia_lazy field (O6: nothing after aud_lazy_debt is compared)" "$(fcount "${MACH}" '\bcia_lazy_')" ""
expect "(a) am_chipset_state_equal's offsetof/sizeof name cia_a once and cia_b twice (the split of R0559's second range)" \
    "$(fcount "${MACH}" 'offsetof\s*\(\s*am_chipset_t\s*,\s*cia_a\s*\)'; fcount "${MACH}" '(?:offsetof\s*\(\s*am_chipset_t\s*,\s*cia_b\s*\)|sizeof\s*\(\s*a->cia_b\s*\))' | sed 's/^/b: /')" \
    "am_chipset_state_equal 1
b: am_chipset_state_equal 2"
want_a_ab='src/hal/rpi4/guest.c guest_run_kickstart 2
src/hal/rpi4/main.c ks_on_start 1
src/machine/am_chipset.c am_chipset_cia_exact 2
src/machine/am_chipset.c am_chipset_cia_read 2
src/machine/am_chipset.c am_chipset_cia_write 2
src/machine/am_chipset.c am_chipset_custom_write 2
src/machine/am_chipset.c am_chipset_disk_index 1
src/machine/am_chipset.c am_chipset_disk_sense 2
src/machine/am_chipset.c am_chipset_fire_pins 1
src/machine/am_chipset.c am_chipset_init 2
src/machine/am_chipset.c am_chipset_reset 2
src/machine/am_chipset.c am_chipset_tick 8
src/machine/am_chipset.c cia_lazy_arm 2
src/machine/am_chipset.c cia_lazy_pay 2
src/machine/am_machine.c am_chipset_state_equal 3
src/machine/am_machine.c machine_step 1
src/machine/am_memory.c timed_byte_write 1
tools/refexport/refexport.c rx_run 1'
got_a_ab=""
while IFS= read -r f; do
    r=$(fcount "$f" '\bcia_[ab]\b' | sed "s|^|$f |")
    [ -n "$r" ] && got_a_ab="${got_a_ab}${r}
"
done < <(grep -rlE '\bcia_[ab]\b' src tools --include='*.c' 2>/dev/null | sort)
expect "(a) cia_a / cia_b are named in src/ and tools/ (.c) only by D6 (a)'s allow-list, by function (18 rows: the entries, the payment and the horizon, init, reset, the INTREQ write tail, the disk sense, the index, the fire pins, the tick's CIA block, TOD and latch, state_equal, the RESET instruction's overlay read, the memory's overlay read, the LED, the two keyboard binds); line_barrier, the drive's pins and cia_for_cycle name neither" \
    "$(printf '%s' "${got_a_ab}" | sort)" "${want_a_ab}"
expect "(a) include/aminds/am_chipset.h names cia_a and cia_b once each, in the struct declaration" "$(fcount "${HDR}" '\bcia_[ab]\b')" "<scope> 2"
# the struct's tail (A1 D2): the four representation fields, adjacent, last - in the declaration and in the file-scope assertion that pins it
tail4=$(strip "${HDR}" | grep -v '^[[:space:]]*#' | tr '\n' ' ' | perl -ne 'my $n=0; $n++ while /uint32_t aud_lazy_debt;\s*uint32_t aud_lazy_left;\s*uint32_t cia_lazy_debt;\s*uint32_t cia_lazy_left;\s*\} am_chipset_t;/g; print $n')
expect "(a) the header declares aud_lazy_debt, aud_lazy_left, cia_lazy_debt, cia_lazy_left as am_chipset_t's last four members, adjacent, in that order (A1 D2)" "${tail4}" "1"
sa=$(strip "${CHIP}" | grep -v '^[[:space:]]*#' | tr '\n' ' ' | perl -ne 'my $n=0; $n++ while /_Static_assert\(offsetof\(am_chipset_t, aud_lazy_left\) == offsetof\(am_chipset_t, aud_lazy_debt\) \+ sizeof\(uint32_t\)\s*&& offsetof\(am_chipset_t, cia_lazy_debt\) == offsetof\(am_chipset_t, aud_lazy_left\) \+ sizeof\(uint32_t\)\s*&& offsetof\(am_chipset_t, cia_lazy_left\) == offsetof\(am_chipset_t, cia_lazy_debt\) \+ sizeof\(uint32_t\)\s*&& offsetof\(am_chipset_t, cia_lazy_left\) \+ sizeof\(uint32_t\) == sizeof\(am_chipset_t\),/g; print $n')
expect "(a) am_chipset.c's file-scope _Static_assert pins the four fields' adjacency and that cia_lazy_left ends the struct (R0559's, restated by A1 D2)" "${sa}" "1"
split=$(annot "${CHIP}" | awk -F'\t' '{print $1}' | sort -u | grep -E '^am_chipset_tick.' | tr '\n' ' ')
expect "(a) am_chipset_tick is one function: no function am_chipset_tick_* exists in am_chipset.c" "${split}" ""
ct=$(fbody "${CHIP}" am_chipset_tick)
pre=$(printf '%s' "${ct}" | perl -ne 'my $i=index($_,"cia_lazy_pay("); if ($i<0) { print "no pay"; exit } my $e=rindex(substr($_,0,$i),"else {"); if ($e<0) { print "no evaluated branch"; exit } print((index(substr($_,$e,$i-$e),"cia_lazy_debt")<0) ? "clean" : "debt named before the pay")')
expect "(a) in am_chipset_tick's evaluated branch no mention of cia_lazy_debt precedes the cia_lazy_pay( call" "${pre}" "clean"
# the tests: no suite reads a deferred field of a chipset's CIA directly (P1) or calls a CIA reader or writer on one (P2), but the pinned
P1='cia_[ab]\s*(?:\.|->)\s*(?:(?:ta|tb)\b(?!\s*\.\s*latch)|cra\b|crb\b|icr_data\b)'
P2='am_cia_(?:read|write|e_tick|advance)\s*\(\s*&?\s*[\w.>-]*?(?:\.|->)cia_[ab]\b|am_cia_port_b_pin\s*\(\s*&?\s*[\w.>-]*?(?:\.|->)cia_[ab]\s*,\s*[67]u?\s*\)'
got_t=""
while IFS= read -r f; do
    r=$( { fcount "$f" "${P1}" | sed 's/^/P1 /'; fcount "$f" "${P2}" | sed 's/^/P2 /'; } | sed "s|^|$f |")
    [ -n "$r" ] && got_t="${got_t}${r}
"
done < <(grep -rlE 'cia_[ab]' tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | grep -v '/frozen/' | sort)
# The pinned instances, each with its disposition:
#   test_esync_access.c's negative control - the ONE admitted representation WRITE (identical histories, identical debts, Timer A
#     stopped: the stored counter is the exact one; annotated where it lives);
#   R0498's test_audio_output_filter.c - REF: it links aminds_reference, which has no deferred state (DDRA/PRA writes);
#   (R0561's M15 test writes the unchanged machine's CIAs directly in its R0561_PRE_A1 branch, inside a #define: preprocessor
#   lines are not read by this check, a blind spot named; its A1 branch goes through am_chipset_cia_write.)
want_t="releases/R0498_Audio_Output_Filter/tests/host/test_audio_output_filter.c P2 set_led 2
tests/machine/test_esync_access.c P1 test_determinism 2"
expect "(a) in tests/ and releases/*/tests/ no suite reads a chipset CIA's deferred field directly or calls a CIA reader or writer on a chipset's CIA, but two pinned instances (test_esync_access's negative-control write in test_determinism, R0498's REF suite's set_led); bare-am_cia_t suites never name a chipset" \
    "$(printf '%s' "${got_t}" | sort)" "${want_t}"
# [R0561's rebase onto main, 2026-12-07: two suites main gained since R0561's Gate 3, each read: R0565's test_games_b_cia_output.c drives a
#  BARE am_cia_t through am_cia_e_tick (T-B1..T-B6, T-B9, T-B10, T-B12) and its machine half (T-B7, T-B11) goes through the chipset's
#  entries in the machine tree (amended where it lives, R0561's T1 practice); R0580's test_right_edge_quiet.c is a fourth single-TU harness
#  that compiles the Frozen Reference's am_chipset.c and STUBS am_cia_e_tick with a trap (no deferred state). Was five names.]
want_bare="releases/R0443_Denise_Collision_LUT/tests/host/test_collision_lut.c
releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c
releases/R0484_Denise_Serializer_Step/tests/host/test_denise_serializer_step.c
releases/R0561_Lazy_CIA/tests/host/test_cia_lazy_diff.c
releases/R0565_Games_Corrections/tests/host/test_games_b_cia_output.c
releases/R0580_Right_Edge/tests/host/test_right_edge_quiet.c
tests/machine/test_cia_core.c"
got_bare=$(for f in $(grep -rlE '\bam_cia_(e_tick|advance)\s*\(' tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | grep -v '/frozen/' | sort); do
    [ -n "$(calls_only "$f" am_cia_e_tick; calls_only "$f" am_cia_advance)" ] && echo "$f"; done)
expect "(a) the suites that name am_cia_e_tick / am_cia_advance as a call or a stub are pinned by name: test_cia_core.c (a bare am_cia_t), R0561's T2 harness (its independent H steps a COPY of the exact CIA), R0565's B suite (a bare am_cia_t; its machine half through the chipset's entries), and the four single-TU harnesses that compile the Frozen Reference's am_chipset.c and STUB am_cia_e_tick (R0443, R0445, R0484, R0580: no deferred state)" \
    "${got_bare}" "${want_bare}"

# ---------------------------------------------------------------- (b)
expect "(b) am_cia_e_tick( is called three times in src/ and tools/: am_chipset_tick's evaluated branch (2) and am_cia_advance (1)" \
    "$(calls_tree am_cia_e_tick)" "src/machine/am_chipset.c:am_chipset_tick 2 src/machine/am_cia.c:am_cia_advance 1 "
expect "(b) am_cia_e_tick, am_cia_advance and am_cia_horizon are each defined once, in am_cia.c" \
    "$(strip "${CIA}" | grep -cE '^am_status_t am_cia_e_tick\(am_cia_t \*cia\)$') $(strip "${CIA}" | grep -cE '^void am_cia_advance\(am_cia_t \*cia, uint32_t n\)$') $(strip "${CIA}" | grep -cE '^uint32_t am_cia_horizon\(const am_cia_t \*cia\)$')" "1 1 1"
expect "(b) am_cia_advance( is called three times: cia_lazy_pay (2) and am_chipset_cia_exact (1)" \
    "$(calls_tree am_cia_advance)" "src/machine/am_chipset.c:am_chipset_cia_exact 1 src/machine/am_chipset.c:cia_lazy_pay 2 "
expect "(b) am_cia_horizon( is called twice, from cia_lazy_arm" "$(calls_tree am_cia_horizon)" "src/machine/am_chipset.c:cia_lazy_arm 2 "
expect "(b) cia_lazy_pay( is called at exactly three sites in three functions: am_chipset_tick, am_chipset_cia_read, am_chipset_cia_write" \
    "$(calls_tree cia_lazy_pay)" "src/machine/am_chipset.c:am_chipset_cia_read 1 src/machine/am_chipset.c:am_chipset_cia_write 1 src/machine/am_chipset.c:am_chipset_tick 1 "
expect "(b) cia_lazy_pay and cia_lazy_arm are static, defined once each, with no prototype" \
    "$(strip "${CHIP}" | grep -cE '^static void cia_lazy_pay\(am_chipset_t \*chipset\)$') $(strip "${CHIP}" | grep -cE '^static void cia_lazy_arm\(am_chipset_t \*chipset\)$') $(strip "${CHIP}" | grep -cE 'cia_lazy_(pay|arm)\(am_chipset_t \*chipset\);')" "1 1 0"
expect "(b) cia_lazy_arm( is called at two sites: am_chipset_tick and am_chipset_cia_write" \
    "$(calls_tree cia_lazy_arm)" "src/machine/am_chipset.c:am_chipset_cia_write 1 src/machine/am_chipset.c:am_chipset_tick 1 "
evb=$(printf '%s' "${ct}" | perl -ne 'my $n=0; $n++ while /if \(chipset->cia_lazy_left != 0u\) \{\s*chipset->cia_lazy_left--;\s*chipset->cia_lazy_debt\+\+;\s*\} else \{\s*cia_lazy_pay\(chipset\);\s*\(void\)am_cia_e_tick\(&chipset->cia_a\);\s*\(void\)am_cia_e_tick\(&chipset->cia_b\);\s*cia_lazy_arm\(chipset\);\s*\}/g; print $n')
expect "(b) am_chipset_tick's E clock: a pure tick moves one from left to debt; the evaluated one is pay, the two reference ticks, arm, in that order (D3)" "${evb}" "1"
seq_rd=$(fbody "${CHIP}" am_chipset_cia_read | perl -ne 'my $n=0; $n++ while /cia_lazy_pay\(chipset\);\s*return am_cia_read\(\(which == 0u\) \? &chipset->cia_a : &chipset->cia_b, reg, out\);/g; print $n')
expect "(b) am_chipset_cia_read: the payment, then am_cia_read on that chipset's own CIA (O2)" "${seq_rd}" "1"
seq_wr=$(fbody "${CHIP}" am_chipset_cia_write | perl -ne 'my $n=0; $n++ while /cia_lazy_pay\(chipset\);\s*status = am_cia_write\(\(which == 0u\) \? &chipset->cia_a : &chipset->cia_b, reg, value\);\s*cia_lazy_arm\(chipset\);\s*return status;/g; print $n')
expect "(b) am_chipset_cia_write: the payment, then am_cia_write, then the re-arm, then its status (O3)" "${seq_wr}" "1"
expect "(b) am_cia_read( is called once in src/ and tools/, from am_chipset_cia_read" "$(calls_tree am_cia_read)" "src/machine/am_chipset.c:am_chipset_cia_read 1 "
expect "(b) am_cia_write( is called once in src/ and tools/, from am_chipset_cia_write" "$(calls_tree am_cia_write)" "src/machine/am_chipset.c:am_chipset_cia_write 1 "
expect "(b) am_chipset_cia_read( is called once, from am_memory.c's timed_byte_read" "$(calls_tree am_chipset_cia_read)" "src/machine/am_memory.c:timed_byte_read 1 "
expect "(b) am_chipset_cia_write( is called once, from am_memory.c's timed_byte_write" "$(calls_tree am_chipset_cia_write)" "src/machine/am_memory.c:timed_byte_write 1 "
idx=$(strip "${MEM}" | tr '\n' ' ' | perl -ne 'my $n=0; $n++ while /am_chipset_cia_(?:read|write)\(memory->chipset, \(unsigned\)cia, reg, (?:&value|value)\)/g; print $n')
expect "(b) am_memory.c passes an INDEX to both entries ((unsigned)cia, from cia_for_cycle), never a CIA pointer" "${idx}" "2"
expect "(b) the entries take an index (unsigned which), not an am_cia_t pointer (the header's three declarations)" \
    "$(strip "${HDR}" | tr '\n' ' ' | perl -ne 'my $n=0; $n++ while /am_status_t am_chipset_cia_read\(am_chipset_t \*chipset, unsigned which, uint8_t reg, uint8_t \*out\);|am_status_t am_chipset_cia_write\(am_chipset_t \*chipset, unsigned which, uint8_t reg, uint8_t value\);|am_status_t am_chipset_cia_exact\(const am_chipset_t \*chipset, unsigned which, am_cia_t \*out\);/g; print $n')" "3"
expect "(b) cia_for_cycle returns an int index and names no CIA" \
    "$(strip "${MEM}" | grep -cE '^static int cia_for_cycle\(const am_memory_t \*memory, uint32_t masked,$') $(fcount "${MEM}" '\bcia_[ab]\b' | grep -c '^cia_for_cycle ' || true)" "1 0"
expect "(b) am_chipset_cia_exact( is called at five textual sites in three functions: am_chipset_disk_drive_pins 1, line_barrier 2, am_chipset_state_equal 2" \
    "$(calls_tree am_chipset_cia_exact)" "src/machine/am_chipset.c:am_chipset_disk_drive_pins 1 src/machine/am_machine.c:am_chipset_state_equal 2 src/machine/am_machine.c:line_barrier 2 "
lb=$(fbody "${MACH}" line_barrier)
expect "(b) line_barrier's two calls are UNROLLED, CIA-A then CIA-B, into two locals" \
    "$(printf '%s' "${lb}" | perl -ne 'my $n=0; $n++ while /\(void\)am_chipset_cia_exact\(cs, 0u, &cia_a_exact\);\s*\(void\)am_chipset_cia_exact\(cs, 1u, &cia_b_exact\);/g; print $n')" "1"
se=$(fbody "${MACH}" am_chipset_state_equal)
expect "(b) am_chipset_state_equal's two calls are ONE LOOP over which (0..1), whose body calls it for a and for b and compares the two views" \
    "$(printf '%s' "${se}" | perl -ne 'my $n=0; $n++ while /for \(which = 0u; which < 2u; which\+\+\) \{\s*am_cia_t xa;\s*am_cia_t xb;\s*if \(am_chipset_cia_exact\(a, which, &xa\) != AM_OK \|\| am_chipset_cia_exact\(b, which, &xb\) != AM_OK\) return 0;\s*if \(memcmp\(&xa, &xb, sizeof xa\) != 0\) return 0;\s*\}/g; print $n')" "1"
expect "(b) am_chipset_cia_exact is defined once: a memcpy of the stored CIA, then am_cia_advance by the debt" \
    "$(fbody "${CHIP}" am_chipset_cia_exact | perl -ne 'my $n=0; $n++ while /memcpy\(out, \(which == 0u\) \? &chipset->cia_a : &chipset->cia_b, sizeof\(\*out\)\);\s*am_cia_advance\(out, chipset->cia_lazy_debt\);/g; print $n')" "1"
expect "(b) am_cia_tod_tick( is called twice, from am_chipset_tick (unchanged)" "$(calls_tree am_cia_tod_tick)" "src/machine/am_chipset.c:am_chipset_tick 2 "
ct2=""
while IFS= read -r f; do r=$(calls_only "$f" am_chipset_tick | sed "s|^|$f:|" | tr '\n' ' '); ct2="${ct2}${r}"; done < <(grep -rlE 'am_chipset_tick' src --include='*.c' --include='*.h' | sort)
expect "(b) am_chipset_tick( is called once in src/, from am_bus.c's enter_one_cck (D7.1: the debt counts calls with cck % 5 == 0)" "${ct2}" "src/machine/am_bus.c:enter_one_cck 1 "
# [R0561's rebase onto main, 2026-12-07 (releases/R0561_Lazy_CIA/docs/rebase_record.txt; ADR-0091's ADR-0022 row): R0570 added PB4-PB6
#  (SEL1*-SEL3*) to am_chipset_disk_drive_pins under AM_EXT_DRIVES, and the rebase reads them on the same exact copy (PB6 under PBON is
#  Timer A's output, a deferred quantity). The stripper keeps the #ifdef arm, so the count is 8 in the text, whatever the build defines.
#  Was 5 and "all five".]
expect "(b) am_cia_port_b_pin( is called only from am_chipset_disk_sense (1) and am_chipset_disk_drive_pins (8: PB0-PB3, PB7, and PB4-PB6 under AM_EXT_DRIVES)" \
    "$(calls_tree am_cia_port_b_pin)" "src/machine/am_chipset.c:am_chipset_disk_drive_pins 8 src/machine/am_chipset.c:am_chipset_disk_sense 1 "
expect "(b) the drive's pins read all eight on the exact copy of CIA-B (PB6 and PB7 under PBON included), and the disk sense reads PB3 only on the stored one" \
    "$(fbody "${CHIP}" am_chipset_disk_drive_pins | grep -oE 'am_cia_port_b_pin\(&cia_b_exact, [0-9]u\)' | wc -l) $(fbody "${CHIP}" am_chipset_disk_sense | grep -oE 'am_cia_port_b_pin\(&chipset->cia_b, 3u\)' | wc -l)" "8 1"

# ---------------------------------------------------------------- (c)
AS='(?:\+\+|--|[-+*/|&^]?=(?!=))'
expect "(c) icr_mask is assigned only in am_cia_write's ICR case (2), and by am_cia_init's memset" "$(fcount "${CIA}" "(?:->|\\.)icr_mask\\s*${AS}")" "am_cia_write 2"
expect "(c) cra / crb are assigned only in am_cia_write (2: CRA, CRB), timer_started (2), timer_step (2: START cleared), and by am_cia_init's memset" \
    "$(fcount "${CIA}" "(?:->|\\.)(?:cra|crb)\\s*${AS}")" "am_cia_write 2
timer_started 2
timer_step 2"
expect "(c) timer_step's two writes of cra / crb clear START only" \
    "$(fbody "${CIA}" timer_step | grep -oE 'cia->cr[ab] = \(uint8_t\)\(cia->cr[ab] & ~AM_CIA_CR_START\);' | wc -l)" "2"
expect "(c) the counters are assigned only in am_cia_advance (4), am_cia_write (2: the LOAD strobes), timer_step (2) and timer_write_high (2), and by am_cia_init's memset" \
    "$(fcount "${CIA}" "(?:->|\\.)counter\\s*${AS}")" "am_cia_advance 4
am_cia_write 2
timer_step 2
timer_write_high 2"
expect "(c) the latches are assigned only in am_cia_init (2), am_cia_write (2: TALO, TBLO) and timer_write_high (1)" \
    "$(fcount "${CIA}" "(?:->|\\.)latch\\s*${AS}")" "am_cia_init 2
am_cia_write 2
timer_write_high 1"
expect "(c) am_cia_init zeroes the chip by one memset (what it does not name)" "$(fcount "${CIA}" '\bmemset\s*\(')" "am_cia_init 1"
other_w=""
while IFS= read -r f; do
    [ "$f" = "${CIA}" ] && continue
    r=$(fcount "$f" "(?:->|\\.)(?:icr_mask|cra|crb)\\s*${AS}|(?:ta|tb)\\s*\\.\\s*(?:counter|latch)\\s*${AS}" | tr '\n' ' ')
    [ -n "$r" ] && other_w="${other_w} $f: $r"
done < <(grep -rlE 'icr_mask|cra|crb|counter|latch' src tools --include='*.c' --include='*.h' 2>/dev/null | sort)
expect "(c) none of the horizon's premises is assigned anywhere in src/ or tools/ outside am_cia.c" "${other_w}" ""
expect "(c) cia_lazy_left is assigned only in am_chipset_tick (1: the decrement), cia_lazy_arm (1) and am_chipset_reset (1)" \
    "$(fcount "${CHIP}" "\\bcia_lazy_left\\s*${AS}")" "am_chipset_reset 1
am_chipset_tick 1
cia_lazy_arm 1"
expect "(c) cia_lazy_debt is assigned only in am_chipset_tick (1: the increment), cia_lazy_pay (1) and am_chipset_reset (1)" \
    "$(fcount "${CHIP}" "\\bcia_lazy_debt\\s*${AS}")" "am_chipset_reset 1
am_chipset_tick 1
cia_lazy_pay 1"
other_l=""
while IFS= read -r f; do
    [ "$f" = "${CHIP}" ] && continue
    r=$(fcount "$f" "\\bcia_lazy_(?:debt|left)\\s*${AS}" | tr '\n' ' ')
    [ -n "$r" ] && other_l="${other_l} $f: $r"
done < <(grep -rlE 'cia_lazy_' src tools tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | sort)
expect "(c) cia_lazy_debt and cia_lazy_left are assigned nowhere outside am_chipset.c (src/, tools/, tests/, releases/*/tests/)" "${other_l}" ""
expect "(c) am_chipset_reset clears both fields after the two CIA resets (O7)" \
    "$(fbody "${CHIP}" am_chipset_reset | perl -ne 'my $n=0; $n++ while /status = am_cia_reset\(&chipset->cia_b\);\s*chipset->cia_lazy_debt = 0u;\s*chipset->cia_lazy_left = 0u;\s*return status;/g; print $n')" "1"

# ---------------------------------------------------------------- (d)
# R0559's list (check_audio_lazy_structure.sh (d), 53 rows at R0559's Gate 3), EXTENDED: one new row (am_chipset_cia_exact's memcpy, O8)
# and am_chipset_state_equal restated at 5 (the four ranges and the comparison of the two CIAs' exact views). Dispositions as R0559's
# (Z a zeroing; O an operation on an object that is not a chipset or a machine; E state_equal's own ranges; F the freestanding
# implementations; X the exporter's state that contains the machine, zeroed before init), plus O8 (the exact view's copy of a CIA).
# [R0561's rebase onto main, 2026-12-07 (releases/R0561_Lazy_CIA/docs/rebase_record.txt): main's list had grown meanwhile, and the rows
#  are carried with R0559's dispositions, none of them a chipset or a machine: R0564's three (am_disk_menu.c: counters O, filter_key O,
#  init Z) and am_input_port_release_held (O); R0566's two am_keymap.c rows (am_keymap_build O, am_keymap_validate Z; R0566's usbhid_move.md
#  2.6-2.7, the debt its freeze recorded for this list); and am_chipset_state_equal at 6 (R0563 D-A3.6 split its third range around
#  ipl_clock_src: five ranges, plus the CIAs' exact views). 60 rows, the same list as check_audio_lazy_structure.sh (d).]
# [Amended by R0583 (ADR-0094 D2, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; NP-10.6 (a)), found at R0583's rebase onto main e53c8077
#  (R0561 frozen), 2026-12-08: den_sprites' selftest comparator under AM_DENISE_SPR_NEON_SELFTEST (12 memcpy, 4 memcmp on Denise's own arrays and locals),
#  an O row, the row R0583 added to check_audio_lazy_structure.sh (d). 61 rows, the same list as check_audio_lazy_structure.sh (d).]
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
got_d=""
while IFS= read -r f; do
    r=$(fcount "$f" '\b(?:memcmp|memcpy|fwrite|memset)\s*\(' | sed "s|^|$f |")
    [ -n "$r" ] && got_d="${got_d}${r}
"
done < <(grep -rlE 'memcmp|memcpy|fwrite|memset' src tools --include='*.c' --include='*.h' | sort)
expect "(d) every memcmp/memcpy/fwrite/memset in src/ and tools/ is listed by file and function with its disposition (61 rows: R0559's list as main carries it, R0583's den_sprites row, am_chipset_state_equal restated at 6, am_chipset_cia_exact's memcpy added; a new hit fails)" \
    "$(printf '%s' "${got_d}" | sort)" "$(printf '%s\n' "${want_d}" | awk '{print $1, $2, $3}' | sort)"
# [R0561's rebase, 2026-12-07: main.c holds five size assertions since R0571 (ADR-0092, the AM_EXT_DRIVES arm's two), as
#  check_audio_lazy_structure.sh (d) says; was three.]
want_s='src/hal/rpi4/main.c - 5
src/machine/am_chipset.c - 1
src/machine/am_chipset.c am_chipset_init 1'
got_s=""
while IFS= read -r f; do
    r=$(fcount "$f" 'sizeof\s*\(?\s*(?:\*\s*)?(?:am_chipset_t|am_machine_t|chipset|machine|g_machine|s->m)\s*\)?(?![\w.\[>-])' | sed "s|^|$f |")
    [ -n "$r" ] && got_s="${got_s}${r}
"
done < <(grep -rlE 'sizeof' src tools --include='*.c' --include='*.h' | sort)
expect "(d) every whole-object sizeof of the chipset or the machine in src/ and tools/ is listed: main.c's five size assertions, am_chipset.c's tail assertion (restated by A1 D2: the four fields adjacent, cia_lazy_left last) and am_chipset_init's memset length" \
    "$(printf '%s' "${got_s}" | sort)" "${want_s}"
# tests/ and releases/*/tests/: the comparisons and copies of a whole or prefix chipset or machine, with their dispositions. R0559's 15
# rows; the CIA adds a disposition to the one prefix comparison, test_timing_master_clock.c's, (iii-CIA) beside R0559's (iii): no CIA
# timer is started after the reset, so the stored CIAs ARE the exact ones (am_cia_advance on stopped timers with both pulses 0 is the
# identity), and the two fields lie after the prefix - there both are NON-ZERO at both ends ((3, 252) after the reset sequence, more
# after its 200 colour clocks), and the comparison is sound only for those two reasons, never because "the fields are 0". REF:
# test_denise_collisions and test_audio_output_filter link aminds_reference (no deferred state); r0530_common.h's memcmp is its
# Reference branch. W(i): one machine before and after calls that run no colour clock. C: a copy (the debt and the horizon travel
# with the stored CIAs).
# [R0561's rebase onto main, 2026-12-07: five rows main added meanwhile, each read for the CIA: R0562's test_digest_skip.c run_arm
#  copies a whole chipset as a snapshot (C) and compares snapshots only through am_chipset_state_equal (the exact views); R0563's
#  test_ipl_write_latency.c compares chipsets by memcmp only in its Reference branch (REF: in the machine build R0563_HAVE_PAULA
#  routes both chipset_equal and machine_state_equal through am_chipset_state_equal), and T-EQ's memcpy/memcmp brackets pure reads of
#  one machine with no colour clock between them (C, W(i)): no E tick runs, so the debt cannot move. 20 rows.]
want_t2='releases/R0498_Audio_Output_Filter/tests/host/test_audio_output_filter.c main memcmp REF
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
tests/machine/test_timing_master_clock.c test_machine_step_is_one_instruction memcmp (iii)+(iii-CIA)
tests/machine/test_timing_master_clock.c test_machine_step_is_one_instruction memcpy C'
OPSPL='my %buf; my @order;
while (<STDIN>) { chomp; my ($fn,$t)=split /\t/,$_,2; next if $t =~ /^\s*#/; push @order,$fn unless exists $buf{$fn}; $buf{$fn}.=" ".$t; }
for my $fn (@order) { my $b=$buf{$fn};
  while ($b =~ /\b(memcmp|memcpy|fwrite)\s*\(((?:[^()]|\((?:[^()]|\((?:[^()]|\([^()]*\))*\))*\))*)\)/g) { my ($op,$a)=($1,$2);
    if ($a =~ /(?:\.|->)chipset\s*(?:,|$)|offsetof\s*\(\s*am_(?:chipset|machine)_t|sizeof\s*\(?\s*(?:am_chipset_t|am_machine_t)\b|sizeof\s*\(?\s*\*?\s*(?:m|M|g_m|g_a|g_b|g_machine|machine|COPY|snap_m|chipset_before)\s*\)?\s*$/) { print "$ENV{F} $fn $op\n"; } } }'
got_t2=""
while IFS= read -r f; do
    r=$(strip "$f" | perl -e "${FNPL}" | F="$f" perl -e "${OPSPL}")
    [ -n "$r" ] && got_t2="${got_t2}${r}
"
done < <(grep -rlE 'memcmp|memcpy|fwrite' tests releases/*/tests --include='*.c' --include='*.h' 2>/dev/null | grep -v '/frozen/' | sort)
expect "(d) every comparison or copy of a whole or prefix chipset or machine in tests/ and releases/*/tests/ is listed with its disposition (20 rows: REF, W(i), C, and the one prefix comparison (iii)+(iii-CIA); a new hit fails)" \
    "$(printf '%s' "${got_t2}" | sort)" "$(printf '%s\n' "${want_t2}" | awk '{print $1, $2, $3}' | sort)"

if [ "${FAIL}" -eq 0 ]; then echo "R0561 CIA LAZY STRUCTURE: PASS"; else echo "R0561 CIA LAZY STRUCTURE: FAIL"; fi
exit "${FAIL}"
