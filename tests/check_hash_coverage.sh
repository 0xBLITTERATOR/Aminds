#!/usr/bin/env bash
#
# check_hash_coverage.sh
#
# R0521 (ADR-0069 D2, D10, ratified 2026-10-03; specs/complete_hash.md Sec 1.4,
# Sec 4) - THE COMPLETE BARRIER HASH: EVERY FIELD HASHED OR EXCLUDED BY NAME,
# AND THE MECHANISMS AROUND IT IN THEIR ONE PLACE.
#
#   (1) COVERAGE. Every member of the structs ADR-0069 D2 names - am_timing_t,
#       am_bus_t, am_cpu_t (with am_cpu_instruction_timing_t), am_chipset_t,
#       am_cia_t (with am_cia_timer_t), am_drive_t, am_memory_t, am_machine_t,
#       am_kbd_model_t, am_pointing_model_t and the caller's am_disk_medium_t -
#       parsed from its header (several declarators per line, arrays and
#       pointers included), is EITHER hashed - named inside an LH()/LHW()
#       argument of line_barrier, hash_cia, hash_cia_timer, am_kbd_model_hash
#       or am_pointing_model_hash, through a typed pointer (`cs->bplcon0`,
#       `m->timing.lace`) - OR listed in the HASH-EXCLUSIONS table beside
#       line_barrier with a reason; never both, never neither. A nested member
#       of a covered struct type (`cs->cia_a`, `x->ta`,
#       `c->last_instruction_timing`, am_machine_t's `cpu` ... `drive`) counts
#       as hashed when the hash functions reach it, and its own members are
#       checked under its type. am_machine_t's other members are excluded by
#       D2 one and all, so each must be in the table. A presence test
#       (`p->m != NULL`) does not hash the member it tests. A table line
#       naming a member that does not exist fails too.
#   (2) THE GROUP ORDER (D1): line_barrier computes g[0] .. g[7] in order,
#       each from the offset basis, then chains them in one loop that also
#       writes line->group_hash, before on_barrier; group 0's LH() list is
#       R0520's sequence, in order; the little-endian _Static_assert is there.
#   (3) GROUP 7 (D5, D7): line->model_hash, ->pub_digest and ->pub_count are
#       read only in group 7 (written only there and in am_line_attach); the
#       publications are hashed and then reset to (basis, 0) only inside the
#       `if (first)` branch; am_machine_line_barriers passes `first` and
#       clears it after the call.
#   (4) THE TRACK-WRITE TAP (D3): g_track_tap is called once in src/, in
#       am_drive.c's write branch right after the guest's store into trk[];
#       am_drive_set_track_tap is called only by am_line_attach and
#       am_line_detach; the tap does not count `writes`.
#       [R0570 (ADR-0091 D6.3 and D7.3, ADR-0069 Amendment A1; RATIFIED by
#       Francesco 2026-11-24, "a: sì, ratifico (Recommended)"; spec 8.4),
#       amended where it lives: in a tree with the XD build's unit taps the
#       store is followed, under AM_EXT_DRIVES, by the one call of the
#       helper track_taps(drive, out_word) and, in the #else branch, by the
#       default call as before; g_track_tap is then called twice in src/ -
#       the default site and once inside track_taps - and g_track_tap_unit
#       ONCE, inside track_taps; am_drive_set_track_tap_unit is called only
#       by am_line_attach (with line_trk_tap_unit) and am_line_detach.]
#   (5) fields_closed (D6): incremented once in src/, in enter_one_cck's
#       line-close block, guarded by the wrap (vpos 0) and the RESET_INSTR
#       predicate, before bus_den_close; assigned nowhere else.
#   (6) THE EXPORTER'S ORDER (D5, D9): in rx_run's loop, the SKIPPED-late line,
#       then /KBRST (the field-close flag, am_kbd_reset_asserted, the machine
#       reset, its failure path's model reset, then the model reset), then
#       model_hash, then the barriers call, then the advance; model_hash also
#       set before the trailing barriers call; the flag set in two places, each
#       after a tick (the Reference's F block; the new build's FIELD block).
#
#   (7) R0559 (ADR-0041 Amendment A1 D6 (d)6): line_barrier hashes the four
#       exact audio counters through am_chipset_aud_percnt, in a loop over
#       channels 0 to 3 into a local uint16_t[4], in the stored array's place,
#       and names no aud_percnt_stored.
#
#   (8) R0561 (ADR-0022 Amendment A1 D6 (d), RATIFIED 2026-11-15: "R0561:
#       ratifico; Q1 a; Q2 a; Q3 b; Q4 a"): line_barrier calls
#       am_chipset_cia_exact( for both CIAs - CIA-A then CIA-B, into two
#       am_cia_t locals - and passes THEIR COPIES to hash_cia, and names no
#       cs->cia_a / cs->cia_b in a hash_cia( argument; cia_lazy_debt and
#       cia_lazy_left are excluded by name with a reason ((1) holds them).
#       THIS AMENDS CLAUSE (1)'S RULE where it lives: (1) counted
#       am_chipset_t.cia_a and .cia_b as hashed because line_barrier named
#       cs->cia_a / cs->cia_b as hash_cia's arguments; after A1 they count as
#       hashed because line_barrier hashes their EXACT copies, the
#       am_chipset_cia_exact(cs, 0u | 1u, &copy) whose copy hash_cia(&h, &copy)
#       then hashes (the same bytes in the same order). [Amended 2026-11-15,
#       not deleted.]
#
# COMMENT-BLIND: every code check reads comment-stripped text, and a stripper
# that produces nothing fails the check (R0387's rule); the exclusion table is
# read from the raw text (it is a comment by design, spec Sec 1.4).
# Mutation-tested at R0521's Gate 3
# (releases/R0521_Exporter_Record/docs/gate3_implementation_notes.md).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
INC="${ROOT}/include/aminds"
MC="${ROOT}/src/machine/am_machine.c"
KB="${ROOT}/src/machine/am_kbd_model.c"
PT="${ROOT}/src/machine/am_pointing_model.c"
BUS="${ROOT}/src/machine/am_bus.c"
DRV="${ROOT}/src/machine/am_drive.c"
RX="${ROOT}/tools/refexport/refexport.c"
FAIL=0

echo "=== Checking the complete barrier hash (R0521, ADR-0069 D2, D10) ==="

for f in "${MC}" "${KB}" "${PT}" "${BUS}" "${DRV}" "${RX}" "${INC}/am_machine.h"; do
    [ -f "$f" ] || { echo "  [FAIL] $f not found"; exit 1; }
done
strip() { sed -e 's://.*$::' "$1" | perl -0777 -pe 's{/\*.*?\*/}{}gs'; }
MCS=$(strip "${MC}"); BUSS=$(strip "${BUS}"); DRVS=$(strip "${DRV}"); RXS=$(strip "${RX}")
for v in MCS BUSS DRVS RXS; do
    if [ -z "$(printf '%s' "${!v}" | tr -d '[:space:]')" ]; then
        echo "  [FAIL] the comment stripper produced nothing ($v) - refusing to pass on missing text"
        exit 1
    fi
done
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
fbody() { printf '%s\n' "$1" | awk -v re="$2" '$0 ~ re {on=1} on {print} on && /^}/ {exit}'; }
lnum() { printf '%s\n' "$1" | grep -nE -- "$2" | head -1 | cut -d: -f1; }
blockend() { printf '%s\n' "$1" | awk -v s="$2" 'NR >= s { n = gsub(/\{/, "{"); m = gsub(/\}/, "}"); d += n - m; if (NR > s || n > 0) started = 1; if (started && d <= 0) { print NR; exit } }'; }

# --- (1) coverage -------------------------------------------------------------
COV=$(INC="${INC}" MC="${MC}" KB="${KB}" PT="${PT}" perl -e '
use strict; use warnings;
my @covered = qw(am_timing_t am_bus_t am_cpu_t am_cpu_instruction_timing_t am_chipset_t am_cia_t am_cia_timer_t
                 am_drive_t am_memory_t am_machine_t am_kbd_model_t am_pointing_model_t am_disk_medium_t);
my %cov = map { $_ => 1 } @covered;
sub slurp { my ($p) = @_; open(my $f, "<", $p) or die "cannot read $p\n"; local $/; my $t = <$f>; close $f; return $t; }
sub strip { my ($t) = @_; $t =~ s{/\*.*?\*/}{}gs; $t =~ s{//[^\n]*}{}g; return $t; }
my $hdrs = "";
opendir(my $d, $ENV{INC}) or die "no include dir\n";
for my $h (sort grep { /\.h$/ } readdir($d)) { $hdrs .= strip(slurp("$ENV{INC}/$h")) . "\n"; }
closedir $d;
# member tables: type -> [ [name, basetype, ptr], ... ]
my %members;
for my $t (@covered) {
    (my $tag = $t) =~ s/_t$//;
    $hdrs =~ /typedef\s+struct\s+$tag\s*\{(.*?)\}\s*$t\s*;/s or do { print "ERR no struct $t\n"; next; };
    my $body = $1;
    # R0541 (ADR-0080 D2.1, D3.3, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; amended where it lives because a
    # ratified rule changed the headers): a covered struct may carry AM_CORES members between preprocessor lines, and a member may carry an
    # _Alignas(N) prefix. The directive lines are dropped and the prefix stripped, so that the members of BOTH configurations are read (each
    # name once): every member of either form is hashed or excluded by name. Any other form the parser cannot read still fails.
    $body =~ s/^[ \t]*#[^\n]*$//mg;
    $body =~ s/_Alignas\s*\([^)]*\)//g;
    if ($body =~ /[{}]/) { print "ERR $t has a nested brace the parser does not read\n"; next; }
    for my $decl (split /;/, $body) {
        $decl =~ s/^\s+|\s+$//g; next if $decl eq "";
        if ($decl =~ /\(/) { print "ERR $t: a declaration the parser does not read: $decl\n"; next; }
        my @parts = split /,/, $decl;
        my $first = shift @parts;
        $first =~ /^(.*?)([\s\*]+)(\w+)\s*((?:\[[^\]]*\]\s*)*)$/ or do { print "ERR $t: cannot read: $decl\n"; next; };
        my ($tp, $sep, $nm) = ($1, $2, $3);
        my $ptr = ($sep =~ /\*/ || $tp =~ /\*/) ? 1 : 0;
        $tp =~ s/\*//g; my @w = grep { $_ ne "const" && $_ ne "volatile" && $_ ne "struct" } split /\s+/, $tp;
        my $base = $w[-1] // "?";
        next if grep { $_->[0] eq $nm } @{$members{$t} // []};   # R0541: a member declared in both configurations is read once
        push @{$members{$t}}, [$nm, $base, $ptr];
        for my $p (@parts) {
            $p =~ /^\s*(\**)\s*(\w+)\s*((?:\[[^\]]*\]\s*)*)$/ or do { print "ERR $t: cannot read declarator $p\n"; next; };
            push @{$members{$t}}, [$2, $base, ($1 ne "" ? 1 : $ptr)];
        }
    }
}
my %mtype;   # "T.F" -> covered nested type, when F is a non-pointer member of a covered struct type
for my $t (keys %members) { for my $m (@{$members{$t}}) { $mtype{"$t.$m->[0]"} = $m->[1] if !$m->[2] && $cov{$m->[1]}; } }
my %exists; for my $t (keys %members) { $exists{"$t.$_->[0]"} = 1 for @{$members{$t}}; }
# the exclusion table, from the raw text
my $raw = slurp($ENV{MC});
my %excl;
if ($raw =~ /HASH-EXCLUSIONS \((.*?)HASH-EXCLUSIONS-END/s) {
    for my $l (split /\n/, $1) {
        next unless $l =~ /^\s*\*\s+(am_\w+_t)\.(\w+)\s+-\s+(\S.*)$/;
        print "ERR exclusion table names a member that does not exist: $1.$2\n" unless $exists{"$1.$2"};
        print "ERR exclusion table lists $1.$2 twice\n" if $excl{"$1.$2"};
        $excl{"$1.$2"} = 1;
    }
} else { print "ERR no HASH-EXCLUSIONS table in am_machine.c\n"; }
# the hash functions
my %src = ($ENV{MC} => ["line_barrier", "hash_cia", "hash_cia_timer"], $ENV{KB} => ["am_kbd_model_hash"], $ENV{PT} => ["am_pointing_model_hash"]);
my (%hashed, %reached);
for my $file (sort keys %src) {
    my $text = strip(slurp($file));
    for my $fn (@{$src{$file}}) {
        $text =~ /^[^\n;]*\b$fn\s*\(([^)]*)\)\s*\n\{(.*?)\n\}/ms or do { print "ERR hash function $fn not found\n"; next; };
        my ($params, $body) = ($1, $2);
        my %vt;
        for my $chunk ($params, $body) {
            while ($chunk =~ /\b(am_\w+_t)\s*\*\s*(\w+)/g) { $vt{$2} = $1; }
        }
        my $b = $body;
        $b =~ s/\b\w+->\w+(?:\.\w+)*\s*!=\s*NULL//g;          # presence tests hash no member
        # R0561 (ADR-0022 A1 D6 (d), clause (8)): a CIA hashed through its EXACT copy - am_chipset_cia_exact(<chipset>, 0u | 1u, &copy)
        # then hash_cia(&h, &copy) - reaches am_chipset_t.cia_a (0u) or .cia_b (1u)
        while ($b =~ /\bam_chipset_cia_exact\s*\(\s*(\w+)\s*,\s*([01])u\s*,\s*&(\w+)\s*\)/g) {
            my ($v, $w, $copy) = ($1, $2, $3); my $t = $vt{$v} // next;
            next unless $t eq "am_chipset_t";
            $reached{"am_chipset_t." . ($w eq "0" ? "cia_a" : "cia_b")} = 1 if $b =~ /\bhash_cia\s*\(\s*&h\s*,\s*&\Q$copy\E\s*\)/;
        }
        # nested members reached anywhere in the body
        while ($b =~ /\b(\w+)->(\w+)/g) {
            my ($v, $f) = ($1, $2); my $t = $vt{$v} // next;
            $reached{"$t.$f"} = 1 if $mtype{"$t.$f"};
        }
        # LH()/LHW() arguments, balanced
        while ($b =~ /\bLHW?\s*\(/g) {
            my $pos = pos($b); my $depth = 1; my $i = $pos;
            while ($i < length($b) && $depth > 0) { my $c = substr($b, $i, 1); $depth++ if $c eq "("; $depth-- if $c eq ")"; $i++; }
            my $arg = substr($b, $pos, $i - $pos - 1);
            while ($arg =~ /\b(\w+)->(\w+)((?:\.\w+)*)/g) {
                my ($v, $f, $chain) = ($1, $2, $3); my $t = $vt{$v} // next;
                next unless $cov{$t};
                my @ch = grep { $_ ne "" } split /\./, $chain;
                if ($mtype{"$t.$f"}) {
                    $reached{"$t.$f"} = 1;
                    $hashed{$mtype{"$t.$f"} . ".$ch[0]"} = 1 if @ch;
                } elsif ($t ne "am_machine_t") {
                    $hashed{"$t.$f"} = 1;
                }
            }
        }
    }
}
my ($n_h, $n_x, @bad) = (0, 0);
for my $t (@covered) {
    for my $m (@{$members{$t} // []}) {
        my $k = "$t.$m->[0]";
        my $h = $mtype{$k} ? ($reached{$k} ? 1 : 0) : ($hashed{$k} ? 1 : 0);
        my $x = $excl{$k} ? 1 : 0;
        if ($h && $x) { push @bad, "$k (hashed AND excluded)"; }
        elsif (!$h && !$x) { push @bad, "$k (neither hashed nor excluded)"; }
        $n_h += $h; $n_x += $x;
    }
}
print "BAD $_\n" for @bad;
printf "COUNT %d %d %d\n", scalar(@covered), $n_h, $n_x;
' 2>&1)
cov_err=$(printf '%s\n' "${COV}" | grep -E '^(ERR|BAD) ' || true)
cov_cnt=$(printf '%s\n' "${COV}" | grep -E '^COUNT ' | head -1)
if [ -z "${cov_err}" ] && [ -n "${cov_cnt}" ]; then
    set -- ${cov_cnt}
    pass "(1) coverage: every member of the $2 structs ADR-0069 D2 names is hashed by name ($3) or excluded by name with a reason ($4), never both"
else
    fail "(1) coverage:"
    printf '%s\n' "${cov_err:-no count produced}" | sed 's/^/         /'
fi

# --- (2) the group order -------------------------------------------------------
LB=$(fbody "${MCS}" '^static void line_barrier\(')
seq_ok=1; prev=0; why2=""
for k in 0 1 2 3 4 5 6 7; do
    lg=$(printf '%s\n' "${LB}" | grep -nE "^[[:space:]]*g\[${k}\] = h;" | head -1 | cut -d: -f1)
    ng=$(printf '%s\n' "${LB}" | grep -cE "g\[${k}\] = h;" || true)
    if [ -z "$lg" ] || [ "$ng" -ne 1 ]; then seq_ok=0; why2="${why2} g[${k}]:missing-or-repeated"; continue; fi
    li=$(printf '%s\n' "${LB}" | awk -v a="$prev" -v b="$lg" 'NR > a && NR < b && /^[[:space:]]*h = AM_LINE_FNV_INIT;/ {print NR}' | wc -l)
    if [ "$lg" -le "$prev" ] || [ "$li" -ne 1 ]; then seq_ok=0; why2="${why2} g[${k}]:line=${lg},inits-before=${li}"; fi
    prev=$lg
done
L_CH0=$(printf '%s\n' "${LB}" | awk -v a="$prev" 'NR > a && /^[[:space:]]*h = AM_LINE_FNV_INIT;/ {print NR; exit}')
L_CH=$(printf '%s\n' "${LB}" | awk -v a="$prev" 'NR > a && /for \(i = 0u; i < 8u; i\+\+\) \{ LH\(g\[i\]\); line->group_hash\[i\] = g\[i\]; \}/ {print NR; exit}')
L_OB=$(lnum "${LB}" 'line->on_barrier\(line->on_barrier_ctx')
G0=$(printf '%s\n' "${LB}" | awk '/^[[:space:]]*h = AM_LINE_FNV_INIT;/ {n++} n == 1 {print} /g\[0\] = h;/ {exit}' | grep -oE 'LHW?\([^;]*\);' | tr -d ' ' | tr '\n' ' ')
G0_WANT='LH(rec->serial); LH(m->reset_digests[i]); LH(rec->digest); LH(rec->paula_digest); LH(mask); LH(line->stream_hash); LH(m->timing.cck); LH(m->timing.hpos); LH(m->timing.vpos); LH(m->timing.frame); LH(c->d); LH(c->a); LH(c->usp); LH(c->ssp); LH(c->pc); LH(c->sr); LHW(c->stopped); LHW(c->reset_line); LH(cs->intena); LH(cs->intreq); LH(cs->dmacon); LH(cs->cop_pc); LHW(cs->blt_busy); LH(cs->clxdat); LHW(((uint32_t)d->cyl<<24)|((uint32_t)d->side<<16)|((uint32_t)d->motor<<8)|(uint32_t)d->trk_dirty); '
LE=$(printf '%s\n' "${MCS}" | tr -d ' \n' | grep -c '_Static_assert(__BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__' || true)
if [ "$seq_ok" -eq 1 ] && [ -n "${L_CH0}" ] && [ -n "${L_CH}" ] && [ -n "${L_OB}" ] && [ "${L_CH0}" -lt "${L_CH}" ] && [ "${L_CH}" -lt "${L_OB}" ] \
   && [ "${G0}" = "${G0_WANT}" ] && [ "${LE}" -ge 1 ]; then
    pass "(2) line_barrier computes groups 0..7 in order, each from the offset basis, chains them (writing line->group_hash) before on_barrier; group 0 is R0520's sequence; the little-endian assertion is in place"
else
    fail "(2) the group order:${why2:- groups in order} chain-init='${L_CH0}' chain='${L_CH}' on_barrier='${L_OB}' little-endian assertion=${LE}"
    [ "${G0}" = "${G0_WANT}" ] || { echo "         group 0 is: ${G0}"; echo "         want:       ${G0_WANT}"; }
fi

# --- (3) group 7 --------------------------------------------------------------
L_G6=$(lnum "${LB}" '^[[:space:]]*g\[6\] = h;')
L_G7=$(lnum "${LB}" '^[[:space:]]*g\[7\] = h;')
ok3=1; why3=""
if [ -z "${L_G6}" ] || [ -z "${L_G7}" ]; then ok3=0; why3="groups 6/7 not found"; fi
if [ "$ok3" -eq 1 ]; then
    # every mention of the three terms in am_machine.c: inside group 7, or in am_line_attach
    ATT=$(fbody "${MCS}" '^am_status_t am_line_attach\(')
    n_all=$(printf '%s\n' "${MCS}" | grep -oE 'line->(model_hash|pub_digest|pub_count)' | wc -l)
    n_g7=$(printf '%s\n' "${LB}" | sed -n "$((L_G6 + 1)),$((L_G7 - 1))p" | grep -oE 'line->(model_hash|pub_digest|pub_count)' | wc -l)
    n_att=$(printf '%s\n' "${ATT}" | grep -oE 'line->(model_hash|pub_digest|pub_count) = ' | wc -l)
    [ "${n_all}" -eq $((n_g7 + n_att)) ] && [ "${n_att}" -eq 3 ] || { ok3=0; why3="${why3} mentions: all=${n_all} group7=${n_g7} attach-assignments=${n_att} (want 3)"; }
    G7=$(printf '%s\n' "${LB}" | sed -n "$((L_G6 + 1)),$((L_G7 - 1))p")
    l_mh=$(lnum "${G7}" 'LH\(line->model_hash\);')
    l_if=$(lnum "${G7}" 'if \(first\) \{')
    e_if=""; [ -n "${l_if}" ] && e_if=$(blockend "${G7}" "${l_if}")
    l_pd=$(lnum "${G7}" 'LH\(line->pub_digest\); LH\(line->pub_count\);')
    l_rd=$(lnum "${G7}" 'line->pub_digest = AM_LINE_FNV_INIT;')
    l_rc=$(lnum "${G7}" 'line->pub_count = 0u;')
    n_mh=$(printf '%s\n' "${G7}" | grep -c 'line->model_hash' || true)
    for v in "${l_mh}" "${l_if}" "${e_if}" "${l_pd}" "${l_rd}" "${l_rc}"; do [ -z "$v" ] && { ok3=0; why3="${why3} a group-7 statement is missing"; break; }; done
    if [ "$ok3" -eq 1 ]; then
        { [ "${l_mh}" -lt "${l_if}" ] && [ "${l_if}" -lt "${l_pd}" ] && [ "${l_pd}" -lt "${l_rd}" ] && [ "${l_rd}" -lt "${e_if}" ] && [ "${l_rc}" -lt "${e_if}" ] && [ "${n_mh}" -eq 1 ]; } \
            || { ok3=0; why3="${why3} order: model_hash=${l_mh} if=${l_if}..${e_if} hash-pubs=${l_pd} reset=${l_rd},${l_rc} model_hash mentions=${n_mh}"; }
    fi
    LBS=$(fbody "${MCS}" '^am_status_t am_machine_line_barriers\(')
    l_call=$(lnum "${LBS}" 'line_barrier\(machine, line, &c, first \? machine->chipset\.clx_merged : 0u, first\);')
    l_clr=$(lnum "${LBS}" '^[[:space:]]*first = 0;')
    n_call=$(printf '%s\n' "${MCS}" | grep -cE '(^|[^a-z_])line_barrier\(' || true)
    [ -n "${l_call}" ] && [ -n "${l_clr}" ] && [ "${l_call}" -lt "${l_clr}" ] && [ "${n_call}" -eq 2 ] || { ok3=0; why3="${why3} call=${l_call} clear=${l_clr} line_barrier mentions=${n_call} (definition and one call)"; }
fi
if [ "$ok3" -eq 1 ]; then
    pass "(3) model_hash and the publications are read only in group 7 (written there and in am_line_attach); the publications are hashed and reset only in the first barrier's branch, and am_machine_line_barriers passes first and clears it"
else
    fail "(3) group 7:${why3}"
fi

# --- (4) the track-write tap ----------------------------------------------------
n_tap=0; bad4=""
n_utap=0
for f in "${ROOT}"/src/machine/*.c "${ROOT}"/src/hal/*.c "${ROOT}"/src/hal/rpi4/*.c; do
    [ -f "$f" ] || continue
    t=$(strip "$f")
    c=$(printf '%s\n' "$t" | grep -cE '(^|[^a-z_])g_track_tap\(' || true)
    n_tap=$((n_tap + c))
    c=$(printf '%s\n' "$t" | grep -cE '(^|[^a-z_])g_track_tap_unit\(' || true)
    n_utap=$((n_utap + c))
    if [ "$f" != "${MC}" ]; then
        c2=$(printf '%s\n' "$t" | grep -cE '(^|[^a-z_])am_drive_set_track_tap\(' || true)
        [ "$f" = "${DRV}" ] && c2=$((c2 - 1))   # its definition
        [ "$c2" -ne 0 ] && bad4="${bad4} ${f#${ROOT}/}"
        c3=$(printf '%s\n' "$t" | grep -cE '(^|[^a-z_])am_drive_set_track_tap_unit\(' || true)
        [ "$f" = "${DRV}" ] && c3=$((c3 - 1))   # R0570: its definition
        [ "$c3" -ne 0 ] && bad4="${bad4} ${f#${ROOT}/}(unit)"
    fi
done
# [R0570: the window after the store is 8 lines (was 4): the XD branch, its #else and the default call fit in it]
WB=$(printf '%s\n' "${DRVS}" | awk '/drive->trk\[drive->word\] = out_word;/ {on=1} on {print; n++} n == 8 {exit}')
l_store=$(lnum "${WB}" 'drive->trk\[drive->word\] = out_word;')
l_tap=$(lnum "${WB}" 'g_track_tap\(g_track_tap_ctx, drive->word, out_word\);')
n_store=$(printf '%s\n' "${DRVS}" | grep -c 'drive->trk\[drive->word\] = out_word;' || true)
ATT=$(fbody "${MCS}" '^am_status_t am_line_attach\(')
DET=$(fbody "${MCS}" '^am_status_t am_line_detach\(')
n_set_m=$(printf '%s\n' "${MCS}" | grep -cE 'am_drive_set_track_tap\(' || true)
a_set=$(printf '%s\n' "${ATT}" | grep -c 'am_drive_set_track_tap(line_trk_tap, line);' || true)
d_set=$(printf '%s\n' "${DET}" | grep -c 'am_drive_set_track_tap(NULL, NULL);' || true)
TT=$(fbody "${MCS}" '^static void line_trk_tap\(')
tt_w=$(printf '%s\n' "${TT}" | grep -c 'writes' || true)
tt_n=$(printf '%s\n' "${TT}" | grep -c 'line->trk_writes++;' || true)
# [R0570: the XD form - track_taps right after the store (before the #else's default call), the two calls inside track_taps, the unit setter]
l_xd=$(lnum "${WB}" 'track_taps\(drive, out_word\);')
TTX=$(fbody "${DRVS}" '^static void track_taps\(')
n_tap_x=$(printf '%s\n' "${TTX}" | grep -cE '(^|[^a-z_])g_track_tap\(' || true)
n_utap_x=$(printf '%s\n' "${TTX}" | grep -cE '(^|[^a-z_])g_track_tap_unit\(' || true)
n_tt_calls=$(printf '%s\n' "${DRVS}" | grep -cE '(^|[^a-z_])track_taps\(drive, ' || true)
n_uset_m=$(printf '%s\n' "${MCS}" | grep -cE 'am_drive_set_track_tap_unit\(' || true)
a_uset=$(printf '%s\n' "${ATT}" | grep -c 'am_drive_set_track_tap_unit(line_trk_tap_unit, line);' || true)
d_uset=$(printf '%s\n' "${DET}" | grep -c 'am_drive_set_track_tap_unit(NULL, NULL);' || true)
ok4=0; form4="default"
if [ -z "${TTX}" ] && [ "${n_utap}" -eq 0 ] && [ "${n_uset_m}" -eq 0 ]; then
    [ "${n_tap}" -eq 1 ] && ok4=1
else
    form4="XD"
    [ "${n_tap}" -eq 2 ] && [ "${n_tap_x}" -eq 1 ] && [ "${n_utap}" -eq 1 ] && [ "${n_utap_x}" -eq 1 ] && [ "${n_tt_calls}" -eq 1 ] && [ -n "${l_xd}" ] \
        && [ -n "${l_store}" ] && [ "${l_store}" -lt "${l_xd}" ] && [ "${n_uset_m}" -eq 2 ] && [ "${a_uset}" -eq 1 ] && [ "${d_uset}" -eq 1 ] && ok4=1
fi
if [ "${ok4}" -eq 1 ] && [ -n "${l_store}" ] && [ -n "${l_tap}" ] && [ "${l_store}" -lt "${l_tap}" ] && [ "${n_store}" -eq 1 ] && [ -z "${bad4}" ] \
   && [ "${n_set_m}" -eq 2 ] && [ "${a_set}" -eq 1 ] && [ "${d_set}" -eq 1 ] && [ -n "${TT}" ] && [ "${tt_n}" -eq 1 ] && [ "${tt_w}" -eq 1 ]; then
    if [ "${form4}" = "XD" ]; then
        pass "(4) the track-write tap: in am_drive.c right after the guest's store into trk[] the XD branch's one track_taps call (g_track_tap for DF0 and g_track_tap_unit once, inside it) and the default branch's call; am_line_attach installs the taps (the unit tap under AM_EXT_DRIVES) and am_line_detach removes them, nobody else; line_trk_tap counts trk_writes, never writes (R0570, ADR-0091 D6.3)"
    else
        pass "(4) the track-write tap is called once, in am_drive.c right after the guest's store into trk[]; am_line_attach installs it and am_line_detach removes it, nobody else; it counts trk_writes, never writes"
    fi
else
    fail "(4) the track tap (${form4} form): calls in src=${n_tap} store='${l_store}' tap='${l_tap}' xd='${l_xd}' stores=${n_store}; inside track_taps g_track_tap ${n_tap_x}, g_track_tap_unit ${n_utap_x} (src ${n_utap}), track_taps calls ${n_tt_calls}; setters outside am_machine.c:${bad4:- none}; in am_machine.c ${n_set_m} (want 2: attach ${a_set}, detach ${d_set}), unit ${n_uset_m} (attach ${a_uset}, detach ${d_uset}); line_trk_tap: trk_writes++ ${tt_n}, mentions of writes ${tt_w} (want 1)"
fi

# --- (5) fields_closed ----------------------------------------------------------
n_w=0
for f in "${ROOT}"/src/machine/*.c "${ROOT}"/src/hal/*.c "${ROOT}"/src/hal/rpi4/*.c "${RX}"; do
    [ -f "$f" ] || continue
    c=$(strip "$f" | grep -cE 'fields_closed[[:space:]]*(\+\+|--|[-+*/|&^]?=[^=])|(\+\+|--)[[:space:]]*[a-z_>.-]*fields_closed' || true)
    n_w=$((n_w + c))
done
EOC=$(fbody "${BUSS}" '^static am_status_t enter_one_cck\(')
l_blk=$(lnum "${EOC}" 'if \(bus->timing->hpos == 0u && bus->denise != NULL\) \{')
l_g=$(lnum "${EOC}" 'if \(bus->timing->vpos == 0u')
l_p=$(lnum "${EOC}" '&& !bus_rec_reset_at_last_clock\(&bus->den_recs\[bus->den_open\]\)\) \{')
l_inc=$(lnum "${EOC}" 'bus->fields_closed\+\+;')
l_cl=$(lnum "${EOC}" 'bus_den_close\(bus\);')
PRED=$(fbody "${BUSS}" '^static int bus_rec_reset_at_last_clock\([^;]*$')
p_ok=$(printf '%s\n' "${PRED}" | tr -d ' \n' | grep -c 'while(i>0u&&rec->e\[i-1u\].hpos==AM_BUS_LINE_LAST_HPOS){if(rec->e\[i-1u\].kind==AM_DEN_KIND_RESET_INSTR)return1;i--;}' || true)
if [ "${n_w}" -eq 1 ] && [ -n "${l_blk}" ] && [ -n "${l_g}" ] && [ -n "${l_p}" ] && [ -n "${l_inc}" ] && [ -n "${l_cl}" ] \
   && [ "${l_blk}" -lt "${l_g}" ] && [ "${l_g}" -le "${l_p}" ] && [ "${l_p}" -lt "${l_inc}" ] && [ "${l_inc}" -lt "${l_cl}" ] && [ "${p_ok}" -eq 1 ]; then
    pass "(5) fields_closed is written once: incremented in enter_one_cck's line-close block at the wrap, unless the closing record holds a RESET_INSTR stamped 226 (the scan back over the entries stamped 226), before the record is handed over"
else
    fail "(5) fields_closed: writes in src and the exporter=${n_w} (want 1); block='${l_blk}' wrap guard='${l_g}' predicate='${l_p}' increment='${l_inc}' close='${l_cl}'; predicate body as specified=${p_ok}"
fi

# --- (6) the exporter's order ----------------------------------------------------
RUN=$(fbody "${RXS}" '^int rx_run\(')
L_LOOP=$(lnum "${RUN}" 'while \(s->field < opt->fields\) \{')
E_LOOP=""; [ -n "${L_LOOP}" ] && E_LOOP=$(blockend "${RUN}" "${L_LOOP}")
L_SK=$(lnum "${RUN}" 'SKIPPED-late')
L_FC=$(lnum "${RUN}" 'if \(rx_field_close\) \{')
L_ASK=$(lnum "${RUN}" 'if \(am_kbd_reset_asserted\(&s->kbd\)\) \{')
L_MR=""; [ -n "${L_ASK}" ] && L_MR=$(printf '%s\n' "${RUN}" | awk -v s="${L_ASK}" 'NR > s && /if \(am_machine_reset\(&s->m\) != AM_OK\) \{/ {print NR; exit}')
L_ERR=$(lnum "${RUN}" 'ERROR machine reset failed at /KBRST')
L_BRK=""; [ -n "${L_ERR}" ] && L_BRK=$(printf '%s\n' "${RUN}" | awk -v s="${L_ERR}" 'NR > s && /^[[:space:]]*break;/ {print NR; exit}')
N_MOD=$(printf '%s\n' "${RUN}" | grep -c 'am_kbd_model_reset(&s->kbd);' || true)
L_MOD1=""; L_MOD2=""
if [ -n "${L_ERR}" ]; then
    L_MOD1=$(printf '%s\n' "${RUN}" | awk -v s="${L_ERR}" 'NR > s && /am_kbd_model_reset\(&s->kbd\);/ {print NR; exit}')
    [ -n "${L_BRK}" ] && L_MOD2=$(printf '%s\n' "${RUN}" | awk -v s="${L_BRK}" 'NR > s && /am_kbd_model_reset\(&s->kbd\);/ {print NR; exit}')
fi
L_MH=$(lnum "${RUN}" 's->line\.model_hash = am_pointing_model_hash\(&s->ptr, am_kbd_model_hash\(&s->kbd, AM_LINE_FNV_INIT\)\);')
L_BA=$(lnum "${RUN}" 'if \(am_machine_line_barriers\(&s->m, &s->line\) != AM_OK\) \{ fprintf\(out, "ERROR machine line failed')
L_AD=$(lnum "${RUN}" 'am_machine_line_advance\(&s->m, &s->line\)')
N_MH=$(printf '%s\n' "${RUN}" | grep -c 's->line.model_hash = ' || true)
L_MHT=""; L_BT=""
if [ -n "${E_LOOP}" ]; then
    L_MHT=$(printf '%s\n' "${RUN}" | awk -v e="${E_LOOP}" 'NR > e && /s->line\.model_hash = / {print NR; exit}')
    L_BT=$(printf '%s\n' "${RUN}" | awk -v e="${E_LOOP}" 'NR > e && /am_machine_line_barriers\(&s->m, &s->line\)/ {print NR; exit}')
fi
N_SET=$(printf '%s\n' "${RUN}" | grep -c 'rx_field_close = 1;' || true)
ticks_ok=1
while IFS= read -r ln; do
    [ -z "$ln" ] && continue
    tk=$(printf '%s\n' "${RUN}" | sed -n "$((ln - 2)),$((ln - 1))p" | tr -d '\n')
    printf '%s' "$tk" | grep -q 'am_kbd_model_tick(&s->kbd, RX_FIELD_US);' && printf '%s' "$tk" | grep -q 'am_pointing_model_field(&s->ptr);' || ticks_ok=0
done < <(printf '%s\n' "${RUN}" | grep -n 'rx_field_close = 1;' | cut -d: -f1)
ok6=1
for v in "${L_LOOP}" "${E_LOOP}" "${L_SK}" "${L_FC}" "${L_ASK}" "${L_MR}" "${L_ERR}" "${L_BRK}" "${L_MOD1}" "${L_MOD2}" "${L_MH}" "${L_BA}" "${L_AD}" "${L_MHT}" "${L_BT}"; do [ -z "$v" ] && ok6=0; done
if [ "$ok6" -eq 1 ]; then
    { [ "${L_SK}" -lt "${L_FC}" ] && [ "${L_FC}" -lt "${L_ASK}" ] && [ "${L_ASK}" -lt "${L_MR}" ] && [ "${L_MR}" -lt "${L_ERR}" ] && [ "${L_ERR}" -lt "${L_MOD1}" ] \
      && [ "${L_MOD1}" -lt "${L_BRK}" ] && [ "${L_BRK}" -lt "${L_MOD2}" ] && [ "${L_MOD2}" -lt "${L_MH}" ] && [ "${L_MH}" -lt "${L_BA}" ] && [ "${L_BA}" -lt "${L_AD}" ] \
      && [ "${L_AD}" -lt "${E_LOOP}" ] && [ "${L_MHT}" -lt "${L_BT}" ] && [ "${N_MOD}" -eq 2 ] && [ "${N_MH}" -eq 2 ] && [ "${N_SET}" -eq 2 ] && [ "${ticks_ok}" -eq 1 ]; } || ok6=0
fi
if [ "$ok6" -eq 1 ]; then
    pass "(6) refexport.c: the SKIPPED-late line, then /KBRST (the flag, the ask, the machine reset - on failure an ERROR line, the model reset, the end of the run - then the model reset), then model_hash, then the barriers call, then the advance; model_hash before the trailing barriers too; the flag set twice, each after a tick and a hook"
else
    fail "(6) the exporter's order: skipped='${L_SK}' flag='${L_FC}' ask='${L_ASK}' reset='${L_MR}' error='${L_ERR}' fail-model-reset='${L_MOD1}' break='${L_BRK}' model-reset='${L_MOD2}' model_hash='${L_MH}' barriers='${L_BA}' advance='${L_AD}' loop end='${E_LOOP}' trailing model_hash='${L_MHT}' trailing barriers='${L_BT}'; model resets=${N_MOD} (want 2) model_hash sets=${N_MH} (want 2) flag sets=${N_SET} (want 2) each after tick+hook=${ticks_ok}"
fi

# --- (7) R0559 (ADR-0041 Amendment A1 D6 (d)6, RATIFIED 2026-11-15) - the audio counters through the accessor ----------------------
# The period counter's stored field is no longer the model's value between observations (A1 D2): line_barrier hashes the four EXACT
# counters, read through the non-mutating accessor am_chipset_aud_percnt in a loop over channels 0 to 3 into a local uint16_t[4],
# in the stored array's place (the same 8 bytes, so the barrier stream is byte-identical), and names no ->aud_percnt_stored; the three
# representation fields are in the HASH-EXCLUSIONS table by name with their reason ((1) above holds them there).
LB7=$(printf '%s\n' "${LB}" | tr '\n' ' ' | tr -s ' ')
n_decl=$(printf '%s' "${LB7}" | grep -oE 'uint16_t aud_percnt_exact\[4\];' | wc -l)
n_loop=$(printf '%s' "${LB7}" | grep -oE 'for \(([a-z]+) = 0u; \1 < 4u; \1\+\+\) \{ aud_percnt_exact\[\1\] = am_chipset_aud_percnt\(cs, \1\); \}' | wc -l)
n_acc=$(printf '%s' "${LB7}" | grep -oE 'am_chipset_aud_percnt\(' | wc -l)
n_lh=$(printf '%s' "${LB7}" | grep -oE 'LH\(cs->aud_lencnt\); LH\(aud_percnt_exact\); LH\(cs->aud_outbuf\);' | wc -l)
n_st=$(printf '%s' "${LB7}" | grep -oE 'aud_percnt_stored' | wc -l)
if [ "${n_decl}" -eq 1 ] && [ "${n_loop}" -eq 1 ] && [ "${n_acc}" -eq 1 ] && [ "${n_lh}" -eq 1 ] && [ "${n_st}" -eq 0 ]; then
    pass "(7) line_barrier reads the four exact audio counters through am_chipset_aud_percnt (one call, in a loop over channels 0 to 3, into a local uint16_t[4]) and hashes them in the stored array's place (between aud_lencnt and aud_outbuf); it names no aud_percnt_stored (ADR-0041 A1 D5 O4, D6 (d)6)"
else
    fail "(7) line_barrier and the exact audio counters: local uint16_t[4] declared ${n_decl} (want 1), the accessor loop ${n_loop} (want 1), accessor calls ${n_acc} (want 1), hashed in place ${n_lh} (want 1), aud_percnt_stored named ${n_st} (want 0)"
fi

# --- (8) R0561 (ADR-0022 Amendment A1 D6 (d), RATIFIED 2026-11-15) - the CIAs through their exact views ------------------------
# cia_a and cia_b, as stored, are exact only with the deferred E ticks paid (A1 D2): line_barrier hashes the two EXACT CIAs, read
# through the non-mutating am_chipset_cia_exact into two am_cia_t locals, CIA-A then CIA-B, and passes the copies to hash_cia in the
# stored CIAs' place (the same bytes, so the barrier stream is byte-identical); it names no cs->cia_a / cs->cia_b in a hash_cia(
# argument (nor anywhere); the two representation fields are in the HASH-EXCLUSIONS table by name with their reason ((1) above).
n8_decl=$(printf '%s' "${LB7}" | grep -oE 'am_cia_t cia_a_exact; am_cia_t cia_b_exact;' | wc -l)
n8_ex=$(printf '%s' "${LB7}" | grep -oE '\(void\)am_chipset_cia_exact\(cs, 0u, &cia_a_exact\); \(void\)am_chipset_cia_exact\(cs, 1u, &cia_b_exact\);' | wc -l)
n8_all=$(printf '%s' "${LB7}" | grep -oE 'am_chipset_cia_exact\(' | wc -l)
n8_h=$(printf '%s' "${LB7}" | grep -oE 'hash_cia\(&h, &cia_a_exact\); hash_cia\(&h, &cia_b_exact\);' | wc -l)
n8_st=$(printf '%s' "${LB7}" | grep -oE 'hash_cia\([^;]*cs->cia_[ab]|cs->cia_[ab]' | wc -l)
n8_x=$(grep -cE '^ \*   am_chipset_t\.cia_lazy_(debt|left) - ' "${MC}" || true)
if [ "${n8_decl}" -eq 1 ] && [ "${n8_ex}" -eq 1 ] && [ "${n8_all}" -eq 2 ] && [ "${n8_h}" -eq 1 ] && [ "${n8_st}" -eq 0 ] && [ "${n8_x}" -eq 2 ]; then
    pass "(8) line_barrier reads the two exact CIAs through am_chipset_cia_exact (CIA-A then CIA-B, into two locals), hashes their copies in the stored CIAs' place and names no cs->cia_a / cs->cia_b; cia_lazy_debt and cia_lazy_left are excluded by name (ADR-0022 A1 D5 O5, D6 (d))"
else
    fail "(8) line_barrier and the exact CIAs: two locals declared ${n8_decl} (want 1), the two calls in order ${n8_ex} (want 1), calls in all ${n8_all} (want 2), the copies hashed in order ${n8_h} (want 1), cs->cia_a/b named ${n8_st} (want 0), exclusions ${n8_x} (want 2)"
fi

if [ "${FAIL}" -eq 0 ]; then
    pass "the complete barrier hash covers every named field or names its exclusion, in its group order, with its taps and counter in their one place"
fi
exit "${FAIL}"
