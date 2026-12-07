#!/usr/bin/env bash
#
# check_component_observation.sh
#
# R0524 (ADR-0068 Amendment A1 D4, ratified 2026-10-04; register R-IC-OBS) -
# A COMPONENT'S HOST HALF OBSERVES NOTHING OUTSIDE ITS OWN HALF: a structural
# check, not a test (Roadmap v2.1 Sec 9B), made so that the rule R0523's
# audit found missing (finding F16) is read from the source on every verify.
# R0525 (ADR-0068 Amendment A2 D9, ratified 2026-10-04; register A-0068-AUDIT's
# disk part, R-IC-QUIET, C-0068-RPO) extends it with rows (10)-(15), for
# disk-image I/O: the unit's two halves, the board's access to the unit, the
# exporter's disk host half and the live reads of the medium's generation.
#
# ROWS - one numbered check each ([PASS]/[FAIL]):
#   (1) the port's header: every member of am_input_port_t carries exactly one
#       tag, [host] or [machine], and the tagged sets are the pinned ones
#       (10 host, 8 machine) - R4a
#   (2) the board's host half, the port: am_input_port.c's host group (the
#       three pushes, port_take and their helpers) - R1 (+ the host extras),
#       R2, R3, R4b-d, R6, R7 over the unit
#   (3) the board's machine half, the port: the boundary and what it calls -
#       R4c, R4d (it names no host member and calls no host function but
#       port_take); its reach stays check_input_boundary.sh (1) and (6)
#   (4) the board's host half, the bridge: am_input_bridge.c - R1, R2, R3, R6, R7
#   (5) the board's driver: kbd_input.c - R4b, R4d (g_port), R1/R2 on the host
#       functions, R3, R6, R7
#   (6) the exporter's host half: rx_parse_event - R1, R2, R6, R7
#   (7) Denise (prior art; R0526 extends it): am_denise.c - R1, R2, R3, R5, R6,
#       R7 with the one named exception E-PROF (F4 closed by ADR-0066 A1.D5),
#       R12 (the record is const to its consumers), R13 (the ring's words
#       have one writer each and the bus reads one flag at one site) and
#       R14 (the bus's side of the hand-off), over am_denise.c, am_bus.c,
#       am_machine.c and am_denise.h, and E-PROF's structural expiry over
#       am_engine_profile.h and the CMake files
#   (8) Paula's output (prior art; R0526 adds R12; R0527 adds R15): am_paula.c
#       - R1, R2, R3, R6, R7, R12, and R15 (Paula's back-edges) over am_bus.c,
#       am_machine.c, am_denise.c and every .c of src/ and tools/
#   (9) the board's access to the port: every use of kbd_input_port() in
#       src/hal and tools/ - R8, R5, with E-REFUSED, a member of the driver's
#       instruments list (ADR-0072 D9, R0528; the pin stands)
#   (10) the disk unit's header: every member of am_disk_io_t carries exactly
#       one tag, [host], [machine] or [published], the pinned sets (13 host,
#       3 machine, 5 published; 21 members) - R4a'
#   (11) the disk host half: am_disk_io.c's host group (persist, load,
#       retry_pending, stats) - R1 (+ the unit's extras: the whole unit names
#       no storage, UART or board identifier), R2, R3, R4b, R4c, R4d' (names no
#       machine-owned member, writes no machine-owned or published member,
#       takes no non-const alias of one, calls no machine-group function),
#       R6, R7
#   (12) the disk machine half: insert, reinsert, eject, publish,
#       published_generation and the one step they share - R4b, R4c, R4d' (it
#       names no host-owned member and calls no host-group function)
#   (13) the board's access to the unit - R10 (a)-(j) over main.c: g_disk_io
#       and g_disk_medium only where listed, the retired names gone, the card's
#       two calls each once in its adapter, the machine's insert and eject only
#       in the named exception E-RPO, ks_field's order (the port boundary, the
#       swap request, the publication, ks_persist - last), ks_disk_swap's call
#       order, and the cadence's input (ks_persist passes the unit nothing and
#       names no machine object) - and R5
#   (14) the exporter's disk host half: refexport.c - R9 (every load_file
#       destination, the insert block's order, medium2 only in the spare
#       expression, every assignment of ->inserted at a listed site)
#   (15) live reads of the medium's generation: R11 over src/hal and tools (the
#       research drivers aside) - the disk unit's machine half, the storage
#       unit's own view field, and E-STATUS-GEN, a member of the driver's
#       instruments list (ADR-0072 D9, R0528; the pin stands) - and R5
#
#   (16) (R0529, ADR-0071 D11) the disk swap's countdown unit: am_disk_swap.h/.c -
#       every member of am_disk_swap_t carries exactly one tag, [driver], the
#       pinned five (R4a''); the unit names no identifier of another process
#       and no am_disk_io, am_disk_select, storage, UART or board identifier,
#       includes only its own header, <stdint.h> and <stddef.h>, has no file-scope
#       or function-local state, defines exactly the eight functions and calls
#       nothing outside itself (R1, R2, R3, R4b, R6, R7); the header asserts the
#       floor at compile time (U4). R0529 also amends row (13): R10 (f), (h), (i)
#       and adds (k)-(o) - the swap's driver in main.c.
#
#   (17) (R0528, ADR-0072 D10) the presentation log: R16, R17, R18 over every .c
#       and .h of src/, include/ and tools/ - R16 where a sink is called and from
#       where the drain is called: (a) ->on_line(, ->on_frame(, ->on_sample( only
#       in am_bus_deliver_rows, am_bus_deliver_samples and am_bus_present; (b)
#       am_bus_present( only in the six listed functions; (c) the inline call
#       bus_pres_make_room( from the two producers only (E-PRES-FULL, whose expiry
#       at Components on Cores is the register row's); (d) the in-clock branches
#       guarded, in source order; (e) the closed list of 11 sink attach sites
#       outside src/machine and the log given only to guest_run_kickstart and
#       rx_run; (f) the refusals of am_bus_den_defer and am_bus_present_start;
#       (g) the board's field work (Form H): gov_field_at( called from ks_field with
#       the log's parity and the driver's one clock read, am_fb_rpi4_sink assigning
#       a non-NULL on_frame and main.c assigning none to the Kickstart sink; (h) the
#       governor's body naming no machine object - R17 each word of the log, the
#       three `flags` and Denise's latch have their writers BY OBJECT (the log
#       pointers, the slot pointers, the expression bus->pres) and by function -
#       R18 the driver's reads in guest_run_kickstart: the 20 paths, 40 sites, by
#       class (I instruments / B the driver's own step bookkeeping), read-only,
#       class (B)'s one file-scope destination g_ks_key_line, ks_on_status naming
#       no machine object. R0528 also AMENDS R14 (row (7)): am_bus_deliver_rows is
#       peek, bus_pres_push_row, release, ->on_line, release, ->on_frame and
#       am_bus_present calls ->on_line then ->on_frame; and R15 (a): am_bus_present_start
#       is a listed caller of am_bus_paula_sync. What none of them enforces is the
#       specification's section 2.5 (execution order, a sink's retention of the
#       borrowed pointer, a class (I) value's destination, memory ordering across
#       cores, a write through a void * alias, a sink called through a struct
#       held by value, the governor's identity with HEAD's, which T-DIFF and
#       T-PICT measure).
#
# RULES
#   R1 reach       a group names no identifier of another process
#                  (am_{machine,chipset,bus,cia,drive,memory,cpu,denise,paula,
#                  timing}_*, g_machine), except the row's own prefix and its
#                  named allowances; the port's host group also calls no
#                  am_kbd_*, no am_pointing_*, no callback (->observer,
#                  ->on_machine_reset, ->record) and no machine-group function
#   R2 receivers   every X-> / X. receiver is in the row's allow-list
#   R3 file scope  the non-const objects of the unit are exactly the row's list
#   R4 owner       (a) the header tags; (b) every function of am_input_port.c
#                  and kbd_input.c is in the group table (host, machine,
#                  wiring) and every listed function exists; (c) no
#                  declaration of am_input_port_t * but a parameter spelled
#                  "port"; (d) a host function names no machine-owned member,
#                  a machine function no host-owned member, the host group
#                  calls no machine function, the machine group no host
#                  function but port_take, kbd_input.c's host and machine
#                  functions name no member of g_port
#   R5 exceptions  a known violation is listed with its register row and owner;
#                  the check FAILS if a listed exception no longer matches
#                  (it cannot outlive its repair) and if a hit is not listed
#   R6 bare globals  the unit names none of G (the non-const extern objects of
#                  the headers of include/, src/ and tools/, derived here, not
#                  typed) nor a macro that expands to one, and declares no
#                  extern object itself
#   R7 local state every static inside a function body is a const object
#                  that is not a pointer
#   R8 port access every use of kbd_input_port() is one of the listed ones
#   R4a' / R4d' (R0525) the disk unit's owner tags ([host] [machine] [published])
#                  and the groups' reach, as R4a and R4d for the port
#   R9 exporter    (R0525) the exporter's script insert loads only into the
#                  buffer the machine does not hold: pinned textually
#   R10 unit access (R0525) the board's access to the disk unit, by counts,
#                  enclosing function and first-occurrence order in main.c
#   R11 generation reads (R0525) the identifier `generation` outside the
#                  listed places
#   R12 the record (R0526, ADR-0066 A1.D1) every function of am_denise.c and
#                  am_paula.c that takes a record - spelled am_den_record_t or
#                  struct am_den_record - takes it const, except the six
#                  writers named (am_den_record_open/_append/_close,
#                  am_pa_record_append/_close, am_paula_test_append), which
#                  must exist and must not take it const; no cast to a
#                  non-const record pointer and no memset/memcpy/memmove into
#                  the record outside them; the retired cursor names
#                  replayed_n and replayed_hpos occur nowhere in the model's
#                  sources. Closes R-IC-OBS-X (b) for the consumers' units
#   R13 the ring   (R0526, A1.D2, A1.D4) ring_w is assigned by the replay and
#                  init only, ring_r by am_denise_ring_release and init only,
#                  `valid` is gone from the row, peek takes const, the replay's
#                  one read of ring_r is its capacity guard, ring_overflow is
#                  assigned by the replay (1u) and init (0u) only, the
#                  continuation's cursor by init, the replay, the continuation
#                  and the reset-only processing only; the bus reads Denise's
#                  ring_overflow at exactly one site, bus_den_process, every
#                  other receiver of the name being paula, and names none of
#                  ring_w, ring_r, cont_*, valid. Restates R-IC-OBS-X (c) for
#                  Denise
#   R14 the hand-off (R0526, A1.D2 (c), A1.D3) am_bus_deliver_rows calls peek,
#                  on_line, release, on_frame once each, in that source order;
#                  no other function calls peek or release; bus_den_open
#                  carries both slot-return guards, each the whole condition of
#                  an if whose block raises den_record_overflow and returns
#   R15 Paula's back-edges (R0527, ADR-0067 A1.D1/D5; specs/paula_output.md
#                  Sec 2) the bus process and the machine read Paula's words at
#                  the fifteen listed sites and nowhere else: (a) callers,
#                  closed-world over the unit's call surface (am_pa_*(,
#                  am_paula_*() in every .c of src/ and tools/ but
#                  am_paula.c; (b) the reads of her words by function and
#                  count (ring_overflow x6, cursor x7, samples_produced x1,
#                  initialized x1), in am_bus.c and am_machine.c and no other
#                  .c, and none of ring_w, ring_cap, aud_flt_*, ring[ in any;
#                  am_denise.c names `paula` nowhere; (c) every read of the flag
#                  is the condition of an if that returns AM_ERROR_CAPACITY
#                  (breaks, in am_bus_den_wait), the flag is assigned nowhere in
#                  am_bus.c and am_machine.c (Paula's receivers) and once, = 1u
#                  in am_paula_process, in am_paula.c; (d) in enter_one_cck the
#                  flag is read after am_pa_record_append(; (e) the record
#                  members the unit names through rec, by function and count;
#                  (f) the record's pa, pa_n, pa_digest named outside the unit
#                  at four functions; (g) am_paula_t named in am_bus.c only as
#                  the pointer of bus_pa_through; (h) the status of
#                  am_paula_process is read once, by bus_pa_through's bare
#                  return;. Restates R-IC-OBS-X (c) for Paula; replaces nothing
#   E-PROF's structural expiry (R5, R0526) the instrument exists only in the
#                  research build: the header's macros are empty without
#                  AM_ENGINE_PROFILE, the counter's statement in am_denise.c is
#                  inside #ifdef AM_ENGINE_PROFILE, and am_engine_profile.c and
#                  the definition of AM_ENGINE_PROFILE occur only inside
#                  if(AMINDS_ENGINE_PROFILE) of src/hal/rpi4/CMakeLists.txt;
#                  if any fails the exception is reported expired
#
# NAMED EXCEPTIONS (R5): E-PROF - Denise's profile instrument, the global
# counter am_engine_prof_quiet_clocks and the macros AM_ENGINE_PROF_BEGIN/END,
# at the listed functions (Manifest Sec 16.3 lists "global mutable state" under
# No Hidden Coupling; register R-IC-OBS-X; owner R0526 until its freeze, then
# Components on Cores; kept by Francesco's decision Q4 of ADR-0066 A1, with the
# structural expiry above; F4, the lazy lookup table, was closed by A1.D5: the
# table is a constant expression); E-REFUSED - the board's status line reading
# the host-owned "refused" (main.c, owner R0528, register A-0068-AUDIT; since
# R0528 a member of the instruments' list, ADR-0072 D9, with its pin unchanged);
# (R0525) E-RPO - the measurement images' one insert from the drain,
# rpo_disk_drain_cb, in the non-Kickstart images (owner R0525, register
# C-0068-RPO, self-expiring); E-STATUS-GEN - the status line's read of the live
# medium's generation (guest.c, owner R0528, register A-0068-AUDIT; since R0528 a
# member of the instruments' list, ADR-0072 D9, with its pin unchanged).
#
# WHAT IT DOES NOT ENFORCE (register R-IC-OBS-X, owner Independent Components,
# trigger each later release's Gate 0; the lettering is the register's, which
# R0526 adopts - the earlier header lettered the same list differently): (a)
# state reached through a call into another unit - R1 sees identifiers of the
# listed prefixes only, R6 objects named in headers only; (b) the consumer
# writing into the record (R0523 F3) - closed for Denise's and Paula's units by
# R12, which sees parameter types and the two cast spellings, not data flow;
# (c) the bus reading its consumers' state back (F5) - restated for Denise by
# R13 (the flag at one site, the complete list of reads), restated for Paula
# by R15 (R0527); (d) L2, what a driver's schedule hands a component; (e) R3 accepts a
# file-scope "static const T *p"; (f) R4d does not see a libc call on the whole
# port (memset(port, ...)) from a machine-group function; (g) the exporter's
# script loader, inline in rx_run; (h) the board's reads at the LED, the drain
# and the status line other than "refused" (A-0068-AUDIT); and, new with R0526,
# (i) eight things of the Denise record and ring: (1) a store into a closed
# record by the producer outside am_denise.c and am_paula.c (am_bus.c,
# am_machine.c and am_chipset.c are outside R12's two units); (2) that release
# is called only after a successful peek; (3) execution order as against source
# order - a continue, goto or early return between the calls passes R14 and
# breaks the order (T-LEND sees it on the paths it drives); (4) what a sink
# does with a borrowed pointer after on_line returns; (5) memory ordering
# across cores; (6) the cursor's exemption from am_denise_reset and its
# clearing at reset-only processing, which are behaviour-neutral given the
# serial key; (7) that the capacity flag is read at the right time, the clock
# of the close (T-FULL); (8) a record reached through a byte-pointer or void *
# alias; P1-P8 re-read for Paula's pass at R0527 (ADR-0067 A1.D6: the
# producer's stores into her list, execution order, the flag's timing, a
# borrowed pointer, memory ordering, a whole-struct alias, the flag's
# permanence, the value claim). Outside the register's list, not enumerated there: the test suites,
# which are outside every row, and a second instance of am_input_port_t. The
# claim is L1 within this list.
#
# COMMENT-BLIND (R0387's rule), and a stripper that produces nothing FAILS the
# check that reads that file, with its number. Source-level: preprocessor lines
# are dropped and both branches of any #if are read. Mutation-tested at R0524's
# Gate 3 (releases/R0524_Input_Host_Halves/tests/host/
# mutate_component_observation.sh, M01-M59 less M22 - retired by R0526, F4
# being closed - and Q1-Q17, log in logs/) and, for
# rows (10)-(15) and the three assertions R0525 amended, at R0525's Gate 3
# (releases/R0525_Disk_Image_IO/tests/host/mutate_disk_observation.sh,
# D01-D62 and QD1-QD8, log in logs/); rows (7) and (8)'s R12-R14 and the E-PROF
# expiry, and the assertions R0526 amended, at R0526's Gate 3
# (releases/R0526_Denise_Record/tests/host/mutate_denise_record.sh,
# J01-J40, JE1-JE2 and JQ1-JQ8, log in logs/); R15 at R0527's Gate 3
# (releases/R0527_Paula_Output/tests/host/mutate_paula_backedge.sh,
# P01-P35 and PN1-PN5, log in logs/); row (17) and the amended R14 at R0528's
# Gate 3 (releases/R0528_Presentation/tests/host/mutate_presentation_check.sh,
# P01-P35 in the form ratified (Form H; P28, P29 and P33 are Form C's and are
# declared not applicable) with P32b and P34b, PN1, PN2 and PN2b, PQ1-PQ5
# declared, log in logs/).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }

echo "=== Checking each component observes nothing outside its own half (R0524, ADR-0068 A1 D4; R0525, A2 D9) ==="

command -v perl >/dev/null 2>&1 || { echo "  [FAIL] perl is required"; exit 1; }
out=$(perl - "${ROOT}" <<'PERL_EOF'
use strict;
use warnings;

my $ROOT = shift @ARGV or die "usage: co.pl <root>\n";
my $fail_any = 0;
my %reported;   # n -> 1 once a check has emitted its line (guards a double report)

sub emit {   # status (PASS|FAIL), check number, message
    my ($st, $n, $msg) = @_;
    print "$st\t$n\t$msg\n";
}

# ---------------------------------------------------------------- reading and stripping
sub slurp {
    my ($p) = @_;
    open(my $f, "<", $p) or return undef;
    local $/;
    my $t = <$f>;
    close $f;
    return $t;
}
# comments become a space; string and character literals are neutered to "" and ''
sub strip_all {
    my ($t) = @_;
    $t =~ s{ ("(?:\\.|[^"\\\n])*") | ('(?:\\.|[^'\\\n])*') | /\*.*?\*/ | //[^\n]* }
           { defined $1 ? '""' : defined $2 ? "''" : ' ' }gsex;
    return $t;
}
# preprocessor lines (with their continuations) dropped
sub drop_pp {
    my ($t) = @_;
    $t =~ s/^[ \t]*#(?:[^\n]*\\\n)*[^\n]*(?:\n|\z)/\n/mg;
    return $t;
}
sub blank { my ($t) = @_; return !defined($t) || $t !~ /\S/; }

# ---------------------------------------------------------------- the statement parser
# Statements at brace depth 0 of a comment-stripped, preprocessor-free text.
sub is_funcdef {
    my ($s) = @_;
    return 0 if $s =~ /^\s*(?:typedef|enum|_Static_assert)\b/;
    return $s =~ /^[^={;]*?\)\s*(?:__attribute__\s*\(\(.*?\)\)\s*)?\{/s ? 1 : 0;
}
sub parse_tu {
    my ($t) = @_;
    my @st;
    my ($depth, $start) = (0, undef);
    my $n = length $t;
    for (my $i = 0; $i < $n; $i++) {
        my $c = substr($t, $i, 1);
        if (!defined $start) {
            next if $c =~ /\s/;
            $start = $i;
        }
        if ($c eq '{') {
            $depth++;
        } elsif ($c eq '}') {
            $depth--;
            if ($depth == 0) {
                my $s = substr($t, $start, $i - $start + 1);
                if (is_funcdef($s)) { push @st, classify($s); $start = undef; }
            }
        } elsif ($c eq ';' && $depth == 0) {
            my $s = substr($t, $start, $i - $start + 1);
            push @st, classify($s);
            $start = undef;
        }
    }
    return @st;
}
sub classify {
    my ($s) = @_;
    $s =~ s/^\s+|\s+$//g;
    my %r = (text => $s);
    if ($s =~ /^(?:typedef|enum|_Static_assert)\b/ || $s =~ /^(?:struct|union)\s+\w*\s*\{/) {
        $r{kind} = 'non';
        return \%r;
    }
    if ($s =~ /\}$/ && is_funcdef($s)) {
        $r{kind} = 'func';
        ($r{name}) = $s =~ /(\w+)\s*\(/;
        my $b = index($s, '{');
        $r{sig} = substr($s, 0, $b);
        $r{body} = substr($s, $b);
        return \%r;
    }
    # a prototype: a ( before any = or {, after an identifier and not opening a (*declarator)
    my $head = $s;
    $head =~ s/[={].*//s;
    if ($head =~ /\w\s*\(\s*(?!\*)/ && $head !~ /\(\s*\*\s*\w+\s*\)/) {
        $r{kind} = 'non';
        return \%r;
    }
    # an object (or an extern declaration)
    $r{kind} = 'obj';
    my $decl = $s;
    $decl =~ s/\s*=.*//s;
    $decl =~ s/;\s*$//;
    my @parts;
    {
        my ($d, $cur) = (0, '');
        for my $ch (split //, $decl) {
            if ($ch eq '(' || $ch eq '[' || $ch eq '{') { $d++; }
            elsif ($ch eq ')' || $ch eq ']' || $ch eq '}') { $d--; }
            if ($ch eq ',' && $d == 0) { push @parts, $cur; $cur = ''; next; }
            $cur .= $ch;
        }
        push @parts, $cur;
    }
    my $first = $parts[0];
    $r{ptr} = ($first =~ /\*/) ? 1 : 0;
    my @names;
    for my $p (@parts) {
        my $q = $p;
        if ($q =~ /\(\s*\*\s*(\w+)\s*\)/) { push @names, $1; next; }
        $q =~ s/\[[^\]]*\]//g;
        $q =~ s/\s*:\s*\d+\s*$//;
        my ($nm) = $q =~ /(\w+)\s*$/;
        push @names, $nm if defined $nm;
    }
    $r{names} = \@names;
    my $f2 = $first;
    $f2 =~ s/\(\s*\*\s*\w+\s*\)\s*\(.*$//s;
    $f2 =~ s/\[[^\]]*\]//g;
    my @w = $f2 =~ /\w+/g;
    pop @w if @w && defined $names[0] && $w[-1] eq $names[0];
    $r{words} = \@w;
    $r{const} = (grep { $_ eq 'const' } @w) ? 1 : 0;
    $r{extern} = (grep { $_ eq 'extern' } @w) ? 1 : 0;
    return \%r;
}

# ---------------------------------------------------------------- common censuses
my $PROC = qr/am_(?:machine|chipset|bus|cia|drive|memory|cpu|denise|paula|timing)_[a-z0-9_]+/;
sub r1_hits {   # text, own-prefix regex or undef, allowances list -> sorted unique offenders
    my ($t, $own, @allow) = @_;
    my %h;
    for my $m ($t =~ /\b($PROC)\b/g) {
        next if defined $own && $m =~ /^$own/;
        next if grep { $_ eq $m } @allow;
        $h{$m} = 1;
    }
    $h{g_machine} = 1 if $t =~ /\bg_machine\b/;
    return sort keys %h;
}
sub receivers {   # text -> sorted unique receivers
    my ($t) = @_;
    my %h;
    while ($t =~ /(?<![\w.>])(\w+)(?:\s*\[[^\]]*\])*\s*(?:\.|->)\s*[A-Za-z_]/g) {
        my $r = $1;
        next if $r =~ /^\d/;
        $h{$r} = 1;
    }
    return sort keys %h;
}
sub r2_bad {   # text, allow-list -> receivers not allowed
    my ($t, @allow) = @_;
    my %a = map { $_ => 1 } @allow;
    return grep { !$a{$_} } receivers($t);
}
sub r7_bad {   # function-body text -> offending static statements
    my ($t) = @_;
    my @bad;
    while ($t =~ /\b(static|_Thread_local)\b([^;=]*)[=;]/g) {
        my ($kw, $rest) = ($1, $2);
        my $decl = "$kw $rest";
        my $d2 = $decl;
        $d2 =~ s/\[[^\]]*\]//g;
        my @w = $d2 =~ /\w+/g;
        my $isconst = (grep { $_ eq 'const' } @w) ? 1 : 0;
        my $isptr = ($decl =~ /\*/) ? 1 : 0;
        if (!$isconst || $isptr) { $decl =~ s/\s+/ /g; push @bad, $decl; }
    }
    return @bad;
}
sub extern_obj_decls {   # whole-TU text -> extern object declarations anywhere in it
    my ($t) = @_;
    my @d;
    while ($t =~ /\bextern\b([^;{}]*);/g) {
        my $x = $1;
        $x =~ s/=.*//s;
        push @d, "extern$x" if $x !~ /\(/;
    }
    return @d;
}

# ---------------------------------------------------------------- G: the non-const extern objects of the headers
sub find_files {
    my ($dir, $re) = @_;
    my @out;
    return @out unless -d $dir;
    my @stack = ($dir);
    while (@stack) {
        my $d = shift @stack;
        opendir(my $dh, $d) or next;
        for my $e (sort readdir $dh) {
            next if $e eq '.' || $e eq '..';
            my $p = "$d/$e";
            if (-d $p) { push @stack, $p; }
            elsif ($e =~ $re) { push @out, $p; }
        }
        closedir $dh;
    }
    return sort @out;
}
my (%G, %GMAC);
{
    my @hs;
    for my $d ("include", "src", "tools") { push @hs, find_files("$ROOT/$d", qr/\.h$/); }
    my @macro_lines;
    for my $h (@hs) {
        my $raw = slurp($h);
        next unless defined $raw;
        my $t = strip_all($raw);
        for my $s (parse_tu(drop_pp($t))) {
            next unless $s->{kind} eq 'obj' && $s->{extern} && !$s->{const};
            $G{$_} = 1 for @{$s->{names}};
        }
        # the #defines (continuation lines joined)
        my $j = $t;
        $j =~ s/\\\n/ /g;
        while ($j =~ /^[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?([^\n]*)/mg) {
            push @macro_lines, [$1, $3];
        }
    }
    for my $m (@macro_lines) {
        my ($nm, $body) = @$m;
        for my $g (keys %G) { if ($body =~ /\b\Q$g\E\b/) { $GMAC{$nm} = 1; last; } }
    }
}
sub r6_hits {   # text -> { name => count } over G and the macros of G
    my ($t) = @_;
    my %h;
    for my $g (sort(keys %G), sort(keys %GMAC)) {
        my $c = () = $t =~ /\b\Q$g\E\b/g;
        $h{$g} = $c if $c;
    }
    return %h;
}

# ---------------------------------------------------------------- per-file loading
my %FILE;   # path -> { raw, str (comments gone), code (no pp), st => [statements] }
# R0541 (ADR-0080 D2.1, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; specs/denise_core1_host.md 8.2; amended
# where it lives because a ratified rule changed src/machine): the files carry the cores schedule under AM_CORES. Every file is read in a
# CONFIGURATION VIEW, its AM_CORES* conditionals resolved and every other directive kept: OFF (none defined; $CORES_ON 0) is every default
# image's configuration, whose preprocessed text releases/R0541_Denise_Core1/tests/host/off_preprocessed_identity.sh (CS7) pins to the
# base's - rows (1)-(17) read it, unchanged; ON (AM_CORES, AM_CORES_CHECK and AM_CORES_SWITCH all defined; $CORES_ON 1) is read by row
# (7c), which runs R12, R13, R14, R15 and R17 again and requires their findings to be EXACTLY the declared differences of the cores
# schedule, each named with its decision. A finding that is not declared, or a declared one that is gone, fails (7c).
# [Annotated by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), D10 and SPEC 5.4: since R0543 the shipped image is image C, so "every
# default image's configuration" above is no longer all of them: the OFF view describes the host machine and every OFF-built image, (7c) the UNION for H,
# W and K, and row (7d) image C's own inventory (the 'C' view below). The text above is kept.]
our $CORES_ON = 0;
# [R0571, ADR-0092 D11, RATIFIED by Francesco 2026-11-24; spec 11.3] THE AM_EXT_DRIVES VIEW: every row reads the DEFAULT view (the option
# undefined) - the pins of rows (1)-(18) are the default image's and stand unchanged - and row (19) reads the XD view (defined), where the
# disk unit gains its `unit` member and the driver its DF1-DF3 sites. Resolved first, before the AM_CORES* views.
our $XD_ON = 0;
# [R0578, ADR-0086 Amendment A7.1, RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); specs/usb_two_players.txt revision 4, TP-3.8 (d)] THE TWO-PLAYERS VIEW: with $TP_ON set,
# every conditional on AM_CORES_USB_PAD2 is resolved ON before the other views (row (21) only); with $TP_ON 0 (every existing row, (7c) included) the text is NOT touched here,
# so each existing row reads exactly what it read before (the AM_CORES* views resolve the macro as they always did).
our $TP_ON = 0;
sub tp_view {
    my ($t) = @_;
    my (@out, @st);
    my $act = 1;
    for my $l (split /\n/, $t, -1) {
        if ($l =~ /^\s*#\s*(ifdef|ifndef)\s+AM_CORES_USB_PAD2\b/) { my $c = ($1 eq 'ifdef') ? 1 : 0; push @st, ['p', $act, $c]; $act = $act && $c; push @out, ''; next; }
        if ($l =~ /^\s*#\s*(ifdef|ifndef|if)\b/) { push @st, ['o', $act]; push @out, ($act ? $l : ''); next; }
        if ($l =~ /^\s*#\s*(else|elif)\b/ && @st) {
            if ($st[-1][0] eq 'p') { die "tp_view: an #elif inside an AM_CORES_USB_PAD2 conditional\n" if $1 eq 'elif'; $act = $st[-1][1] && !$st[-1][2]; push @out, ''; next; }
            push @out, ($st[-1][1] ? $l : ''); next;
        }
        if ($l =~ /^\s*#\s*endif\b/ && @st) { my $e = pop @st; $act = $e->[1]; push @out, ($e->[0] eq 'p' ? '' : ($e->[1] ? $l : '')); next; }
        push @out, ($act ? $l : '');
    }
    die "tp_view: an unclosed AM_CORES_USB_PAD2 conditional\n" if grep { $_->[0] eq 'p' } @st;
    return join("\n", @out);
}
sub xd_view {
    my ($t, $on) = @_;
    my (@out, @st);
    my $act = 1;
    for my $l (split /\n/, $t, -1) {
        if ($l =~ /^\s*#\s*(ifdef|ifndef)\s+AM_EXT_DRIVES\b/) { my $c = ($1 eq 'ifdef') ? $on : !$on; push @st, ['x', $act, $c ? 1 : 0]; $act = $act && $c; push @out, ''; next; }
        if ($l =~ /^\s*#\s*(ifdef|ifndef|if)\b/) { push @st, ['o', $act]; push @out, ($act ? $l : ''); next; }
        if ($l =~ /^\s*#\s*(else|elif)\b/ && @st) {
            if ($st[-1][0] eq 'x') { die "xd_view: an #elif inside an AM_EXT_DRIVES conditional\n" if $1 eq 'elif'; $act = $st[-1][1] && !$st[-1][2]; push @out, ''; next; }
            push @out, ($st[-1][1] ? $l : ''); next;
        }
        if ($l =~ /^\s*#\s*endif\b/ && @st) { my $e = pop @st; $act = $e->[1]; push @out, ($e->[0] eq 'x' ? '' : ($e->[1] ? $l : '')); next; }
        push @out, ($act ? $l : '');
    }
    # an unclosed AM_EXT_DRIVES conditional dies here; any other unclosed conditional is left to the AM_CORES* views, which fail closed on
    # it as before (R0543's mutant e3b, releases/R0543_Cores_Default_Flip/tests/host/mutate_observation_7d.sh)
    die "xd_view: an unclosed AM_EXT_DRIVES conditional\n" if grep { $_->[0] eq 'x' } @st;
    return join("\n", @out);
}
# R0543 (ADR-0082 D10, RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."); R-CORES-ONVIEW): a THIRD view, 'C' - exactly the macros image C defines
# (AM_CORES, and nothing else of the AM_CORES* family: not AM_CORES_CHECK, which no board image defines, and not AM_CORES_FRAME_HASH,
# AM_CORES_FORCE_WAIT, AM_CORES_SWITCH, which H, W and K define). Views 0 and 1 are read by the code below, which is NOT edited; the C view
# is read by cores_view_c, which evaluates every conditional that names an AM_CORES* macro (#if/#ifdef/#ifndef/#elif/#else, defined(),
# !, &&, ||, parentheses) against the macro set, fails closed on anything else, and keeps every other directive and line as the others do.
# [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.1 and SPEC 12.3: views 0, 1 and C resolve every AM_CORES_FLIP* conditional as UNDEFINED (the host machine, every OFF image, and
# the flip-off cores image C, typed -DAMINDS_FLIP_CORE=OFF after the freeze); a FOURTH view, 'F' - image C with AM_CORES_FLIP and AM_CORES_FLIP_CUT
# defined, the flip-core shipped image of the freeze - is read by row (7d) beside C, by the same fail-closed evaluator, its exact finding list derived
# by running. The text above is kept.]
our %VIEW_MACROS = ( C => { AM_CORES => 1 }, F => { AM_CORES => 1, AM_CORES_FLIP => 1, AM_CORES_FLIP_CUT => 1 } );
sub cores_eval_c {
    my ($kw, $rest, $view) = @_;
    my $m = $VIEW_MACROS{$view} or die "unknown configuration view '$view'\n";
    my $e = $rest;
    $e =~ s{//.*$}{}; $e =~ s{/\*.*?\*/}{}g; $e =~ s/^\s+|\s+$//g;
    if ($kw eq 'ifdef' || $kw eq 'ifndef') {
        die "cores_view_c: '#$kw $rest' is not a single macro\n" unless $e =~ /^(\w+)$/;
        my $d = $m->{$1} ? 1 : 0; return $kw eq 'ifdef' ? $d : 1 - $d;
    }
    $e =~ s{\bdefined\s*\(\s*(\w+)\s*\)|\bdefined\s+(\w+)}{ $m->{$1 // $2} ? 1 : 0 }ge;
    die "cores_view_c: cannot evaluate '#$kw $rest' (only defined(), !, &&, || and parentheses over AM_CORES* macros)\n" if $e !~ /^[01\s!&|()]*$/;
    return eval($e) ? 1 : 0;
}
sub cores_view_c {
    my ($t, $view) = @_;
    my (@out, @st);   # st: ['c', parent_active, taken_any, this_branch_active] | ['o', parent_active]
    my $act = 1;
    for my $l (split /\n/, $t, -1) {
        if ($l =~ /^\s*#\s*(ifdef|ifndef|if)\b(.*)$/) {
            my ($kw, $rest) = ($1, $2);
            if ($l =~ /(?:^|[^A-Za-z0-9_])AM_CORES\w*/) {
                my $c = cores_eval_c($kw, $rest, $view);
                push @st, ['c', $act, $c, $act && $c]; $act = $act && $c; push @out, ''; next;
            }
            push @st, ['o', $act]; push @out, ($act ? $l : ''); next;
        }
        if ($l =~ /^\s*#\s*(elif|else)\b(.*)$/ && @st) {
            my ($kw, $rest) = ($1, $2);
            if ($st[-1][0] eq 'c') {
                my $f = $st[-1];
                if ($kw eq 'else') { $f->[3] = $f->[1] && !$f->[2]; $f->[2] = 1; }
                else { my $c = ($l =~ /AM_CORES\w*/) ? cores_eval_c('if', $rest, $view) : die "cores_view_c: an #elif that names no AM_CORES* macro inside an AM_CORES* conditional\n";
                       $f->[3] = $f->[1] && !$f->[2] && $c; $f->[2] ||= $c; }
                $act = $f->[3]; push @out, ''; next;
            }
            push @out, ($st[-1][1] ? $l : ''); next;
        }
        if ($l =~ /^\s*#\s*endif\b/) {
            die "cores_view_c: unbalanced conditionals (an #endif with no open conditional)\n" unless @st;
            my $e = pop @st; $act = $e->[1];
            push @out, ($e->[0] eq 'c' ? '' : ($e->[1] ? $l : '')); next;
        }
        push @out, ($act ? $l : '');
    }
    die "cores_view_c: unbalanced conditionals\n" if @st;
    return join("\n", @out);
}
sub cores_view {
    my ($t, $on) = @_;
    return cores_view_c($t, $on) if defined $on && $on !~ /^[01]$/;
    my (@out, @st);
    my $act = 1;
    for my $l (split /\n/, $t, -1) {
        if ($l =~ /^\s*#\s*(ifdef|ifndef|if)\b/) {
            my $kw = $1;
            if ($l =~ /(?:^|[^A-Za-z0-9_])AM_CORES\w*/) {
                my $v = $kw eq 'ifndef' ? !$on : $on;
                $v = ($kw eq 'ifndef') ? 1 : 0 if $l =~ /(?:^|[^A-Za-z0-9_])AM_CORES_FLIP\w*/;   # [R0546, D16.1: AM_CORES_FLIP* undefined in views 0 and 1]
                push @st, ['c', $act, $v ? 1 : 0]; $act = $act && $v; push @out, ''; next;
            }
            push @st, ['o', $act, 0]; push @out, ($act ? $l : ''); next;
        }
        if ($l =~ /^\s*#\s*(else|elif)\b/ && @st) {
            if ($st[-1][0] eq 'c') { $act = $st[-1][1] && !$st[-1][2]; push @out, ''; next; }
            push @out, ($st[-1][1] ? $l : ''); next;
        }
        if ($l =~ /^\s*#\s*endif\b/ && @st) {
            my $e = pop @st; $act = $e->[1];
            push @out, ($e->[0] eq 'c' ? '' : ($e->[1] ? $l : '')); next;
        }
        push @out, ($act ? $l : '');
    }
    return join("\n", @out);
}
sub load {
    my ($rel) = @_;
    return $FILE{"$CORES_ON:$XD_ON:$TP_ON:$rel"} if $FILE{"$CORES_ON:$XD_ON:$TP_ON:$rel"};
    my $raw = slurp("$ROOT/$rel");
    $raw = tp_view($raw) if defined $raw && $TP_ON;   # [R0578] row (21) only
    $raw = xd_view($raw, $XD_ON) if defined $raw;   # [R0571]
    $raw = cores_view($raw, $CORES_ON) if defined $raw;
    my %f = (rel => $rel, raw => $raw);
    if (defined $raw) {
        $f{str} = strip_all($raw);
        $f{code} = drop_pp($f{str});
        $f{empty} = blank($f{code});
        $f{st} = [ parse_tu($f{code}) ];
    } else {
        $f{empty} = 1;
        $f{st} = [];
    }
    $FILE{"$CORES_ON:$XD_ON:$TP_ON:$rel"} = \%f;
    return \%f;
}
sub funcs { my ($f) = @_; return grep { $_->{kind} eq 'func' } @{$f->{st}}; }
sub load_raw_xd { my ($rel) = @_; my $raw = slurp("$ROOT/$rel"); return defined $raw ? xd_view($raw, 1) : undef; }   # [R0571] row (19)'s tag reads
sub stripper_fail {   # check number, file -> true (and the FAIL line emitted) when the text is missing
    my ($n, $f) = @_;
    if ($f->{empty}) {
        emit('FAIL', $n, "the comment stripper produced nothing ($f->{rel}) - refusing to pass on missing text");
        return 1;
    }
    return 0;
}

my $PORT_C = "src/hal/am_input_port.c";
my $PORT_H = "include/aminds/am_input_port.h";
my $BRIDGE = "src/hal/am_input_bridge.c";
my $DRV    = "src/hal/rpi4/kbd_input.c";
my $RX     = "tools/refexport/refexport.c";
my $DEN    = "src/machine/am_denise.c";
my $PAU    = "src/machine/am_paula.c";
my $MAIN   = "src/hal/rpi4/main.c";

# ---------------------------------------------------------------- the pinned tables (R4)
my @HOST_MEMBERS = qw(q tail head count refused recovering down refused_make reset_pending dev_pending);
my @MACH_MEMBERS = qw(kbd ptr observer observer_ctx on_machine_reset reset_ctx record record_ctx);
my %OWNER;
$OWNER{$_} = 'host' for @HOST_MEMBERS;
$OWNER{$_} = 'machine' for @MACH_MEMBERS;

my %GROUP_PORT = (
    am_input_port_push_key => 'host', am_input_port_push_reset => 'host', am_input_port_push_pointing => 'host',
    # [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D2.4 and Amends rows 9-10:] the disk menu's two host-group functions
    am_input_port_release_held => 'host', am_input_port_key_down => 'host',
    port_take => 'host', port_closed => 'host', port_refuse => 'host', port_enqueue => 'host',
    bit_get => 'host', bit_set => 'host', bit_clr => 'host',
    am_input_port_boundary => 'machine', port_key => 'machine', port_reset => 'machine', port_pointing => 'machine', port_record => 'machine',
    am_input_port_init => 'wiring',
);
my %GROUP_DRV = (
    sink_event => 'host', sink_reset => 'host', sink_pointing => 'host', kbd_input_poll => 'host',
    sink_host => 'host',                                   # [Amended by ADR-0086 (R0564), D1.4, D2.1, Amends row 8:] the fourth sink
    observe_key => 'machine', record_sink => 'machine',
    kbd_input_init => 'wiring', kbd_input_bind_pointing => 'wiring', kbd_input_bind_record => 'wiring',
    kbd_input_port => 'wiring', kbd_input_bridge => 'wiring', kbd_input_disk_select => 'wiring',
    kbd_input_disk_menu => 'wiring',                       # [Amended by ADR-0086 (R0564), D2.1:] the menu's wiring accessor
);

# R4a: the members of am_input_port_t with their tags, from the header's raw text
sub port_members {
    my ($raw) = @_;
    return (undef, "the header is missing") unless defined $raw;
    my ($body) = $raw =~ /typedef\s+struct\s+am_input_port\s*\{(.*?)\}\s*am_input_port_t\s*;/s;
    return (undef, "no struct am_input_port / am_input_port_t in the header") unless defined $body;
    my @mem;
    # drop comments to find declarations line by line, keeping each line's own comment
    my $acc = '';
    for my $line (split /\n/, $body) {
        my ($code, $cm) = ($line, '');
        # a block comment that spans several lines is not used by the struct (checked: members carry one-line comments)
        if ($line =~ m{^(.*?)/\*(.*?)\*/\s*$}) { ($code, $cm) = ($1, $2); }
        elsif ($line =~ m{^(.*?)/\*(.*)$}) { ($code, $cm) = ($1, $2); }
        next unless $code =~ /\S/;
        my @tags = $cm =~ /\[([a-z]+)\]/g;
        my @stmts = grep { /\S/ } split /;/, $code;
        for my $s (@stmts) {
            my @names;
            if ($s =~ /\(\s*\*\s*(\w+)\s*\)/) { push @names, $1; }
            else {
                my @ps = split /,/, $s;
                for my $p (@ps) {
                    my $q = $p;
                    $q =~ s/\[[^\]]*\]//g;
                    my ($nm) = $q =~ /(\w+)\s*$/;
                    push @names, $nm if defined $nm;
                }
            }
            push @mem, { name => $_, tags => [@tags] } for @names;
        }
    }
    return (\@mem, undef);
}

# ================================================================ the checks
my @PORT_HOST_ALLOW = qw(port e ev out cur);
my @HOST_FUNCS_MACHINE = grep { $GROUP_PORT{$_} eq 'machine' } keys %GROUP_PORT;
my @HOST_FUNCS_HOST = grep { $GROUP_PORT{$_} eq 'host' } keys %GROUP_PORT;

sub join_texts { my @s = @_; return join("\n", map { $_->{text} } @s); }
sub kind_list { my ($h, $k) = @_; return sort grep { $h->{$_} eq $k } keys %$h; }
sub plist { return @_ ? join(", ", @_) : "none"; }

# R4b over one file: every function is in a group; every listed function exists
sub r4b {
    my ($f, $tbl) = @_;
    my %have = map { $_->{name} => 1 } funcs($f);
    my @nogroup = sort grep { !exists $tbl->{$_} } keys %have;
    my @missing = sort grep { !$have{$_} } keys %$tbl;
    return (\@nogroup, \@missing);
}
# R4c: no declaration of am_input_port_t * other than a parameter spelled `port`
sub r4c {
    my ($text) = @_;
    my @bad;
    while ($text =~ /\bam_input_port_t\s*(?:const\s*)?\*\s*(?:const\s*)?(\w+)/g) { push @bad, $1 if $1 ne 'port'; }
    return @bad;
}
# R4d over a group: port->M for M of the other owner; calls into the other group
sub r4d_members {   # function statements, owner of the group -> list of "func.member"
    my ($fs, $own) = @_;
    my @pairs;
    for my $s (@$fs) {
        my %seen;
        while ($s->{text} =~ /\bport\s*->\s*(\w+)/g) {
            my $m = $1;
            my $o = $OWNER{$m};
            next unless defined $o;
            next if $o eq $own;
            push @pairs, "$s->{name}.$m" unless $seen{$m}++;
        }
    }
    return @pairs;
}
sub calls_of {   # text, names -> sorted unique called names
    my ($t, @names) = @_;
    my @out;
    for my $n (@names) { push @out, $n if $t =~ /(?<![\w])\Q$n\E\s*\(/; }
    return sort @out;
}
sub fn_calls_excluding_self {
    my ($s, @names) = @_;
    my $b = $s->{body};
    return calls_of($b, @names);
}

# ---------------------------------------------------------------- (1) the header
{
    my $n = 1;
    my $h = load($PORT_H);
    if (!stripper_fail($n, $h)) {
        my ($mem, $err) = port_members($h->{raw});
        if (!defined $mem) {
            emit('FAIL', $n, "R4a: $err");
        } else {
            my (@untagged, @multi, @bad, %tagged);
            for my $m (@$mem) {
                my @t = @{$m->{tags}};
                if (@t == 0) { push @untagged, $m->{name}; next; }
                if (@t > 1) { push @multi, $m->{name}; next; }
                if ($t[0] ne 'host' && $t[0] ne 'machine') { push @bad, "$m->{name}:[$t[0]]"; next; }
                $tagged{$m->{name}} = $t[0];
            }
            my @h = sort grep { $tagged{$_} eq 'host' } keys %tagged;
            my @m = sort grep { $tagged{$_} eq 'machine' } keys %tagged;
            my @eh = sort @HOST_MEMBERS;
            my @em = sort @MACH_MEMBERS;
            my $same = (join(",", @h) eq join(",", @eh)) && (join(",", @m) eq join(",", @em));
            if (!@untagged && !@multi && !@bad && $same && @$mem == 18) {
                emit('PASS', $n, "R4a: every one of the " . scalar(@$mem) . " members of am_input_port_t has exactly one tag, " . scalar(@h) . " [host] and " . scalar(@m) . " [machine], the sets the script pins (the function-pointer members parsed too)");
            } else {
                my @x;
                push @x, "no tag: " . plist(@untagged) if @untagged;
                push @x, "more than one tag: " . plist(@multi) if @multi;
                push @x, "a tag that is neither [host] nor [machine]: " . plist(@bad) if @bad;
                push @x, "the tagged sets differ from the pinned ones (host: " . join(" ", @h) . "; machine: " . join(" ", @m) . ")" if !$same;
                push @x, "member count " . scalar(@$mem) . " (want 18)" if @$mem != 18;
                emit('FAIL', $n, "R4a: " . join("; ", @x));
            }
        }
    }
}

# ---------------------------------------------------------------- (2) and (3) the port's two halves
{
    my $f = load($PORT_C);
    my @all = funcs($f);
    my ($e2, $e3) = (stripper_fail(2, $f), 0);
    $e3 = stripper_fail(3, $f);
    my %byname = map { $_->{name} => $_ } @all;
    my @host = grep { ($GROUP_PORT{$_->{name}} // '') eq 'host' } @all;
    my @mach = grep { ($GROUP_PORT{$_->{name}} // '') eq 'machine' } @all;
    my @wire = grep { ($GROUP_PORT{$_->{name}} // '') eq 'wiring' } @all;
    my @machine_names = grep { $GROUP_PORT{$_} eq 'machine' } keys %GROUP_PORT;
    my @host_names = grep { $GROUP_PORT{$_} eq 'host' } keys %GROUP_PORT;

    if (!$e2) {
        my $n = 2;
        my @x;
        my $text = join_texts(@host);
        # R1 + the host extras
        my @r1 = r1_hits($text, undef);
        push @x, "R1: the host group names " . join(", ", @r1) if @r1;
        my @kc;
        push @kc, $1 while $text =~ /\b(am_kbd_\w+)\s*\(/g;
        push @kc, $1 while $text =~ /\b(am_pointing_\w+)\s*\(/g;
        push @kc, "->$1" while $text =~ /->\s*(observer|on_machine_reset|record)\s*\(/g;
        push @kc, calls_of($text, grep { $_ ne '' } @machine_names);
        push @x, "R1 host extras: the host group calls " . join(", ", @kc) if @kc;
        # R2
        my @r2 = r2_bad($text, @PORT_HOST_ALLOW);
        push @x, "R2: receivers outside [" . join(" ", @PORT_HOST_ALLOW) . "]: " . join(", ", @r2) if @r2;
        # R3 over the whole TU
        my @objs = map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$f->{st}};
        push @x, "R3: non-const file-scope objects: " . join(", ", sort @objs) if @objs;
        # R4b
        my ($nogroup, $missing) = r4b($f, \%GROUP_PORT);
        push @x, "R4b: functions in no group: " . join(", ", @$nogroup) if @$nogroup;
        push @x, "R4b: listed functions that do not exist: " . join(", ", @$missing) if @$missing;
        # R4c over the host and wiring groups
        my @alias;
        for my $s (@host, @wire) { for my $a (r4c($s->{text})) { push @alias, "$s->{name}:$a"; } }
        push @x, "R4c: an alias of am_input_port_t * in " . join(", ", @alias) if @alias;
        # R4d, the host group
        my @pairs = r4d_members(\@host, 'host');
        push @x, "R4d: host functions naming machine-owned members: " . join(", ", @pairs) if @pairs;
        # R6, R7 over the whole TU
        my %h6 = r6_hits($f->{code});
        push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
        my @ext = extern_obj_decls($f->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (@all) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        if (!@x) {
            emit('PASS', $n, "am_input_port.c, the host half (" . join(" ", sort map { $_->{name} } @host) . "): names no identifier of another process and calls no model, callback or machine-half function (R1); its receivers are within [" . join(" ", @PORT_HOST_ALLOW) . "] (R2); no file-scope state (R3), no bare global (R6), no function-local state (R7) in the unit; every function is in a group (R4b); no alias of the port (R4c); no host function names a machine-owned member (R4d)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
    if (!$e3) {
        my $n = 3;
        my @x;
        my @alias;
        for my $s (@mach) { for my $a (r4c($s->{text})) { push @alias, "$s->{name}:$a"; } }
        push @x, "R4c: an alias of am_input_port_t * in " . join(", ", @alias) if @alias;
        my @pairs = r4d_members(\@mach, 'machine');
        push @x, "R4d: machine functions naming host-owned members (function.member): " . join(", ", @pairs) if @pairs;
        my @hc;
        for my $s (@mach) {
            my @c = calls_of($s->{body}, grep { $_ ne 'port_take' } @host_names);
            push @hc, map { "$s->{name}->$_" } @c;
        }
        push @x, "R4d: machine functions calling host functions other than port_take: " . join(", ", @hc) if @hc;
        my ($nogroup, $missing) = r4b($f, \%GROUP_PORT);
        push @x, "R4b: the group table does not match the unit (no group: " . plist(@$nogroup) . "; missing: " . plist(@$missing) . ")" if @$nogroup || @$missing;
        if (!@x) {
            emit('PASS', $n, "am_input_port.c, the machine half (" . join(" ", sort map { $_->{name} } @mach) . "): names no host-owned member (R4d), calls no host-group function but port_take (R4d), declares no alias of the port (R4c); its reach stays check_input_boundary.sh (1) and (6)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (4) the bridge
{
    my $n = 4;
    my $f = load($BRIDGE);
    if (!stripper_fail($n, $f)) {
        my @x;
        my @r1 = r1_hits($f->{code}, undef);
        push @x, "R1: names " . join(", ", @r1) if @r1;
        my @r2 = r2_bad(join_texts(funcs($f)), qw(b ev));
        push @x, "R2: receivers outside [b ev]: " . join(", ", @r2) if @r2;
        my @objs = map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$f->{st}};
        push @x, "R3: non-const file-scope objects: " . join(", ", sort @objs) if @objs;
        my %h6 = r6_hits($f->{code});
        push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
        my @ext = extern_obj_decls($f->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (funcs($f)) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        if (!@x) {
            emit('PASS', $n, "am_input_bridge.c (the whole file): names no identifier of another process (R1); receivers only b and ev (R2); no file-scope state (R3), no bare global (R6), no function-local state (R7)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (5) the driver
{
    my $n = 5;
    my $f = load($DRV);
    if (!stripper_fail($n, $f)) {
        my @x;
        my ($nogroup, $missing) = r4b($f, \%GROUP_DRV);
        push @x, "R4b: functions in no group: " . join(", ", @$nogroup) if @$nogroup;
        push @x, "R4b: listed functions that do not exist: " . join(", ", @$missing) if @$missing;
        my @gp;
        my @hostfn = grep { ($GROUP_DRV{$_->{name}} // '') eq 'host' } funcs($f);
        for my $s (funcs($f)) {
            my $g = $GROUP_DRV{$s->{name}} // '';
            next unless $g eq 'host' || $g eq 'machine';
            push @gp, $s->{name} if $s->{text} =~ /\bg_port\s*(?:\.|->)/;
        }
        push @x, "R4d: host or machine functions naming a member of g_port: " . join(", ", @gp) if @gp;
        my $ht = join_texts(@hostfn);
        my @r1 = r1_hits($ht, undef);
        push @x, "R1: the host functions name " . join(", ", @r1) if @r1;
        my @r2 = r2_bad($ht);
        push @x, "R2: the host functions have receivers (none allowed): " . join(", ", @r2) if @r2;
        my @objs = sort map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$f->{st}};
        my $want = join(",", sort qw(g_bridge g_port g_disk_select g_disk_menu));   # [Amended by ADR-0086 (R0564), D2.1:] g_disk_menu
        push @x, "R3: the non-const file-scope objects are [" . join(" ", @objs) . "], want [g_bridge g_disk_menu g_disk_select g_port]" if join(",", @objs) ne $want;
        my %h6 = r6_hits($f->{code});
        push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
        my @ext = extern_obj_decls($f->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (funcs($f)) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        if (!@x) {
            emit('PASS', $n, "kbd_input.c: every function is in a group (R4b); no host or machine function names a member of g_port (R4d); the host functions (" . join(" ", sort map { $_->{name} } @hostfn) . ") name no identifier of another process and have no receiver (R1, R2); the file-scope objects are exactly g_bridge, g_port, g_disk_select (R3); no bare global (R6), no function-local state (R7)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (6) the exporter's host half
{
    my $n = 6;
    my $f = load($RX);
    if (!stripper_fail($n, $f)) {
        my ($fn) = grep { $_->{name} eq 'rx_parse_event' } funcs($f);
        if (!$fn) {
            emit('FAIL', $n, "rx_parse_event not found in $RX");
        } else {
            my @x;
            my @r1 = r1_hits($fn->{text}, undef);
            push @x, "R1: names " . join(", ", @r1) if @r1;
            my @r2 = r2_bad($fn->{text}, qw(ev));
            push @x, "R2: receivers outside [ev]: " . join(", ", @r2) if @r2;
            my %h6 = r6_hits($fn->{text});
            push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
            my @ext = extern_obj_decls($fn->{text});
            push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
            my @r7 = r7_bad($fn->{body});
            push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
            if (!@x) {
                emit('PASS', $n, "refexport.c, rx_parse_event (the exporter's host half): names no identifier of another process (R1), receiver only ev (R2), no bare global (R6), no function-local state (R7); the script loader, inline in rx_run, is not covered (R-IC-OBS-X)");
            } else {
                emit('FAIL', $n, join("; ", @x));
            }
        }
    }
}

# ---------------------------------------------------------------- R0526 (ADR-0066 Amendment A1): R12, R13, R14 and E-PROF's structural expiry
# (specs/denise_record.md Sec 6). Names, groups, write positions and the TEXTUAL order of
# statements - see WHAT IT DOES NOT ENFORCE (i)-(viii).
sub load_pp {   # path -> comment-stripped text WITH its preprocessor lines, or undef when unreadable/empty
    my ($rel) = @_;
    my $raw = slurp("$ROOT/$rel");
    return undef unless defined $raw;
    $raw = cores_view($raw, $CORES_ON);   # R0541: the configuration view (above)
    my $t = strip_all($raw);
    return blank($t) ? undef : $t;
}
sub strip_cmake {   # a CMake file's comments (# to end of line) become a space; quoted text is left as it is
    my ($t) = @_;
    $t =~ s/#[^\n]*/ /g;
    return $t;
}
sub split_params {   # a function's sig -> its parameter texts (top-level commas), "" for (void)/()
    my ($sig, $name) = @_;
    return () unless $sig =~ /\b\Q$name\E\s*\(/g;
    my $from = pos($sig);
    my $to = rindex($sig, ')');
    return () if $to < $from;
    my $in = substr($sig, $from, $to - $from);
    my @p;
    my ($d, $cur) = (0, '');
    for my $ch (split //, $in) {
        if ($ch eq '(' || $ch eq '[') { $d++; } elsif ($ch eq ')' || $ch eq ']') { $d--; }
        if ($ch eq ',' && $d == 0) { push @p, $cur; $cur = ''; next; }
        $cur .= $ch;
    }
    push @p, $cur;
    return @p;
}
sub record_param {   # parameter text -> (has a record, is const)
    my ($p) = @_;
    return (0, 0) unless $p =~ /\bam_den_record(?:_t)?\b/;
    my $before = substr($p, 0, $-[0]);
    return (1, $before =~ /\bconst\b/ ? 1 : 0);
}
sub balanced {   # text, offset of an opening bracket -> the text inside it (brackets balanced), or undef
    my ($t, $o) = @_;
    my $open = substr($t, $o, 1);
    my $close = $open eq '(' ? ')' : $open eq '{' ? '}' : undef;
    return undef unless defined $close;
    my $d = 0;
    for (my $i = $o; $i < length $t; $i++) {
        my $c = substr($t, $i, 1);
        if ($c eq $open) { $d++; } elsif ($c eq $close) { $d--; return substr($t, $o + 1, $i - $o - 1) if $d == 0; }
    }
    return undef;
}
# R12 - the record is const to its consumers; its writers are named. Returns a list of messages (empty: holds).
my %R12_W = (
    # [Amended by ADR-0066 Amendment A2 (R0562 proposal A, the sealing helper), RATIFIED by Francesco 2026-11-15 ("R0562 A: ratifico"), Decision 5: am_den_record_seal joins the writers (its whole body is `rec->closed = 1u;`); the history above is kept.]
    'src/machine/am_denise.c' => [qw(am_den_record_open am_den_record_append am_den_record_close am_den_record_seal)],
    'src/machine/am_paula.c'  => [qw(am_pa_record_append am_pa_record_close am_paula_test_append)],
);
sub r12 {   # loaded file -> messages
    my ($f) = @_;
    my @x;
    my %W = map { $_ => 1 } @{ $R12_W{$f->{rel}} };
    my %have = map { $_->{name} => $_ } funcs($f);
    # (a) every function with a record parameter that is not a writer takes it const
    my @nonconst;
    for my $s (funcs($f)) {
        next if $W{$s->{name}};
        for my $p (split_params($s->{sig}, $s->{name})) {
            my ($has, $const) = record_param($p);
            push @nonconst, $s->{name} if $has && !$const;
        }
    }
    if (@nonconst) { my %u = map { $_ => 1 } @nonconst; push @x, "R12 (a): takes the record non-const but is not a listed writer: " . join(", ", sort keys %u); }
    # (b) every writer exists, and takes its record non-const
    my (@stale, @constw);
    for my $w (sort keys %W) {
        if (!$have{$w}) { push @stale, $w; next; }
        my $any = 0;
        for my $p (split_params($have{$w}{sig}, $w)) {
            my ($has, $const) = record_param($p);
            if ($has) { $any = 1; push @constw, $w if $const; }
        }
        push @constw, $w unless $any;
    }
    push @x, "R12 (b): the writer list is STALE - no function " . join(", ", @stale) . " in $f->{rel}; remove the entry" if @stale;
    push @x, "R12 (b): a listed writer has no writable record parameter: " . join(", ", @constw) if @constw;
    # (c) outside the writers' bodies: no cast to a non-const record pointer, no libc write whose first argument is the record
    my $out = join("\n", map { $_->{text} } grep { $_->{kind} ne 'func' || !$W{$_->{name}} } @{$f->{st}});
    my $ncast = () = $out =~ /\(\s*(?:struct\s+)?am_den_record(?:_t)?\s*\*\s*\)/g;
    push @x, "R12 (c): $ncast cast(s) to a non-const record pointer outside the writers" if $ncast;
    my $nmem = () = $out =~ /\b(?:memset|memcpy|memmove)\s*\(\s*(?:&\s*rec\b|\(\s*(?:void|uint8_t|char)\s*\*\s*\)\s*rec\b|rec\b)/g;
    push @x, "R12 (c): $nmem memset/memcpy/memmove into the record outside the writers" if $nmem;
    return @x;
}
sub r12_cursor_names {   # (d): the retired cursor names, anywhere in the model's sources and headers
    my @hits;
    my @files = (find_files("$ROOT/src/machine", qr/\.c$/), find_files("$ROOT/src/hal", qr/\.c$/), find_files("$ROOT/include/aminds", qr/\.h$/));
    for my $p (@files) {
        my $raw = slurp($p);
        next unless defined $raw;
        my $t = strip_all($raw);
        for my $nm ($t =~ /\b(replayed_n|replayed_hpos)\b/g) { (my $r = $p) =~ s/^\Q$ROOT\E\///; push @hits, "$nm in $r"; }
    }
    return @hits;
}
# R13 helpers
sub asg_re {   # member name -> a regex that matches one assignment of it
    my ($m) = @_;
    return qr/(?:->|\.)\s*\Q$m\E\b(?:\s*\[[^\]]*\])*\s*(?:\+\+|--|<<=|>>=|[-+*\/%&|^]=|=(?!=))|(?:\+\+|--)\s*(?:\w+\s*(?:->|\.)\s*)*\Q$m\E\b/;
}
sub by_unit {   # loaded file, regex -> { function-or-"(file scope)" => count }
    my ($f, $re) = @_;
    my %c;
    for my $s (@{$f->{st}}) {
        my $k = $s->{kind} eq 'func' ? $s->{name} : '(file scope)';
        my $n = () = $s->{text} =~ /$re/g;
        $c{$k} += $n if $n;
    }
    return %c;
}
sub cnt_str { my %h = @_; return %h ? join(", ", map { "$_ x$h{$_}" } sort keys %h) : "none"; }
sub same_counts {   # got hash ref, expected hash ref
    my ($g, $e) = @_;
    return 0 unless join("|", map { "$_=$g->{$_}" } sort keys %$g) eq join("|", map { "$_=$e->{$_}" } sort keys %$e);
    return 1;
}
sub r13_denise {   # loaded am_denise.c, its header text -> messages
    my ($f, $hdr) = @_;
    my @x;
    my %asg_w = by_unit($f, asg_re('ring_w'));
    push @x, "R13 (a): ring_w is assigned at [" . cnt_str(%asg_w) . "] (want exactly am_denise_replay x1 and am_denise_init x1)" unless same_counts(\%asg_w, { am_denise_replay => 1, am_denise_init => 1 });
    my %occ_w = by_unit($f, qr/\bring_w\b/);
    my %ok_w = map { $_ => 1 } qw(am_denise_init am_denise_replay am_denise_ring_peek am_denise_ring_release am_denise_last_row);
    my @bad_w = sort grep { !$ok_w{$_} } keys %occ_w;
    push @x, "R13 (a): ring_w occurs outside the replay, init, peek, release and the test-only last_row: " . join(", ", @bad_w) if @bad_w;
    my %asg_r = by_unit($f, asg_re('ring_r'));
    push @x, "R13 (b): ring_r is assigned at [" . cnt_str(%asg_r) . "] (want exactly am_denise_ring_release x1 and am_denise_init x1)" unless same_counts(\%asg_r, { am_denise_ring_release => 1, am_denise_init => 1 });
    my %occ_r = by_unit($f, qr/\bring_r\b/);
    my %ok_r = map { $_ => 1 } qw(am_denise_init am_denise_replay am_denise_ring_peek am_denise_ring_release);
    my @bad_r = sort grep { !$ok_r{$_} } keys %occ_r;
    push @x, "R13 (b): ring_r occurs outside init, the replay's guard, peek and release: " . join(", ", @bad_r) if @bad_r;
    my $nvalid = () = $f->{code} =~ /\bvalid\b/g;
    push @x, "R13 (c): the identifier valid occurs $nvalid time(s) in am_denise.c" if $nvalid;
    if (defined $hdr) {
        my ($row) = $hdr =~ /typedef\s+struct\s+am_den_row\s*\{(.*?)\}\s*am_den_row_t\s*;/s;
        if (!defined $row) { push @x, "R13 (c): no struct am_den_row / am_den_row_t in am_denise.h"; }
        elsif ($row =~ /\bvalid\b/) { push @x, "R13 (c): am_den_row_t has a valid member"; }
    }
    my ($peek) = grep { $_->{name} eq 'am_denise_ring_peek' } funcs($f);
    if (!$peek) { push @x, "R13 (d): am_denise_ring_peek does not exist"; }
    else {
        my @p = split_params($peek->{sig}, 'am_denise_ring_peek');
        push @x, "R13 (d): am_denise_ring_peek's first parameter is not const am_denise_t *" unless @p && $p[0] =~ /^\s*const\s+am_denise_t\s*\*\s*\w*\s*$/;
    }
    my ($rep) = grep { $_->{name} eq 'am_denise_replay' } funcs($f);
    if ($rep) {
        my $nr = () = $rep->{text} =~ /\bring_r\b/g;
        my ($ok, $conds) = (0, 0);
        while ($rep->{body} =~ /\bif\s*\(/g) {
            my $c = balanced($rep->{body}, $+[0] - 1);
            next unless defined $c && $c =~ /\bring_r\b/;
            $conds++;
            $ok++ if $c =~ /\bring_w\b/ && $c =~ /\bAM_DEN_RING\b/;
        }
        push @x, "R13 (e): in am_denise_replay ring_r occurs $nr time(s) in $conds if-condition(s), $ok of them the guard with ring_w and AM_DEN_RING (want exactly 1, 1, 1)" unless $nr == 1 && $conds == 1 && $ok == 1;
    } else { push @x, "R13 (e): am_denise_replay does not exist"; }
    my %asg_o = by_unit($f, asg_re('ring_overflow'));
    push @x, "R13 (f): ring_overflow is assigned at [" . cnt_str(%asg_o) . "] (want exactly am_denise_replay x1 and am_denise_init x1)" unless same_counts(\%asg_o, { am_denise_replay => 1, am_denise_init => 1 });
    my %occ_o = by_unit($f, qr/\bring_overflow\b/);
    my @bad_o = sort grep { $_ ne 'am_denise_replay' && $_ ne 'am_denise_init' } keys %occ_o;
    push @x, "R13 (f): ring_overflow occurs outside the replay and init: " . join(", ", @bad_o) if @bad_o;
    if ($rep) {
        my $n1 = () = $rep->{body} =~ /\bring_overflow\s*=\s*1u\b/g;
        push @x, "R13 (f): the replay does not assign ring_overflow = 1u exactly once" unless $n1 == 1;
    }
    my ($ini) = grep { $_->{name} eq 'am_denise_init' } funcs($f);
    if ($ini) {
        my $n0 = () = $ini->{body} =~ /\bring_overflow\s*=\s*0u\b/g;
        push @x, "R13 (f): init does not assign ring_overflow = 0u exactly once" unless $n0 == 1;
    }
    my %ok_c = map { $_ => 1 } qw(am_denise_init am_denise_replay am_denise_continue am_denise_process_reset_only);
    for my $m (qw(cont_serial cont_hpos cont_n)) {
        my %a = by_unit($f, asg_re($m));
        my @ba = sort grep { !$ok_c{$_} } keys %a;
        push @x, "R13 (g): $m is assigned outside init, replay, continue and reset-only processing: " . join(", ", @ba) if @ba;
        my %o = by_unit($f, qr/\b\Q$m\E\b/);
        my @bo = sort grep { !$ok_c{$_} } keys %o;
        push @x, "R13 (g): $m occurs outside init, replay, continue and reset-only processing: " . join(", ", @bo) if @bo;
    }
    return @x;
}
sub r13_bus {   # loaded am_bus.c, am_machine.c -> messages
    my @fs = @_;
    my @x;
    my (@recv_bad, @den);
    for my $f (@fs) {
        for my $s (@{$f->{st}}) {
            my $k = ($s->{kind} eq 'func' ? $s->{name} : '(file scope)');
            my $total = () = $s->{text} =~ /\bring_overflow\b/g;
            next unless $total;
            my @r = $s->{text} =~ /\b(\w+)\s*(?:->|\.)\s*ring_overflow\b/g;
            push @recv_bad, "$f->{rel}:$k has $total occurrence(s) but " . scalar(@r) . " with an immediate receiver" if @r != $total;
            for my $r (@r) {
                if ($r eq 'denise') { push @den, "$f->{rel}:$k"; }
                elsif ($r ne 'paula') { push @recv_bad, "$f->{rel}:$k reads ring_overflow through the receiver '$r'"; }
            }
        }
    }
    push @x, "R13 (h): " . join("; ", @recv_bad) if @recv_bad;
    push @x, "R13 (h): the bus reads Denise's ring_overflow at [" . (@den ? join(", ", @den) : "nowhere") . "] (want exactly one site, src/machine/am_bus.c:bus_den_process)" unless @den == 1 && $den[0] eq 'src/machine/am_bus.c:bus_den_process';
    for my $f (@fs) {
        my @h;
        for my $id (qw(ring_w ring_r cont_serial cont_hpos cont_n valid)) {
            my $n = () = $f->{code} =~ /\b\Q$id\E\b/g;
            push @h, "$id x$n" if $n;
        }
        push @x, "R13 (i): $f->{rel} names Denise's own words: " . join(", ", @h) if @h;
    }
    return @x;
}
sub r14 {   # loaded am_bus.c, am_machine.c, am_denise.c -> messages
    my ($bus, $mach, $den) = @_;
    my @x;
    # R0528 (ADR-0072 D10, specification 2.1): AMENDED where it lives, because a ratified rule changed. The old text: "am_bus_deliver_rows calls
    # peek, on_line, release, on_frame once each, in that source order". New: in am_bus_deliver_rows the tokens are am_denise_ring_peek( x1,
    # bus_pres_push_row( x1, am_denise_ring_release( x2, ->on_line( x1, ->on_frame( x1, in the source order peek, push, release (the log
    # branch's), on_line, release, on_frame; and am_bus_present calls ->on_line( x1 then ->on_frame( x1 in that order. "No other function
    # calls peek or release" stands.
    my ($dr) = grep { $_->{name} eq 'am_bus_deliver_rows' } funcs($bus);
    if (!$dr) { push @x, "R14 (a): am_bus_deliver_rows does not exist in am_bus.c"; }
    else {
        my @tok = (['peek', qr/\bam_denise_ring_peek\s*\(/], ['push', qr/\bbus_pres_push_row\s*\(/], ['release', qr/\bam_denise_ring_release\s*\(/],
                   ['on_line', qr/->\s*on_line\s*\(/], ['on_frame', qr/->\s*on_frame\s*\(/]);
        my @seq;
        for my $t (@tok) { while ($dr->{body} =~ /$t->[1]/g) { push @seq, [$-[0], $t->[0]]; } }
        my $got = join(" ", map { $_->[1] } sort { $a->[0] <=> $b->[0] } @seq);
        push @x, "R14 (a): am_bus_deliver_rows has the tokens in the source order [$got], want [peek push release on_line release on_frame] (am_denise_ring_peek( x1, bus_pres_push_row( x1, am_denise_ring_release( x2, ->on_line( x1, ->on_frame( x1)" unless $got eq 'peek push release on_line release on_frame';
    }
    my ($pr) = grep { $_->{name} eq 'am_bus_present' } funcs($bus);
    if (!$pr) { push @x, "R14 (a): am_bus_present does not exist in am_bus.c"; }
    else {
        my @seq;
        for my $t (['on_line', qr/->\s*on_line\s*\(/], ['on_frame', qr/->\s*on_frame\s*\(/]) { while ($pr->{body} =~ /$t->[1]/g) { push @seq, [$-[0], $t->[0]]; } }
        my $got = join(" ", map { $_->[1] } sort { $a->[0] <=> $b->[0] } @seq);
        # [R0555 / ADR-0085 D4.4, D4.7, Amends row 10 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): in the cores views am_bus_present
        #  holds the drain behind Denise (its cores branch) before today's drain - the sink invocations stay in am_bus_present, twice each.
        #  Amended where it lives; the OFF view (view 0) is unchanged.]
        my $want14 = $CORES_ON eq '0' ? 'on_line on_frame' : 'on_line on_frame on_line on_frame';
        push @x, "R14 (a): am_bus_present calls the sinks in the order [$got], want [$want14]" unless $got eq $want14;
    }
    my @other;
    for my $f ($bus, $mach, $den) {
        for my $s (funcs($f)) {
            next if $f->{rel} eq 'src/machine/am_bus.c' && $s->{name} eq 'am_bus_deliver_rows';
            push @other, "$f->{rel}:$s->{name}" if $s->{body} =~ /\bam_denise_ring_(?:release|peek)\s*\(/;
        }
    }
    push @x, "R14 (a): the ring's peek or release is called from a function other than am_bus_deliver_rows: " . join(", ", @other) if @other;
    my ($bo) = grep { $_->{name} eq 'bus_den_open' } funcs($bus);
    if (!$bo) { push @x, "R14 (b): bus_den_open does not exist in am_bus.c"; }
    else {
        my $b = $bo->{body};
        $b =~ s/\s+/ /g;
        my %guards = (
            "Denise's slot guard" => 'bus->den_n_pending != 0u && next == bus->den_pending',
            "Paula's slot guard"  => 'bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u',
        );
        for my $g (sort keys %guards) {
            my ($n, $good) = (0, 0);
            while ($b =~ /\bif\s*\(/g) {
                my $cstart = $+[0] - 1;
                my $c = balanced($b, $cstart);
                next unless defined $c;
                (my $cn = $c) =~ s/^\s+|\s+$//g;
                next unless $cn eq $guards{$g};
                $n++;
                my $after = $cstart + length($c) + 2;
                $after++ while $after < length($b) && substr($b, $after, 1) eq ' ';
                next unless substr($b, $after, 1) eq '{';
                my $blk = balanced($b, $after);
                $good++ if defined $blk && $blk =~ /bus->chipset->den_record_overflow = 1u/ && $blk =~ /\breturn;/;
            }
            push @x, "R14 (b): bus_den_open: $g occurs $n time(s) with $good conforming block(s) (want exactly 1: the whole condition of an if whose block raises den_record_overflow and returns)" unless $n == 1 && $good == 1;
        }
    }
    return @x;
}
# R15 - Paula's back-edges (R0527, ADR-0067 Amendment A1.D1/D5; specs/paula_output.md section 2). Returns messages (empty: holds).
# (a) the callers, closed-world over the unit's call surface; (b) the reads of Paula's words, by function and count, in every .c of
# src/ and tools/; (c) every read of the flag is a failure or a stop, and the flag has one writer; (d) the flag is read after the
# TAP; (e) the record's members the unit reads; (f) the record's Paula list named outside the unit; (g) the type is never copied;
# (h) the status of am_paula_process is read once, by a bare stop.
sub r15_norm { my ($t) = @_; $t =~ s/\s+/ /g; $t =~ s/^ | $//g; return $t; }
sub r15_files {   # every .c under src/ and tools/, relative paths
    my @r;
    for my $d ("src", "tools") {
        for my $p (find_files("$ROOT/$d", qr/\.c$/)) { (my $x = $p) =~ s/^\Q$ROOT\E\///; push @r, $x; }
    }
    return @r;
}
sub r15_cmp {   # label, got hash ref, want hash ref -> messages
    my ($lab, $g, $w) = @_;
    my @m;
    for my $k (sort keys %{{ %$g, %$w }}) {
        my ($gv, $wv) = ($g->{$k} // 0, $w->{$k} // 0);
        next if $gv == $wv;
        if ($gv == 0) { push @m, "$lab: the entry $k (want $wv) is STALE - found none; remove the entry"; }
        elsif ($wv == 0) { push @m, "$lab: $k occurs $gv time(s) and is not listed"; }
        else { push @m, "$lab: $k occurs $gv time(s) (want $wv)"; }
    }
    return @m;
}
sub r15_count_by_func {   # loaded file, regex (one capture or none: counted as key) , key prefix -> { "prefix:function" => n }
    my ($f, $re, $pre) = @_;
    my %c;
    for my $s (@{$f->{st}}) {
        my $k = $s->{kind} eq 'func' ? $s->{name} : '(file scope)';
        my $n = () = $s->{text} =~ /$re/g;
        $c{"$pre$k"} += $n if $n;
    }
    return %c;
}
sub r15 {   # loaded am_paula.c, am_bus.c, am_machine.c, am_denise.c -> messages
    my ($pau, $bus, $mach, $den) = @_;
    my @x;
    my ($B, $M) = ('src/machine/am_bus.c', 'src/machine/am_machine.c');
    my @files;
    for my $rel (r15_files()) {
        next if $rel eq 'src/machine/am_paula.c';
        my $f = load($rel);
        # R0541: a unit that is wholly under AM_CORES (src/machine/am_cores.c) is empty in the OFF view by design (CS7 pins it to nothing);
        # it is read in the ON view by row (7c). Any other empty unit still fails.
        if ($f->{empty} && !$CORES_ON && $rel eq "src/machine/am_cores.c" && defined $f->{raw}) { next; }
        if ($f->{empty}) { push @x, "R15: cannot read or strip $rel - refusing to pass on missing text"; next; }
        push @files, $f;
    }
    # the names a Paula pointer has: `paula`, and the local that bus_pa_through declares with the type (g)
    my %PN = (paula => 1, p => 1);
    my ($bpt) = grep { $_->{name} eq 'bus_pa_through' } funcs($bus);
    if ($bpt) { $PN{$_} = 1 for $bpt->{body} =~ /\bam_paula_t\s*\*\s*(\w+)/g; }
    my $pnre = join('|', map { quotemeta } sort keys %PN);

    # ---- (a) callers
    my %want_calls = (
        'am_paula_process'       => ["$B:bus_pa_through"],
        'am_paula_ring_free'     => ["$B:bus_pa_through"],
        'am_paula_sample_at'     => ["$B:am_bus_deliver_samples"],
        'am_pa_record_append'    => ["$B:enter_one_cck", "$B:bus_pa_append_reset"],
        'am_pa_record_close'     => ["$B:bus_rec_close"],
        'bus_pa_through'         => ["$B:bus_den_hand_over", "$B:am_bus_den_wait", "$B:am_bus_paula_sync"],
        # R0528 (ADR-0072 D1; Gate 3 finding - the specification's guard table did not list it): am_bus_present_start runs the synchronisation an
        # audio-sink attach runs, so that nothing Paula produced earlier is delivered after the log starts; its call is a listed caller of the sync.
        # am_machine_reset became a wrapper over the static machine_reset (as am_machine_step is over machine_step), which holds the sync call
        'am_bus_paula_sync'      => ["$B:bus_audio_change", "$B:am_bus_present_start", "$M:machine_reset", "$M:am_machine_step", "$M:am_machine_line_advance"],
        'am_bus_deliver_samples' => ["$B:enter_one_cck", "$B:bus_pa_through", "$B:am_bus_paula_sync"],
        'am_paula_init'          => ["$M:am_machine_init_with_profile"],
        'am_bus_paula_start'     => ["$M:am_machine_init_with_profile"],
    );
    my (%got_calls, %fam);
    for my $f (@files) {
        for my $s (funcs($f)) {
            for my $tok (keys %want_calls) {
                my $n = () = $s->{body} =~ /\b\Q$tok\E\s*\(/g;
                $got_calls{"$tok\@$f->{rel}:$s->{name}"} += $n if $n;
            }
            for my $t ($s->{body} =~ /\b(am_pa(?:ula)?_\w+)\s*\(/g) { $fam{$t} = 1 unless $want_calls{$t} && $t =~ /^am_pa/; }
        }
    }
    my %wc;
    for my $tok (keys %want_calls) { $wc{"$tok\@$_"} = 1 for @{$want_calls{$tok}}; }
    push @x, r15_cmp("R15 (a): a call of a token at a function", \%got_calls, \%wc);
    push @x, "R15 (a): the unit's call surface is closed - called outside it: " . join(", ", sort keys %fam) if %fam;

    # ---- (b) the reads of Paula's words, in every .c but am_paula.c and am_denise.c
    # R0528 (ADR-0072 D3 (b)): the machine reset's body is the static machine_reset; am_machine_reset is its wrapper (it drains after it), as
    # am_machine_step wraps machine_step. The flag read pinned at "am_machine_reset" is therefore at machine_reset, at the same count.
    my %want_reads = (
        "ring_overflow\@$B:enter_one_cck" => 1, "ring_overflow\@$B:bus_audio_change" => 1, "ring_overflow\@$B:am_bus_den_wait" => 1,
        "ring_overflow\@$M:machine_reset" => 1, "ring_overflow\@$M:am_machine_step" => 1, "ring_overflow\@$M:am_machine_line_advance" => 1,
        "cursor\@$B:bus_den_open" => 1, "cursor\@$B:am_bus_den_defer" => 1, "cursor\@$B:bus_pa_through" => 3, "cursor\@$M:machine_paula_idle" => 2,
        "samples_produced\@$M:machine_paula_idle" => 1,
        "initialized\@$B:am_bus_paula_start" => 1,
    );
    my %got_reads;
    my @forb;
    my $den_paula = () = $den->{code} =~ /\bpaula\b/g;
    push @x, "R15 (b): am_denise.c names `paula` $den_paula time(s) in code (Denise reads none of Paula's words)" if $den_paula;
    for my $f (@files) {
        next if $f->{rel} eq 'src/machine/am_denise.c';
        for my $s (@{$f->{st}}) {
            my $k = $s->{kind} eq 'func' ? $s->{name} : '(file scope)';
            my $t = $s->{text};
            my $tot = () = $t =~ /\bring_overflow\b/g;
            my $den_r = () = $t =~ /\bdenise\s*(?:->|\.)\s*ring_overflow\b/g;
            $got_reads{"ring_overflow\@$f->{rel}:$k"} += $tot - $den_r if $tot - $den_r;
            my $cur = () = $t =~ /\b(?:$pnre)\s*(?:->|\.)\s*cursor\b/g;
            $got_reads{"cursor\@$f->{rel}:$k"} += $cur if $cur;
            my $sp = () = $t =~ /\bsamples_produced\b/g;
            $got_reads{"samples_produced\@$f->{rel}:$k"} += $sp if $sp;
            my $in = () = $t =~ /\bpaula\s*(?:->|\.)\s*initialized\b/g;
            $got_reads{"initialized\@$f->{rel}:$k"} += $in if $in;
        }
        for my $id (qw(ring_w ring_cap aud_flt_bq aud_flt_op)) {
            my $n = () = $f->{code} =~ /\b\Q$id\E\b/g;
            push @forb, "$id x$n in $f->{rel}" if $n;
        }
        my $nr = () = $f->{code} =~ /(?:->|\.)\s*ring\s*\[/g;
        push @forb, "ring[ x$nr in $f->{rel}" if $nr;
    }
    push @x, r15_cmp("R15 (b): a read of Paula's word at a function", \%got_reads, \%want_reads);
    push @x, "R15 (b): names a word of Paula's that no listed read uses: " . join("; ", @forb) if @forb;

    # ---- (c) a read of the flag is a failure or a stop; the flag has one writer
    for my $f ($bus, $mach) {
        for my $s (funcs($f)) {
            my $b = $s->{body};
            my $total = () = $b =~ /\b(?:$pnre)\s*(?:->|\.)\s*ring_overflow\b/g;
            next unless $total;
            my ($covered, @bad) = (0);
            my $want = $s->{name} eq 'am_bus_den_wait' ? 'break;' : 'return AM_ERROR_CAPACITY;';
            while ($b =~ /\bif\s*\(/g) {
                my $cstart = $+[0] - 1;
                my $c = balanced($b, $cstart);
                next unless defined $c;
                my $nf = () = $c =~ /\b(?:$pnre)\s*(?:->|\.)\s*ring_overflow\b/g;
                next unless $nf;
                $covered += $nf;
                my $after = $cstart + length($c) + 2;
                $after++ while $after < length($b) && substr($b, $after, 1) =~ /\s/;
                my $stmt;
                if (substr($b, $after, 1) eq '{') { my $blk = balanced($b, $after); $stmt = defined $blk ? r15_norm($blk) : '?'; }
                else { my $e = index($b, ';', $after); $stmt = $e < 0 ? '?' : r15_norm(substr($b, $after, $e - $after + 1)); }
                push @bad, "the controlled statement is `$stmt`, want `$want`" if $stmt ne $want;
            }
            push @x, "R15 (c): $f->{rel}:$s->{name} has " . ($total - $covered) . " read(s) of Paula's ring_overflow outside the condition of an if" if $covered != $total;
            push @x, "R15 (c): $f->{rel}:$s->{name}: " . join("; ", @bad) if @bad;
        }
    }
    my $asg1 = qr/\b(\w+)\s*(?:->|\.)\s*ring_overflow\b(?:\s*\[[^\]]*\])*\s*(?:\+\+|--|<<=|>>=|[-+*\/%&|^]=|=(?!=))/;
    my $asg2 = qr/(?:\+\+|--)\s*(?:\w+\s*(?:->|\.)\s*)*(\w+)\s*(?:->|\.)\s*ring_overflow\b/;
    for my $f ($bus, $mach) {
        my @a;
        for my $s (@{$f->{st}}) {
            my $k = $s->{kind} eq 'func' ? $s->{name} : '(file scope)';
            for my $re ($asg1, $asg2) { while ($s->{text} =~ /$re/g) { push @a, "$k" if $PN{$1}; } }
        }
        push @x, "R15 (c): Paula's ring_overflow is assigned in $f->{rel} at [" . join(", ", @a) . "] (want nowhere)" if @a;
    }
    {
        my %a;
        for my $s (@{$pau->{st}}) {
            my $k = $s->{kind} eq 'func' ? $s->{name} : '(file scope)';
            for my $re ($asg1, $asg2) { while ($s->{text} =~ /$re/g) { $a{$k}++; } }
        }
        push @x, "R15 (c): ring_overflow is assigned in am_paula.c at [" . cnt_str(%a) . "] (want exactly am_paula_process x1)" unless same_counts(\%a, { am_paula_process => 1 });
        my ($pp) = grep { $_->{name} eq 'am_paula_process' } funcs($pau);
        push @x, "R15 (c): the one assignment of ring_overflow in am_paula_process is not `= 1u`" if $pp && ($pp->{body} =~ /(?:->|\.)\s*ring_overflow\s*=(?!=)\s*([^;]*);/ ? r15_norm($1) ne '1u' : 1);
    }

    # ---- (d) the flag is read after the TAP in enter_one_cck
    {
        my ($ec) = grep { $_->{name} eq 'enter_one_cck' } funcs($bus);
        if (!$ec) { push @x, "R15 (d): enter_one_cck does not exist in am_bus.c"; }
        else {
            my ($ap) = ($ec->{body} =~ /\bam_pa_record_append\s*\(/g ? $-[0] : undef);
            my ($fl) = ($ec->{body} =~ /\bring_overflow\b/g ? $-[0] : undef);
            push @x, "R15 (d): in enter_one_cck the flag is not read after am_pa_record_append(" unless defined $ap && defined $fl && $ap < $fl;
        }
    }

    # ---- (e) the record's members Paula's unit reads, by function and count
    {
        my %want = (
            'am_paula_process:serial' => 4, 'am_paula_process:pa_n' => 3, 'am_paula_process:pa' => 1, 'am_paula_process:closed' => 1,
            'am_paula_process:frame' => 1, 'am_paula_process:vpos' => 1,
            'am_pa_record_append:closed' => 1, 'am_pa_record_append:pa' => 1, 'am_pa_record_append:pa_n' => 3,
            'am_pa_record_close:pa' => 1, 'am_pa_record_close:pa_digest' => 1, 'am_pa_record_close:pa_n' => 3,
        );
        my %got;
        for my $s (funcs($pau)) {
            for my $m ($s->{body} =~ /\brec\s*(?:->|\.)\s*(\w+)/g) { $got{"$s->{name}:$m"}++; }
        }
        push @x, r15_cmp("R15 (e): a member of the record named through rec in am_paula.c", \%got, \%want);
    }

    # ---- (f) the record's Paula list, named outside the unit
    # [Amended by ADR-0066 Amendment A2 (R0562 proposal A), RATIFIED by Francesco 2026-11-15 ("R0562 A: ratifico"), Decision 5: the READER SET of the two record digests is pinned
    # here too - Denise's `digest` and the popped copy's `paula_digest`, matched through the spellings rec->digest, c->digest, c.digest, rec->paula_digest and c.paula_digest - by function
    # and count: zeroed in am_den_record_open and written in am_den_record_close; copied in bus_den_closed_push (rec->digest read once, c->digest and c->paula_digest written);
    # read in line_barrier and in the reset-digest drain (am_machine_line_barriers) from the popped copy; NOWHERE ELSE. A digest read added to a path that runs with no line
    # (bus_rec_close's skip path, the hand-over, the worker) is a count that is not listed. The pa_digest entries are the unchanged ones.]
    {
        my %want = (
            'pa_n@src/machine/am_denise.c:am_den_record_open' => 1, 'pa_digest@src/machine/am_denise.c:am_den_record_open' => 1,
            "pa_digest\@$B:bus_den_closed_push" => 1, "pa_n\@$B:bus_pa_through" => 1, "pa_n\@$M:machine_paula_idle" => 1,
            'digest@src/machine/am_denise.c:am_den_record_open' => 1, 'digest@src/machine/am_denise.c:am_den_record_close' => 1,
            "digest\@$B:bus_den_closed_push" => 2, "paula_digest\@$B:bus_den_closed_push" => 1,
            "digest\@$M:line_barrier" => 1, "paula_digest\@$M:line_barrier" => 1,
            "digest\@$M:am_machine_line_barriers" => 1, "paula_digest\@$M:am_machine_line_barriers" => 1,
        );
        my %got;
        for my $f (@files) {
            for my $s (@{$f->{st}}) {
                my $k = $s->{kind} eq 'func' ? $s->{name} : '(file scope)';
                for my $m ($s->{text} =~ /(?:->|\.)\s*(pa|pa_n|pa_digest)\b/g) { $got{"$m\@$f->{rel}:$k"}++; }
                for my $m ($s->{text} =~ /\b(?:rec|c)\s*(?:->|\.)\s*(digest|paula_digest)\b/g) { $got{"$m\@$f->{rel}:$k"}++; }
            }
        }
        push @x, r15_cmp("R15 (f): the record's Paula list (pa, pa_n, pa_digest) and the two record digests (digest, paula_digest) named outside the unit", \%got, \%want);
    }

    # ---- (g) the type
    for my $f ($bus, $mach) {
        my $all = () = $f->{code} =~ /\bam_paula_t\b/g;
        my $ptr = () = $f->{code} =~ /\bam_paula_t\s*\*\s*\w+/g;
        my $want = $f->{rel} eq $B ? 1 : 0;
        push @x, "R15 (g): $f->{rel} names am_paula_t $all time(s), $ptr as a pointer declaration (want $want, the pointer of bus_pa_through)" unless $all == $want && $ptr == $want;
    }
    if ($bpt && ($bpt->{body} =~ /\bam_paula_t\b/g ? 0 : 1)) { push @x, "R15 (g): bus_pa_through does not name am_paula_t"; }

    # ---- (h) the status of am_paula_process
    if (!$bpt) { push @x, "R15 (h): bus_pa_through does not exist in am_bus.c"; }
    else {
        my $b = $bpt->{body};
        my ($pname) = $b =~ /\bam_paula_t\s*\*\s*(\w+)/;   # the local Paula pointer, whatever it is called (a rename is legitimate)
        $pname = 'p' unless defined $pname;
        my $nst = () = $b =~ /\bst\b/g;
        my $ndecl = () = $b =~ /\bam_status_t\s+st\s*;/g;
        my $nasg = () = $b =~ /\bst\s*=\s*am_paula_process\s*\(/g;
        my $ncall = () = $b =~ /\bam_paula_process\s*\(/g;
        my ($nif, $ngood) = (0, 0);
        while ($b =~ /\bif\s*\(/g) {
            my $cstart = $+[0] - 1;
            my $c = balanced($b, $cstart);
            next unless defined $c;
            next unless r15_norm($c) eq "st != AM_OK || $pname->cursor.serial == s";
            $nif++;
            my $after = $cstart + length($c) + 2;
            $after++ while $after < length($b) && substr($b, $after, 1) =~ /\s/;
            my $e = index($b, ';', $after);
            $ngood++ if $e >= 0 && r15_norm(substr($b, $after, $e - $after + 1)) eq 'return;';
        }
        push @x, "R15 (h): in bus_pa_through st occurs $nst time(s) (want 3: the declaration, the assignment from am_paula_process, the one condition), declared $ndecl, assigned from the call $nasg, the call occurs $ncall time(s)" unless $nst == 3 && $ndecl == 1 && $nasg == 1 && $ncall == 1;
        push @x, "R15 (h): bus_pa_through has $nif if(s) whose condition is `st != AM_OK || $pname->cursor.serial == s`, $ngood of them with the bare statement `return;` (want exactly 1 of each)" unless $nif == 1 && $ngood == 1;
    }
    return @x;
}
# E-PROF's structural expiry (R5, with the exception): the instrument exists only in the research build
sub eprof_expiry {   # loaded am_denise.c's text with preprocessor lines (undef when unreadable) -> messages
    my ($dentxt) = @_;
    my @x;
    my $h = load_pp("include/aminds/am_engine_profile.h");
    if (!defined $h) { push @x, "E-PROF (a): include/aminds/am_engine_profile.h cannot be read"; }
    else {
        my @l = split /\n/, $h;
        my ($depth, $open_d, $else_i, $end_i, $found) = (0, undef, undef, undef, 0);
        for my $i (0 .. $#l) {
            if ($l[$i] =~ /^\s*#\s*(ifdef|ifndef|if)\b(.*)$/) {
                if (!$found && $1 eq 'ifdef' && $2 =~ /^\s*AM_ENGINE_PROFILE\s*$/) { $found = 1; $open_d = $depth; }
                $depth++;
            } elsif ($l[$i] =~ /^\s*#\s*else\b/) {
                $else_i = $i if $found && !defined $else_i && $depth == $open_d + 1;
            } elsif ($l[$i] =~ /^\s*#\s*endif\b/) {
                $depth--;
                if ($found && !defined $end_i && $depth == $open_d) { $end_i = $i; last; }
            }
        }
        if (!defined $else_i || !defined $end_i) { push @x, "E-PROF (a): no #ifdef AM_ENGINE_PROFILE ... #else ... #endif in am_engine_profile.h"; }
        else {
            my $non = join("\n", @l[$else_i + 1 .. $end_i - 1]);
            push @x, "E-PROF (a): AM_ENGINE_PROF_BEGIN is not an empty #define in the non-profile branch of am_engine_profile.h" unless $non =~ /^\s*#\s*define\s+AM_ENGINE_PROF_BEGIN\s*\(\s*id\s*,\s*cls_expr\s*\)\s*$/m;
            push @x, "E-PROF (a): AM_ENGINE_PROF_END is not an empty #define in the non-profile branch of am_engine_profile.h" unless $non =~ /^\s*#\s*define\s+AM_ENGINE_PROF_END\s*\(\s*id\s*\)\s*$/m;
        }
    }
    if (!defined $dentxt) { push @x, "E-PROF (b): src/machine/am_denise.c cannot be read"; }
    else {
        my @pos;
        while ($dentxt =~ /\bam_engine_prof_quiet_clocks\s*\+=/g) { push @pos, $-[0]; }
        if (@pos != 1) { push @x, "E-PROF (b): the statement am_engine_prof_quiet_clocks += occurs " . scalar(@pos) . " time(s) in am_denise.c (want 1)"; }
        else {
            my ($prev, $next);
            while ($dentxt =~ /^[ \t]*#[ \t]*(\w+)([^\n]*)$/mg) {
                my ($dir, $rest, $at) = ($1, $2, $-[0]);
                if ($at < $pos[0]) { $prev = "$dir$rest"; }
                elsif (!defined $next) { $next = $dir; }
            }
            push @x, "E-PROF (b): am_engine_prof_quiet_clocks += is not enclosed by #ifdef AM_ENGINE_PROFILE and the next #endif in am_denise.c" unless defined $prev && defined $next && $prev =~ /^ifdef\s+AM_ENGINE_PROFILE\s*$/ && $next eq 'endif';
        }
    }
    # (c) and (d): the build files
    my @cm;
    for my $d ("src", "tools") { push @cm, find_files("$ROOT/$d", qr/(?:^|\/)CMakeLists\.txt$|\.cmake$/); }
    push @cm, "$ROOT/CMakeLists.txt" if -f "$ROOT/CMakeLists.txt";
    my $prof_file = "$ROOT/src/hal/rpi4/CMakeLists.txt";
    my (@c_bad, @d_bad);
    my $saw_prof_file = 0;
    for my $p (@cm) {
        my $raw = slurp($p);
        if (!defined $raw) { (my $r = $p) =~ s/^\Q$ROOT\E\///; push @c_bad, "$r cannot be read"; next; }
        $saw_prof_file = 1 if $p eq $prof_file;
        my $t = strip_cmake($raw);
        my @lines = split /\n/, $t;
        my $guard = '';
        (my $rel = $p) =~ s/^\Q$ROOT\E\///;
        for my $i (0 .. $#lines) {
            if ($lines[$i] =~ /^(?:if|else|endif)\(/) { $guard = $lines[$i]; $guard =~ s/\s+$//; }
            if ($lines[$i] =~ /am_engine_profile\.c\b/) {
                push @c_bad, "$rel:" . ($i + 1) . " (guard '$guard')" unless $p eq $prof_file && $guard eq 'if(AMINDS_ENGINE_PROFILE)';
            }
            if ($lines[$i] =~ /(?:add_compile_definitions|target_compile_definitions|(?:^|[\s"'])-D)[^\n]*\bAM_ENGINE_PROFILE\b/ || $lines[$i] =~ /(?:^|[\s"'])-DAM_ENGINE_PROFILE\b/) {
                push @d_bad, "$rel:" . ($i + 1) . " (guard '$guard')" unless $p eq $prof_file && $guard eq 'if(AMINDS_ENGINE_PROFILE)';
            }
        }
    }
    push @x, "E-PROF (c): src/hal/rpi4/CMakeLists.txt is not among the build files read" unless $saw_prof_file;
    push @x, "E-PROF (c): am_engine_profile.c is named outside src/hal/rpi4/CMakeLists.txt's if(AMINDS_ENGINE_PROFILE) block: " . join("; ", @c_bad) if @c_bad;
    push @x, "E-PROF (d): AM_ENGINE_PROFILE is defined outside src/hal/rpi4/CMakeLists.txt's if(AMINDS_ENGINE_PROFILE) block: " . join("; ", @d_bad) if @d_bad;
    return @x;
}

# ---------------------------------------------------------------- (7) Denise (prior art; R0526: R12, R13, R14, the E-PROF expiry; F4 closed)
{
    my $n = 7;
    my $f = load($DEN);
    if (!stripper_fail($n, $f)) {
        my @x;
        my @r1 = r1_hits($f->{code}, qr/am_denise_/);
        push @x, "R1: names " . join(", ", @r1) if @r1;
        my @fns = funcs($f);
        my @r2 = r2_bad(join_texts(@fns), qw(den rec row e out));
        push @x, "R2: receivers outside [den rec row e out]: " . join(", ", @r2) if @r2;
        # R3: the non-const file-scope objects are the empty set (F4, the lazy table, closed by ADR-0066 A1.D5: the table is const)
        my @unlisted = sort map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$f->{st}};
        push @x, "R3: non-const file-scope objects: " . join(", ", @unlisted) if @unlisted;
        # R6 + R5: the named exception E-PROF
        my %want = (
            'am_engine_prof_quiet_clocks@den_replay_range' => 1,
            'AM_ENGINE_PROF_BEGIN@den_tick' => 1, 'AM_ENGINE_PROF_END@den_tick' => 1,
            'AM_ENGINE_PROF_BEGIN@den_quiet_run' => 1, 'AM_ENGINE_PROF_END@den_quiet_run' => 1,
            'AM_ENGINE_PROF_BEGIN@den_replay_range' => 2, 'AM_ENGINE_PROF_END@den_replay_range' => 2,
        );
        my %got;
        for my $s (@fns) {
            my %h = r6_hits($s->{text});
            $got{"$_\@$s->{name}"} = $h{$_} for keys %h;
        }
        my %file_scope_hits;
        {
            my $outside = join("\n", map { $_->{text} } grep { $_->{kind} ne 'func' } @{$f->{st}});
            my %h = r6_hits($outside);
            $got{"$_\@(file scope)"} = $h{$_} for keys %h;
        }
        my @un6 = sort grep { !exists $want{$_} } keys %got;
        my @st6 = sort grep { !exists $got{$_} || $got{$_} != $want{$_} } keys %want;
        push @x, "R6: names a bare global or its macro at a site E-PROF does not list: " . join(", ", map { "$_ x$got{$_}" } @un6) if @un6;
        push @x, "R5: exception E-PROF (owner R0526 until its freeze, then Components on Cores; R-IC-OBS-X) is STALE or changed at " . join(", ", map { "$_ (listed $want{$_}, found " . ($got{$_} // 0) . ")" } @st6) . "; update or remove the exception" if @st6;
        my @ext = extern_obj_decls($f->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (@fns) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        # R12 (the record is const to its consumers) over this unit, and (d) over the model's sources
        push @x, r12($f);
        push @x, map { "R12 (d): the retired cursor name $_" } r12_cursor_names();
        # R13, R14 and the expiry read the bus, the machine and the headers; a file that cannot be read fails the row
        my ($bus, $mach) = (load("src/machine/am_bus.c"), load("src/machine/am_machine.c"));
        my $denh = load("include/aminds/am_denise.h");
        my @unread = map { $_->{rel} } grep { $_->{empty} } ($bus, $mach, $denh);
        if (@unread) { push @x, "cannot read " . join(", ", @unread) . " (R13 (c), (h), (i) and R14 read them): refusing to pass on missing text"; }
        else {
            push @x, r13_denise($f, $denh->{code});
            push @x, r13_bus($bus, $mach);
            push @x, r14($bus, $mach, $f);
        }
        push @x, eprof_expiry(load_pp($DEN));
        if (!@x) {
            emit('PASS', $n, "am_denise.c (prior art, R0526): names no identifier of another process but its own am_denise_* (R1); receivers within [den rec row e out] (R2); no mutable file-scope state - the collision table is const and the named exception F4 is closed (R3); the only bare globals are the named exception E-PROF, the profile instrument am_engine_prof_quiet_clocks (1) and AM_ENGINE_PROF_BEGIN/END (4 + 4) at the listed sites (R6, R5, owner R0526 until its freeze, then Components on Cores), which the structural expiry holds to the research build - the header's macros empty without AM_ENGINE_PROFILE, the counter inside #ifdef AM_ENGINE_PROFILE, am_engine_profile.c and the definition of AM_ENGINE_PROFILE only inside if(AMINDS_ENGINE_PROFILE) of src/hal/rpi4/CMakeLists.txt; no function-local mutable state (R7); the record is const to the replay, the continuation, the reset-only processing and every other function that takes it, except the three writers named (R12; the retired cursor names replayed_n and replayed_hpos are nowhere); the ring's words have one writer each - ring_w the replay, ring_r the bus's release, ring_overflow the replay and init, the cursor the replay, the continuation, the reset-only processing and init - and valid is gone, peek takes const, the replay's one read of ring_r is its capacity guard, the bus reads Denise's flag at one site, bus_den_process, and names none of her counters (R13, restating R-IC-OBS-X (c) for Denise); the bus's delivery runs peek, on_line, release, on_frame in that order, once each, and nothing else calls peek or release, and bus_den_open carries both slot-return guards, each the whole condition of an if that raises den_record_overflow and returns (R14); the merge am_denise_take_merge is the one function outside the replay that writes the collision accumulators, ordered by the barrier (ADR-0066 D4; its writers are pinned by check_denise_process_structure.sh (14))");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (8) Paula's output (prior art; R0526: R12)
{
    my $n = 8;
    my $f = load($PAU);
    if (!stripper_fail($n, $f)) {
        my @x;
        my @r1 = r1_hits($f->{code}, qr/am_paula_/, 'am_chipset_audio_output_t');
        push @x, "R1: names " . join(", ", @r1) if @r1;
        my @fns = funcs($f);
        my @r2 = r2_bad(join_texts(@fns), qw(p rec e a b s out));
        push @x, "R2: receivers outside [p rec e a b s out]: " . join(", ", @r2) if @r2;
        my @objs = sort map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$f->{st}};
        push @x, "R3: non-const file-scope objects: " . join(", ", @objs) if @objs;
        my %h6 = r6_hits($f->{code});
        push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
        my @ext = extern_obj_decls($f->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (@fns) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        push @x, r12($f);
        # R15 (R0527, ADR-0067 A1.D5): Paula's back-edges - the bus's and the machine's reads of her words, pinned by function and count
        {
            my ($bus, $mach, $den) = (load("src/machine/am_bus.c"), load("src/machine/am_machine.c"), load($DEN));
            my @unread = map { $_->{rel} } grep { $_->{empty} } ($bus, $mach, $den);
            if (@unread) { push @x, "cannot read " . join(", ", @unread) . " (R15 reads them): refusing to pass on missing text"; }
            else { push @x, r15($f, $bus, $mach, $den); }
        }
        if (!@x) {
            emit('PASS', $n, "am_paula.c (prior art, R0526): names no identifier of another process but its own am_paula_* and the one allowance am_chipset_audio_output_t, the published output-stage record (R1); receivers within [p rec e a b s out] (R2); the file-scope objects are const tables only (R3); no bare global (R6), no function-local mutable state (R7); the record is const to Paula's pass and to every other function that takes it, except the three writers named - am_pa_record_append, am_pa_record_close and the TEST-ONLY am_paula_test_append (R12); the bus process and the machine read Paula's words at the fifteen listed sites and nowhere else (R0527, R15 (a)-(b)); each read of the flag fails the step or stops a loop and does nothing else (R15 (c)), after the TAP (R15 (d)); her unit reads six members of a const record (R15 (e)); the record's Paula list is named outside it at four places and the two record digests at the nine listed places, nowhere else (R15 (f); R0562 A); the type is never copied (R15 (g)); the status of am_paula_process is read once, by a bare stop (R15 (h))");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (9) the board's access to the port
{
    my $n = 9;
    my $m = load($MAIN);
    if (!stripper_fail($n, $m)) {
        my @files = (find_files("$ROOT/src/hal", qr/\.[ch]$/), find_files("$ROOT/tools", qr/\.[ch]$/));
        my (@bad, %cnt);
        my ($ndef_c, $ndef_h) = (0, 0);
        for my $p (@files) {
            (my $rel = $p) =~ s{^\Q$ROOT\E/}{};
            my $t = load($rel)->{code};
            next unless defined $t;
            my $total = () = $t =~ /\bkbd_input_port\b/g;
            next unless $total;
            my $defs = () = $t =~ /\bam_input_port_t\s*\*\s*kbd_input_port\s*\(\s*void\s*\)/g;
            if ($rel eq 'src/hal/rpi4/kbd_input.c') { $ndef_c += $defs; }
            elsif ($rel eq 'src/hal/rpi4/kbd_input.h') { $ndef_h += $defs; }
            elsif ($defs) { push @bad, "$rel: a declaration or definition of kbd_input_port outside kbd_input.c/.h"; }
            my $uses = $total - $defs;
            if ($rel eq $MAIN) {
                my $i  = () = $t =~ /\bkbd_input_port\(\)\s*->\s*on_machine_reset\s*=(?!=)/g;
                my $ii = () = $t =~ /\bkbd_input_port\(\)\s*->\s*reset_ctx\s*=(?!=)/g;
                my $iii = () = $t =~ /\bam_input_port_boundary\(\s*kbd_input_port\(\)\s*,/g;
                my $ex = () = $t =~ /\bkbd_input_port\(\)\s*->\s*refused\b/g;
                $cnt{main} = [$i, $ii, $iii, $ex, $uses];
                push @bad, "$rel: $i uses of kbd_input_port()->on_machine_reset = (want 1)" if $i != 1;
                push @bad, "$rel: $ii uses of kbd_input_port()->reset_ctx = (want 1)" if $ii != 1;
                push @bad, "$rel: $iii calls of am_input_port_boundary(kbd_input_port(), (want 2)" if $iii != 2;
                my $other = $uses - $i - $ii - $iii - $ex;
                push @bad, "$rel: $other use(s) of kbd_input_port other than the listed ones" if $other != 0;
            } elsif ($uses) {
                push @bad, "$rel: $uses use(s) of kbd_input_port (none allowed outside main.c)";
            }
        }
        push @bad, "kbd_input_port is defined $ndef_c time(s) in kbd_input.c and declared $ndef_h time(s) in kbd_input.h (want 1 and 1)" if $ndef_c != 1 || $ndef_h != 1;
        # R5: the named exception E-REFUSED, kbd_input_port()->refused, once in main.c
        my $ex = $cnt{main} ? $cnt{main}[3] : 0;
        push @bad, "R5: exception E-REFUSED (main.c's read of kbd_input_port()->refused, owner R0528, A-0068-AUDIT) is STALE - it no longer matches; remove the exception" if $ex == 0;
        push @bad, "R5: exception E-REFUSED matches $ex times, listed once" if $ex > 1;
        if (!@bad) {
            emit('PASS', $n, "every use of kbd_input_port() in src/hal and tools/ is a listed one: the wiring of the two machine-owned callbacks in main.c (on_machine_reset, reset_ctx), the two boundary calls in main.c, and E-REFUSED, a member of the instruments' list (ADR-0072 D9), the status line's read of the host-owned `refused` (owner R0528, A-0068-AUDIT); no alias, no other member, no other file (R8, R5)");
        } else {
            emit('FAIL', $n, join("; ", @bad));
        }
    }
}

# ================================================================ R0525 (ADR-0068 Amendment A2 D9): rows (10)-(15)
# the disk-image I/O unit's two halves, the board's access to it, the exporter's disk host half, and the live reads of
# the medium's generation. Rules R4a' R4d' (the unit), R1 (+ the unit's extras), R9 (the exporter), R10 (the board),
# R11 (generation reads); R2, R3, R4b, R4c, R5, R6, R7 as above.
my $DIO_H = "include/aminds/am_disk_io.h";
my $DIO_C = "src/hal/am_disk_io.c";
my $GUEST = "src/hal/rpi4/guest.c";

my @DIO_HOST = qw(card long_stop_us card_gen card_img card_seq retry commits sectors failures long_stops max_stop_us first_stop_us last_stop_us);
my @DIO_MACH = qw(medium armed pub_mark);
my @DIO_PUB  = qw(mirror pub_gen pub_seq pub_frame lent);
my %DOWN;
$DOWN{$_} = 'host' for @DIO_HOST;
$DOWN{$_} = 'machine' for @DIO_MACH;
$DOWN{$_} = 'published' for @DIO_PUB;
my %GROUP_DIO = (
    am_disk_io_persist => 'host', am_disk_io_load => 'host', am_disk_io_retry_pending => 'host', am_disk_io_stats => 'host',
    am_disk_io_insert => 'machine', am_disk_io_reinsert => 'machine', am_disk_io_eject => 'machine', am_disk_io_publish => 'machine',
    am_disk_io_published_generation => 'machine', io_publish_step => 'machine',
    am_disk_io_init => 'wiring',
);

# R4a': the members of am_disk_io_t with their tags, from the header's raw text (the array declarators' [...] stripped)
sub dio_members {
    my ($raw) = @_;
    return (undef, "the header is missing") unless defined $raw;
    my ($body) = $raw =~ /typedef\s+struct\s+am_disk_io\s*\{(.*?)\}\s*am_disk_io_t\s*;/s;
    return (undef, "no struct am_disk_io / am_disk_io_t in the header") unless defined $body;
    my @mem;
    for my $line (split /\n/, $body) {
        my ($code, $cm) = ($line, '');
        if ($line =~ m{^(.*?)/\*(.*?)\*/\s*$}) { ($code, $cm) = ($1, $2); }
        elsif ($line =~ m{^(.*?)/\*(.*)$}) { ($code, $cm) = ($1, $2); }
        next unless $code =~ /\S/;
        my @tags = $cm =~ /\[([a-z]+)\]/g;
        my @stmts = grep { /\S/ } split /;/, $code;
        for my $s (@stmts) {
            my @names;
            if ($s =~ /\(\s*\*\s*(\w+)\s*\)/) { push @names, $1; }
            else {
                for my $p (split /,/, $s) {
                    my $q = $p;
                    $q =~ s/\[[^\]]*\]//g;
                    my ($nm) = $q =~ /(\w+)\s*$/;
                    push @names, $nm if defined $nm;
                }
            }
            push @mem, { name => $_, tags => [@tags] } for @names;
        }
    }
    return (\@mem, undef);
}

# member expressions io->M (the receiver spelled io, not preceded by a word character, '.' or '>'), with their position
sub dio_exprs {
    my ($t) = @_;
    my @e;
    while ($t =~ /(?<![\w.>])io\s*->\s*(\w+)/g) {
        my ($name, $s0, $e0) = ($1, $-[0], $+[0]);
        my $pos = $e0;
        while (substr($t, $pos) =~ /^(\s*\[)/) {          # balanced [...] subscripts belong to the expression
            my $d = 0; my $i = $pos + length($1) - 1;
            for (; $i < length $t; $i++) {
                my $c = substr($t, $i, 1);
                $d++ if $c eq '['; $d-- if $c eq ']';
                last if $d == 0;
            }
            $pos = $i + 1;
        }
        push @e, { name => $name, start => $s0, end => $pos, pre => substr($t, 0, $s0), post => substr($t, $pos) };
    }
    return @e;
}
sub dio_is_write {
    my ($x) = @_;
    my ($pre, $post) = ($x->{pre}, $x->{post});
    return 1 if $post =~ /^\s*(?:=(?!=)|\+=|-=|\*=|\/=|%=|\|=|&=|\^=|<<=|>>=|\+\+|--)/;
    return 1 if $pre =~ /(?:\+\+|--)\s*$/;
    if ($pre =~ /(.?)\s*&\s*$/s) {                         # a unary & (address-of): not preceded by a word character, ) ] or &
        my $b = $1;
        return 1 if $b eq '' || $b !~ /[\w\)\]&]/;
    }
    return 1 if $pre =~ /\b(?:memcpy|memset|memmove)\s*\(\s*(?:\([^()]*\)\s*)?$/;
    return 0;
}
# the group-level R4d' census over function statements
sub dio_r4d {   # function statements, group ('host'|'machine'), names of the other group's functions -> list of findings
    my ($fs, $grp, @other_funcs) = @_;
    my @x;
    for my $s (@$fs) {
        my $t = $s->{body};
        my (%names, %wr);
        for my $e (dio_exprs($t)) {
            my $o = $DOWN{$e->{name}};
            next unless defined $o;
            if ($grp eq 'host') {
                $names{"machine member $e->{name}"} = 1 if $o eq 'machine';
                $wr{$e->{name}} = 1 if ($o eq 'machine' || $o eq 'published') && dio_is_write($e);
            } else {
                $names{"host member $e->{name}"} = 1 if $o eq 'host';
            }
        }
        push @x, "$s->{name}: names a " . $_ for sort keys %names;
        push @x, "$s->{name}: writes the " . ($DOWN{$_} // '?') . " member $_" for sort keys %wr;
        if ($grp eq 'host') {
            # an alias of a non-host member without const: T *name = ...io->M...;
            while ($t =~ /(?:^|[;{}])\s*((?:\w+\s+)+)\*\s*(\w+)\s*=(?!=)\s*([^;]*);/g) {
                my ($ty, $nm, $rhs) = ($1, $2, $3);
                my @w = $ty =~ /\w+/g;
                next if grep { $_ eq 'const' } @w;
                for my $e (dio_exprs($rhs)) {
                    my $o = $DOWN{$e->{name}};
                    if (defined $o && $o ne 'host') { push @x, "$s->{name}: a non-const alias '$nm' of the $o member $e->{name}"; last; }
                }
            }
        }
        my @c = calls_of($t, @other_funcs);
        push @x, "$s->{name}: calls $_" for @c;
    }
    return @x;
}
sub r4c_dio {
    my ($text) = @_;
    my @bad;
    while ($text =~ /\bam_disk_io_t\s*(?:const\s*)?\*\s*(?:const\s*)?(\w+)/g) { push @bad, $1 if $1 ne 'io'; }
    return @bad;
}

# ---------------------------------------------------------------- (10) the unit's header
{
    my $n = 10;
    my $h = load($DIO_H);
    if (!stripper_fail($n, $h)) {
        my ($mem, $err) = dio_members($h->{raw});
        if (!defined $mem) {
            emit('FAIL', $n, "R4a': $err");
        } else {
            my (@untagged, @multi, @bad, %tagged);
            for my $m (@$mem) {
                my @t = @{$m->{tags}};
                if (@t == 0) { push @untagged, $m->{name}; next; }
                if (@t > 1) { push @multi, $m->{name}; next; }
                if ($t[0] ne 'host' && $t[0] ne 'machine' && $t[0] ne 'published') { push @bad, "$m->{name}:[$t[0]]"; next; }
                $tagged{$m->{name}} = $t[0];
            }
            my @h = sort grep { $tagged{$_} eq 'host' } keys %tagged;
            my @m = sort grep { $tagged{$_} eq 'machine' } keys %tagged;
            my @p = sort grep { $tagged{$_} eq 'published' } keys %tagged;
            my $same = (join(",", @h) eq join(",", sort @DIO_HOST)) && (join(",", @m) eq join(",", sort @DIO_MACH)) && (join(",", @p) eq join(",", sort @DIO_PUB));
            if (!@untagged && !@multi && !@bad && $same && @$mem == 21) {
                emit('PASS', $n, "R4a': every one of the " . scalar(@$mem) . " members of am_disk_io_t has exactly one tag, " . scalar(@h) . " [host], " . scalar(@m) . " [machine] and " . scalar(@p) . " [published], the sets the script pins");
            } else {
                my @x;
                push @x, "no tag: " . plist(@untagged) if @untagged;
                push @x, "more than one tag: " . plist(@multi) if @multi;
                push @x, "a tag that is none of [host] [machine] [published]: " . plist(@bad) if @bad;
                push @x, "the tagged sets differ from the pinned ones (host: " . join(" ", @h) . "; machine: " . join(" ", @m) . "; published: " . join(" ", @p) . ")" if !$same;
                push @x, "member count " . scalar(@$mem) . " (want 21)" if @$mem != 21;
                emit('FAIL', $n, "R4a': " . join("; ", @x));
            }
        }
    }
}

# ---------------------------------------------------------------- (11) and (12) the unit's two halves
{
    my $f = load($DIO_C);
    my ($e11, $e12) = (stripper_fail(11, $f), 0);
    $e12 = stripper_fail(12, $f);
    my @all  = funcs($f);
    my @host = grep { ($GROUP_DIO{$_->{name}} // '') eq 'host' } @all;
    my @mach = grep { ($GROUP_DIO{$_->{name}} // '') eq 'machine' } @all;
    my @wire = grep { ($GROUP_DIO{$_->{name}} // '') eq 'wiring' } @all;
    my @host_names = grep { $GROUP_DIO{$_} eq 'host' } keys %GROUP_DIO;
    my @mach_names = grep { $GROUP_DIO{$_} eq 'machine' } keys %GROUP_DIO;
    if (!$e11) {
        my $n = 11;
        my @x;
        my $text = join_texts(@host);
        my @r1 = r1_hits($text, undef);
        push @x, "R1: the host group names " . join(", ", @r1) if @r1;
        my %u;
        $u{$1} = 1 while $f->{code} =~ /\b((?:am_storage_|uart0_|ks_|g_ks)\w*)/g;
        push @x, "R1 unit extras: the translation unit names " . join(", ", sort keys %u) if %u;
        my @r2 = r2_bad($text, qw(io out));
        push @x, "R2: receivers outside [io out]: " . join(", ", @r2) if @r2;
        my @objs = map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$f->{st}};
        push @x, "R3: non-const file-scope objects: " . join(", ", sort @objs) if @objs;
        my ($nogroup, $missing) = r4b($f, \%GROUP_DIO);
        push @x, "R4b: functions in no group: " . join(", ", @$nogroup) if @$nogroup;
        push @x, "R4b: listed functions that do not exist: " . join(", ", @$missing) if @$missing;
        my @alias;
        for my $s (@host, @wire) { for my $a (r4c_dio($s->{text})) { push @alias, "$s->{name}:$a"; } }
        push @x, "R4c: an alias of am_disk_io_t * in " . join(", ", @alias) if @alias;
        my @d = dio_r4d(\@host, 'host', @mach_names);
        push @x, "R4d': " . join("; ", @d) if @d;
        my %h6 = r6_hits($f->{code});
        push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
        my @ext = extern_obj_decls($f->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (@all) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        if (!@x) {
            emit('PASS', $n, "am_disk_io.c, the disk host half (" . join(" ", sort map { $_->{name} } @host) . "): names no identifier of another process (R1) and, in the whole unit, no storage, UART or board identifier; receivers within [io out] (R2); no file-scope state (R3), no bare global (R6), no function-local state (R7); every function is in a group (R4b); no alias of the unit (R4c); no host function names a machine-owned member, writes a machine-owned or published one, takes a non-const alias of one, or calls a machine-group function (R4d')");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
    if (!$e12) {
        my $n = 12;
        my @x;
        my @alias;
        for my $s (@mach) { for my $a (r4c_dio($s->{text})) { push @alias, "$s->{name}:$a"; } }
        push @x, "R4c: an alias of am_disk_io_t * in " . join(", ", @alias) if @alias;
        my @d = dio_r4d(\@mach, 'machine', @host_names);
        push @x, "R4d': " . join("; ", @d) if @d;
        my ($nogroup, $missing) = r4b($f, \%GROUP_DIO);
        push @x, "R4b: the group table does not match the unit (no group: " . plist(@$nogroup) . "; missing: " . plist(@$missing) . ")" if @$nogroup || @$missing;
        if (!@x) {
            emit('PASS', $n, "am_disk_io.c, the disk machine half (" . join(" ", sort map { $_->{name} } @mach) . "): names no host-owned member and calls no host-group function (R4d'), declares no alias of the unit (R4c); its reach is the two machine-facing calls and the reads that publish");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (18) the disk menu unit (R0564)
# [Added by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D3.4, Amends row 10a; spec 5.6, revision 3 section 14 item 1:] the menu unit,
# on the model of row (16): R1 (no am_disk_swap_, am_disk_io_, am_disk_select_, am_storage_, UART or board identifier; am_input_port_ and the
# shared contract's header allowed); R2 (receivers: the unit's own m, port, out, hv, v, n, ev and the locals it reads); R3 (no file-scope
# state); R4a (every member of am_disk_menu_t has exactly one tag, [host] or [driver], the sets pinned); R4b (every function in a group; a
# group writes only its own tag's members; the cross-group reads exactly drv_poll's five and the counters' read); R6; R7.
my @DM_HOST = qw(state awaiting_view view_seq_at_open cursor status owned caps_pending btn_wire sw_wire opens withheld released dropped orphan req seen);
my @DM_DRV  = qw(taken out view view_seq);
my %DM_GROUP = (
    am_disk_menu_filter_key => 'host', am_disk_menu_filter_pointing => 'host', am_disk_menu_reset => 'host', am_disk_menu_host => 'host',
    am_disk_menu_host_step => 'host', am_disk_menu_counters => 'host',
    dm_unanswered => 'host', dm_push_ptr => 'host', dm_open => 'host', dm_close => 'host', dm_resolve_view => 'host', dm_status_of => 'pure',
    dm_page => 'pure', dm_key => 'host', dm_bit_get => 'pure', dm_bit_set => 'pure', dm_bit_clr => 'pure',
    am_disk_menu_drv_poll => 'driver', am_disk_menu_drv_view => 'driver', am_disk_menu_drv_outcome => 'driver', am_disk_menu_drv_answered => 'driver',
    am_dm_row_text => 'pure', dm_fill => 'pure', dm_len => 'pure', dm_put => 'pure', dm_put3 => 'pure', dm_entry => 'pure',
    dm_drive_name => 'pure', dm_put_dec_right => 'pure',
    am_disk_menu_init => 'wiring',
);
{
    my $n = 18;
    my $h = load("src/hal/rpi4/am_disk_menu.h");
    my $c = load("src/hal/rpi4/am_disk_menu.c");
    my @x;
    my $ok_files = 1;
    $ok_files = 0 if stripper_fail($n, $h);
    $ok_files = 0 if $ok_files && stripper_fail($n, $c);
    if ($ok_files) {
        # R4a: the members and their tags, from the header's raw struct
        my ($body) = $h->{raw} =~ /typedef\s+struct\s+am_disk_menu\s*\{(.*?)\}\s*am_disk_menu_t\s*;/s;
        my %tag;
        if (!defined $body) { push @x, "R4a: no struct am_disk_menu / am_disk_menu_t in the header"; }
        else {
            for my $line (split /\n/, $body) {
                my ($code, $cm) = ($line, '');
                if ($line =~ m{^(.*?)/\*(.*?)\*/\s*$}) { ($code, $cm) = ($1, $2); }
                next unless $code =~ /\S/;
                my @t = $cm =~ /\[(host|driver|pure|wiring)\]/g;
                my $q = $code; $q =~ s/\[[^\]]*\]//g;
                my ($nm) = $q =~ /(\w+)\s*;\s*$/;
                next unless defined $nm;
                push @x, "R4a: $nm has " . scalar(@t) . " tags (want exactly one)" if @t != 1;
                $tag{$nm} = $t[0] // '';
            }
            my @want = ((map { "$_:host" } @DM_HOST), (map { "$_:driver" } @DM_DRV));
            my @got = map { "$_:$tag{$_}" } keys %tag;
            push @x, "R4a: the members and tags are [" . join(" ", sort @got) . "], not the pinned [" . join(" ", sort @want) . "]" if join(",", sort @got) ne join(",", sort @want);
        }
        # R1: reach
        my @all = funcs($c);
        my %u;
        $u{$1} = 1 while $c->{code} =~ /\b((?:am_disk_swap_|am_disk_io_|am_disk_select_|am_storage_|uart0_|put_dec|ks_|g_ks|g_swap|g_df0_drive|kbd_input_)\w*)/g;
        push @x, "R1: the unit names " . join(", ", sort keys %u) . " (no am_disk_swap, am_disk_io, am_disk_select, storage, UART, drive word or board identifier)" if %u;
        my @r1 = r1_hits($c->{code}, undef);
        push @x, "R1: the unit names " . join(", ", @r1) if @r1;
        my @incs = $c->{raw} =~ /^[ \t]*#[ \t]*include[ \t]*([<"][^>"]*[>"])/mg;
        my %okinc = map { $_ => 1 } ('<stdint.h>', '<stdbool.h>', '<stddef.h>', '<string.h>', '"aminds/am_kbd_model.h"', '"aminds/am_pointing_model.h"',
                                     '"aminds/am_input_port.h"', '"aminds/am_packet.h"', '"am_disk_menu.h"');
        my @badinc = grep { !$okinc{$_} } @incs;
        push @x, "R1: am_disk_menu.c includes " . join(" ", @badinc) if @badinc;
        my @hinc = $h->{raw} =~ /^[ \t]*#[ \t]*include[ \t]*([<"][^>"]*[>"])/mg;
        my %okh = map { $_ => 1 } ('<stdint.h>', '<stdbool.h>', '<stddef.h>', '"aminds/am_kbd_model.h"', '"aminds/am_pointing_model.h"', '"aminds/am_input_port.h"', '"am_disk_outcome.h"');
        my @badh = grep { !$okh{$_} } @hinc;
        push @x, "R1: am_disk_menu.h includes " . join(" ", @badh) if @badh;
        # R3, R6, R7
        my @objs = map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$c->{st}};
        push @x, "R3: non-const file-scope objects: " . join(", ", sort @objs) if @objs;
        my %h6 = r6_hits($c->{code});
        push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
        my @r7;
        for my $s (@all) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        # R4b: groups, writes, cross reads
        my %have = map { $_->{name} => $_ } @all;
        my @nog = sort grep { !exists $DM_GROUP{$_} } keys %have;
        my @gone = sort grep { !$have{$_} } keys %DM_GROUP;
        push @x, "R4b: functions in no group: " . join(", ", @nog) if @nog;
        push @x, "R4b: listed functions that do not exist: " . join(", ", @gone) if @gone;
        my %own = ((map { $_ => 'host' } @DM_HOST), (map { $_ => 'driver' } @DM_DRV));
        for my $fnm (sort keys %have) {
            my $g = $DM_GROUP{$fnm} // next;
            my $b = $have{$fnm}{body};
            my (%w, %r);
            while ($b =~ /\bm\s*->\s*(\w+)((?:\s*\[[^\]]*\])*)\s*(=(?!=)|\+=|-=|\|=|&=|\+\+|--)?/g) { my ($mb, $op) = ($1, $3); if (defined $op) { $w{$mb} = 1 } else { $r{$mb} = 1 } }
            while ($b =~ /(?:\+\+|--)\s*m\s*->\s*(\w+)/g) { $w{$1} = 1; }
            while ($b =~ /\b(?:memset|dm_bit_set|dm_bit_clr)\s*\(\s*m\s*->\s*(\w+)/g) { $w{$1} = 1; }
            if ($g eq 'pure') {
                push @x, "R4b: the [pure] function $fnm names a member of the menu (" . join(", ", sort(keys %w, keys %r)) . ")" if %w || %r;
                next;
            }
            next if $g eq 'wiring';
            my @wbad = sort grep { ($own{$_} // '') ne $g } keys %w;
            push @x, "R4b: $fnm ([$g]) writes [" . join(", ", map { "$_:" . ($own{$_} // '?') } @wbad) . "]" if @wbad;
            my @rx = sort grep { ($own{$_} // '') ne $g } keys %r;
            my %okr;
            if ($fnm eq 'am_disk_menu_drv_poll') { %okr = map { $_ => 1 } qw(req state cursor status awaiting_view); }
            elsif ($g eq 'host') { %okr = map { $_ => 1 } qw(view view_seq out); }
            my @rbad = grep { !$okr{$_} } @rx;
            push @x, "R4b: $fnm ([$g]) reads the other group's [" . join(", ", @rbad) . "] (the cross-group reads are drv_poll's five and the host group's view, view_seq and out)" if @rbad;
        }
        # the counters' read: am_disk_menu_counters is the one diagnostic read of the five [host] counters (named, C-10)
        if ($have{am_disk_menu_counters}) {
            my $b = $have{am_disk_menu_counters}{body};
            my %r; $r{$1} = 1 while $b =~ /\bm\s*->\s*(\w+)/g;
            my @extra = grep { !/^(?:opens|withheld|released|dropped|orphan)$/ } sort keys %r;
            push @x, "R4b: am_disk_menu_counters reads more than the five counters: " . join(", ", @extra) if @extra;
        }
    }
    if ($ok_files) {
        if (!@x) {
            emit('PASS', $n, "am_disk_menu.h/.c, the disk menu: every one of the " . (scalar(@DM_HOST) + scalar(@DM_DRV)) . " members of am_disk_menu_t has exactly one tag, the pinned [host] and [driver] sets (R4a); the unit names no swap, disk-io, catalogue, storage, UART, drive-word or board identifier and includes only the allowed headers (R1); no file-scope state (R3), no bare global (R6), no function-local state (R7); every function is in a group, each group writes only its own members, the [pure] functions name none, and the cross-group reads are exactly am_disk_menu_drv_poll's five (req, state, cursor, status, awaiting_view), the host group's view, view_seq and out, and the counters' read (R4b)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (13) the board's access to the unit; E-RPO; the cadence's input
{
    my $n = 13;
    my $m = load($MAIN);
    if (!stripper_fail($n, $m)) {
        my $t = $m->{code};
        my %fn = map { $_->{name} => $_ } funcs($m);
        my @x;
        my $cnt = sub { my ($txt, $re) = @_; my $c = () = $txt =~ /$re/g; return $c; };
        # (a) g_disk_io: the one definition, or the first argument of an am_disk_io_*( call
        {
            my $all = $cnt->($t, qr/\bg_disk_io\b/);
            my $def = $cnt->($t, qr/\bstatic\s+am_disk_io_t\s+g_disk_io\s*;/);
            my $arg = $cnt->($t, qr/\bam_disk_io_\w+\s*\(\s*&g_disk_io\b/);
            push @x, "R10 (a): g_disk_io occurs $all time(s): $def definition(s) and $arg first argument(s) of am_disk_io_* calls (want every one, and one definition)" if $def != 1 || $all != $def + $arg;
        }
        # (b) g_disk_medium: its definition and the second argument of am_disk_io_init
        {
            my $all = $cnt->($t, qr/\bg_disk_medium\b/);
            my $def = $cnt->($t, qr/\bstatic\s+am_disk_medium_t\s+g_disk_medium\s*;/);
            my $ini = $cnt->($t, qr/\bam_disk_io_init\s*\(\s*&g_disk_io\s*,\s*&g_disk_medium\b/);
            push @x, "R10 (b): g_disk_medium occurs $all time(s) ($def definition(s), $ini as am_disk_io_init's second argument; want 2: 1 and 1)" if $all != 2 || $def != 1 || $ini != 1;
        }
        # (c) names that must not occur
        {
            my @hit;
            for my $re (qr/\bg_disk_shadow\b/, qr/\bg_ks_view\b/, qr/\bks_quiet\b/, qr/\bquiet_ctx\b/, qr/\bg_wt_\w*/, qr/\bks_sector_differs\b/, qr/\bks_write_through\w*/, qr/\bAM_WT_SECTOR\w*/, qr/\bg_ks_field_no\b/, qr/\bgeneration\b/) {
                my @mm = $t =~ /($re)/g;
                push @hit, sort keys %{{ map { $_ => 1 } @mm }};
            }
            push @x, "R10 (c): names that must not occur in main.c: " . join(", ", @hit) if @hit;
        }
        # (d) the card's two calls, each once and in its adapter; the removed ones never
        {
            my $load = $cnt->($t, qr/\bam_storage_load\s*\(/);
            my $wr   = $cnt->($t, qr/\bam_storage_write_sectors\s*\(/);
            my $in_cl = $fn{ks_card_load}  ? $cnt->($fn{ks_card_load}{text},  qr/\bam_storage_load\s*\(/) : 0;
            my $in_cw = $fn{ks_card_write} ? $cnt->($fn{ks_card_write}{text}, qr/\bam_storage_write_sectors\s*\(/) : 0;
            push @x, "R10 (d): am_storage_load( occurs $load time(s), $in_cl in ks_card_load (want 1 and 1)" if $load != 1 || $in_cl != 1;
            push @x, "R10 (d): am_storage_write_sectors( occurs $wr time(s), $in_cw in ks_card_write (want 1 and 1)" if $wr != 1 || $in_cw != 1;
            my $wb = $cnt->($t, qr/\bam_storage_(?:writeback|writeback_span|status)\b/);
            push @x, "R10 (d): am_storage_writeback / am_storage_writeback_span / am_storage_status occur $wb time(s) (want 0)" if $wb != 0;
            my $vw = $cnt->($t, qr/\bam_storage_medium_view_t\b/);
            my $vw_in = ($fn{ks_card_load} ? $cnt->($fn{ks_card_load}{text}, qr/\bam_storage_medium_view_t\b/) : 0) + ($fn{ks_card_write} ? $cnt->($fn{ks_card_write}{text}, qr/\bam_storage_medium_view_t\b/) : 0);
            push @x, "R10 (d): am_storage_medium_view_t occurs $vw time(s), $vw_in inside ks_card_load and ks_card_write (want all of them)" if $vw != $vw_in;
        }
        # (e) the machine's insert and eject: once in all, inside rpo_disk_drain_cb (E-RPO); that function's and g_rpo_medium's conditions
        my $erpo_live = 0;
        {
            my $ins = $cnt->($t, qr/\bam_machine_disk_insert\s*\(/);
            my $ejc = $cnt->($t, qr/\bam_machine_disk_eject\s*\(/);
            my $in_rpo = $fn{rpo_disk_drain_cb} ? $cnt->($fn{rpo_disk_drain_cb}{text}, qr/\bam_machine_disk_(?:insert|eject)\s*\(/) : 0;
            $erpo_live = $in_rpo;
            push @x, "R10 (e): am_machine_disk_insert( occurs $ins time(s) and am_machine_disk_eject( $ejc time(s) in main.c, $in_rpo of them in rpo_disk_drain_cb (want one in all, in it: E-RPO)" if $ins + $ejc != 1 || $in_rpo != 1;
            # the enclosing conditions of the two definitions, read from the text with its preprocessor lines kept
            my @stack; my %cond;
            for my $line (split /\n/, $m->{str}) {
                if ($line =~ /^\s*#\s*(?:if|ifdef|ifndef)\b(.*)$/) { push @stack, $line; }
                elsif ($line =~ /^\s*#\s*elif\b/) { $stack[-1] .= " " . $line if @stack; }
                elsif ($line =~ /^\s*#\s*endif\b/) { pop @stack; }
                elsif ($line =~ /\bstatic\s+am_disk_medium_t\s+g_rpo_medium\b/) { $cond{g_rpo_medium} = join(" ", @stack); }
                elsif ($line =~ /\bstatic\s+void\s+rpo_disk_drain_cb\s*\(/) { $cond{rpo_disk_drain_cb} = join(" ", @stack); }
            }
            for my $d (qw(g_rpo_medium rpo_disk_drain_cb)) {
                push @x, "R10 (e): the definition of $d is not found" unless exists $cond{$d};
                push @x, "R10 (e): the definition of $d has no enclosing condition containing !defined(AMINDS_KICKSTART) (E-RPO's guard)" if exists $cond{$d} && $cond{$d} !~ /!\s*defined\s*\(\s*AMINDS_KICKSTART\s*\)/;
            }
        }
        # (f) ks_field's order, and nothing after ks_persist();
        {
            my $kf = $fn{ks_field} ? $fn{ks_field}{body} : undef;
            if (!defined $kf) { push @x, "R10 (f): ks_field not found in main.c"; }
            else {
                # R0529 (ADR-0071 D4): ks_swap_boundary( comes second - after the port boundary and /KBRST, before the gesture is taken
                my @pats = (qr/\bam_input_port_boundary\s*\(/, qr/\bks_swap_boundary\s*\(/, qr/\bam_disk_select_take\s*\(/, qr/\bam_disk_io_publish\s*\(\s*&g_disk_io\s*,\s*&g_machine\s*\)/, qr/\bks_persist\s*\(/);
                my @names = ('am_input_port_boundary(', 'ks_swap_boundary(', 'am_disk_select_take(', 'am_disk_io_publish(&g_disk_io, &g_machine)', 'ks_persist(');
                my @pos; my $okf = 1;
                for my $i (0 .. $#pats) {
                    my $c = $cnt->($kf, $pats[$i]);
                    if ($c != 1) { push @x, "R10 (f): $names[$i] occurs $c time(s) in ks_field (want 1)"; $okf = 0; next; }
                    $kf =~ $pats[$i]; push @pos, $-[0];
                }
                if ($okf) {
                    my $inc = 1; for my $i (1 .. $#pos) { $inc = 0 if $pos[$i] <= $pos[$i - 1]; }
                    push @x, "R10 (f): ks_field's order is not am_input_port_boundary, ks_swap_boundary, am_disk_select_take, am_disk_io_publish(&g_disk_io, &g_machine), ks_persist" if !$inc;
                }
                push @x, "R10 (f): ks_field has a statement after ks_persist();" if $kf !~ /\bks_persist\s*\(\s*\)\s*;\s*\}\s*$/;
            }
        }
        # (g) am_disk_io_persist( once, in ks_persist; ks_persist( called once in ks_disk_swap and once in ks_field
        {
            my $p = $cnt->($t, qr/\bam_disk_io_persist\s*\(/);
            my $p_in = $fn{ks_persist} ? $cnt->($fn{ks_persist}{text}, qr/\bam_disk_io_persist\s*\(/) : 0;
            push @x, "R10 (g): am_disk_io_persist( occurs $p time(s), $p_in in ks_persist (want 1 and 1)" if $p != 1 || $p_in != 1;
            my $all = $cnt->($t, qr/\bks_persist\s*\(/);
            my $def = $cnt->($t, qr/\bstatic\s+void\s+ks_persist\s*\(/);
            my $in_sw = $fn{ks_disk_swap} ? $cnt->($fn{ks_disk_swap}{text}, qr/\bks_persist\s*\(/) : 0;
            my $in_fl = $fn{ks_field}     ? $cnt->($fn{ks_field}{text},     qr/\bks_persist\s*\(/) : 0;
            push @x, "R10 (g): ks_persist( occurs $all time(s) ($def definition(s), $in_sw in ks_disk_swap, $in_fl in ks_field; want 3: 1, 1, 1)" if $all != 3 || $def != 1 || $in_sw != 1 || $in_fl != 1;
        }
        # (h) ks_disk_swap's call order
        {
            my $sw = $fn{ks_disk_swap} ? $fn{ks_disk_swap}{body} : undef;
            if (!defined $sw) { push @x, "R10 (h): ks_disk_swap not found in main.c"; }
            else {
                # R0529 (ADR-0071 D3): the refusal first, the countdown armed last, NO insert in ks_disk_swap
                my @names = qw(am_disk_swap_busy am_disk_io_eject ks_persist am_disk_io_retry_pending am_disk_io_reinsert am_disk_io_load am_disk_swap_begin);
                my @pos; my $okh = 1;
                for my $nm (@names) {
                    my $c = $cnt->($sw, qr/\b\Q$nm\E\s*\(/);
                    if ($c != 1) { push @x, "R10 (h): $nm( occurs $c time(s) in ks_disk_swap (want 1)"; $okh = 0; next; }
                    $sw =~ /\b\Q$nm\E\s*\(/; push @pos, $-[0];
                }
                if ($okh) {
                    my $inc = 1; for my $i (1 .. $#pos) { $inc = 0 if $pos[$i] <= $pos[$i - 1]; }
                    push @x, "R10 (h): ks_disk_swap's call order is not busy, eject, persist, retry_pending, reinsert, load, begin" if !$inc;
                }
                my $ins_in_sw = $cnt->($sw, qr/\bam_disk_io_insert\s*\(/);
                push @x, "R10 (h): am_disk_io_insert( occurs $ins_in_sw time(s) in ks_disk_swap (want 0: the insert is ks_swap_boundary's, N boundaries later, ADR-0071 D1)" if $ins_in_sw != 0;
            }
        }
        # (i) the unit's load twice, its insert three times
        {
            my $l = $cnt->($t, qr/\bam_disk_io_load\s*\(/);
            my $l_sl = $fn{ks_storage_load} ? $cnt->($fn{ks_storage_load}{text}, qr/\bam_disk_io_load\s*\(/) : 0;
            my $l_sw = $fn{ks_disk_swap}    ? $cnt->($fn{ks_disk_swap}{text},    qr/\bam_disk_io_load\s*\(/) : 0;
            push @x, "R10 (i): am_disk_io_load( occurs $l time(s) ($l_sl in ks_storage_load, $l_sw in ks_disk_swap; want 2: 1 and 1)" if $l != 2 || $l_sl != 1 || $l_sw != 1;
            my $i = $cnt->($t, qr/\bam_disk_io_insert\s*\(/);
            my $i_sl = $fn{ks_storage_load} ? $cnt->($fn{ks_storage_load}{text}, qr/\bam_disk_io_insert\s*\(/) : 0;
            my $i_sw = $fn{ks_swap_boundary} ? $cnt->($fn{ks_swap_boundary}{text}, qr/\bam_disk_io_insert\s*\(/) : 0;
            push @x, "R10 (i): am_disk_io_insert( occurs $i time(s) ($i_sl in ks_storage_load, $i_sw in ks_swap_boundary; want 3: 2 and 1)" if $i != 3 || $i_sl != 2 || $i_sw != 1;
        }
        # (j) the cadence's input (N1)
        {
            my $kp = $fn{ks_persist};
            if (!$kp) { push @x, "R10 (j): ks_persist not found in main.c"; }
            else {
                my @calls = $kp->{text} =~ /\bam_disk_io_persist\s*\(([^()]*)\)/g;
                my @bad = grep { (my $a = $_) =~ s/\s+//g; $a ne '&g_disk_io' } @calls;
                push @x, "R10 (j): ks_persist does not call am_disk_io_persist with exactly the argument &g_disk_io (calls: " . join(" | ", @calls) . ")" if @calls != 1 || @bad;
                push @x, "R10 (j): ks_persist names g_machine - the host path may not read the machine (the cadence is the published frame)" if $kp->{text} =~ /\bg_machine\b/;
            }
            my $pb = $cnt->($t, qr/\bam_disk_io_publish\s*\(/);
            my $pb_in = $fn{ks_field} ? $cnt->($fn{ks_field}{text}, qr/\bam_disk_io_publish\s*\(/) : 0;
            push @x, "R10 (j): am_disk_io_publish( occurs $pb time(s), $pb_in in ks_field (want 1 and 1)" if $pb != 1 || $pb_in != 1;
        }
        # R0529 (ADR-0071): (k)-(o)
        # (k) g_swap: the one definition, or the first argument of an am_disk_swap_*( call
        {
            my $all = $cnt->($t, qr/\bg_swap\b/);
            my $def = $cnt->($t, qr/\bstatic\s+am_disk_swap_t\s+g_swap\s*;/);
            my $arg = $cnt->($t, qr/\bam_disk_swap_\w+\s*\(\s*&g_swap\b/);
            push @x, "R10 (k): g_swap occurs $all time(s): $def definition(s) and $arg first argument(s) of am_disk_swap_* calls (want every one, and one definition)" if $def != 1 || $all != $def + $arg;
        }
        # (l) the countdown: am_disk_swap_boundary( once, in ks_swap_boundary; ks_swap_boundary( twice (definition and the one call in ks_field); its call order
        {
            my $b = $cnt->($t, qr/\bam_disk_swap_boundary\s*\(/);
            my $b_in = $fn{ks_swap_boundary} ? $cnt->($fn{ks_swap_boundary}{text}, qr/\bam_disk_swap_boundary\s*\(/) : 0;
            push @x, "R10 (l): am_disk_swap_boundary( occurs $b time(s), $b_in in ks_swap_boundary (want 1 and 1)" if $b != 1 || $b_in != 1;
            my $s = $cnt->($t, qr/\bks_swap_boundary\s*\(/);
            my $s_in = $fn{ks_field} ? $cnt->($fn{ks_field}{text}, qr/\bks_swap_boundary\s*\(/) : 0;
            push @x, "R10 (l): ks_swap_boundary( occurs $s time(s), $s_in in ks_field (want 2: the definition and one call)" if $s != 2 || $s_in != 1;
            my $sb = $fn{ks_swap_boundary} ? $fn{ks_swap_boundary}{body} : undef;
            if (!defined $sb) { push @x, "R10 (l): ks_swap_boundary not found in main.c"; }
            else {
                my @nm = qw(am_disk_swap_boundary am_disk_io_insert am_disk_select_set_current);
                my @pos; my $okl = 1;
                for my $nm (@nm) {
                    my $c = $cnt->($sb, qr/\b\Q$nm\E\s*\(/);
                    if ($c != 1) { push @x, "R10 (l): $nm( occurs $c time(s) in ks_swap_boundary (want 1)"; $okl = 0; next; }
                    $sb =~ /\b\Q$nm\E\s*\(/; push @pos, $-[0];
                }
                if ($okl) {
                    my $inc = 1; for my $i (1 .. $#pos) { $inc = 0 if $pos[$i] <= $pos[$i - 1]; }
                    push @x, "R10 (l): ks_swap_boundary's call order is not am_disk_swap_boundary, am_disk_io_insert, am_disk_select_set_current" if !$inc;
                }
            }
        }
        # (m) in ks_disk_swap the refusal precedes every machine-facing and card call; the countdown is armed after the load
        {
            my $sw = $fn{ks_disk_swap} ? $fn{ks_disk_swap}{body} : undef;
            if (!defined $sw) { push @x, "R10 (m): ks_disk_swap not found in main.c"; }
            elsif ($sw =~ /\bam_disk_swap_busy\s*\(/) {
                my $bp = $-[0];
                my @others;
                while ($sw =~ /\b((?:am_disk_io_\w+|ks_persist))\s*\(/g) { push @others, [$1, $-[0]]; }
                my @early = map { $_->[0] } grep { $_->[1] < $bp } @others;
                push @x, "R10 (m): in ks_disk_swap " . join(", ", @early) . " precede(s) am_disk_swap_busy( (the refusal comes before any machine-facing call)" if @early;
                if ($sw =~ /\bam_disk_io_load\s*\(/) {
                    my $lp = $-[0];
                    if ($sw =~ /\bam_disk_swap_begin\s*\(/) { push @x, "R10 (m): am_disk_swap_begin( does not follow am_disk_io_load( in ks_disk_swap" if $-[0] < $lp; }
                    else { push @x, "R10 (m): am_disk_swap_begin( not found in ks_disk_swap"; }
                }
            } else { push @x, "R10 (m): am_disk_swap_busy( not found in ks_disk_swap"; }
        }
        # (n) the macros: the interval only in the init call and the _Static_assert that also names the floor, never in a print
        {
            my $iv = $cnt->($t, qr/\bAM_DISK_SWAP_INTERVAL_FIELDS\b/);
            my $iv_init = $cnt->($t, qr/\bam_disk_swap_init\s*\(\s*&g_swap\s*,\s*AM_DISK_SWAP_INTERVAL_FIELDS\s*\)/);
            my $iv_sa = $cnt->($t, qr/\b_Static_assert\s*\(\s*AM_DISK_SWAP_INTERVAL_FIELDS\s*>=\s*AM_DISK_SWAP_FLOOR_FIELDS\b/);
            push @x, "R10 (n): AM_DISK_SWAP_INTERVAL_FIELDS occurs $iv time(s) in main.c: $iv_init in the am_disk_swap_init call and $iv_sa in the _Static_assert that also names AM_DISK_SWAP_FLOOR_FIELDS (want 2: 1 and 1; in no put_dec( - the prints read am_disk_swap_interval)" if $iv != 2 || $iv_init != 1 || $iv_sa != 1;
            my $wf = $cnt->($t, qr/\bAM_DISK_SWAP_WRITE_FIELDS\b/);
            my $wf_sa = $cnt->($t, qr/\b_Static_assert\s*\(\s*AM_DISK_SWAP_WRITE_FIELDS\b/);
            push @x, "R10 (n): AM_DISK_SWAP_WRITE_FIELDS occurs $wf time(s) in main.c, $wf_sa in a _Static_assert (want 1 and 1: the transfer bound tied to the machine's constants)" if $wf != 1 || $wf_sa != 1;
        }
        # (o) the cadence's input stays the published frame: ks_persist names no swap object
        {
            my $kp = $fn{ks_persist};
            if (!$kp) { push @x, "R10 (o): ks_persist not found in main.c"; }
            else { push @x, "R10 (o): ks_persist names the swap unit (am_disk_swap_* or g_swap): the retry cadence's input is the published frame, not the swap's count" if $kp->{text} =~ /\bam_disk_swap_\w+|\bg_swap\b/; }
        }
        # [Amended by ADR-0086 (R0564), RATIFIED by Francesco 2026-11-17, D3.4, D7.1, D7.6; spec 4.5, 5.6:]
        # (p) the menu's take: ks_menu_step( once in ks_field, right after the gesture's block (after am_disk_select_take(, before
        #     am_disk_io_publish(), and twice in main.c (its definition and that call)
        {
            my $kf = $fn{ks_field} ? $fn{ks_field}{body} : '';
            my $all = $cnt->($t, qr/\bks_menu_step\s*\(/);
            my $in = $cnt->($kf, qr/\bks_menu_step\s*\(/);
            push @x, "R10 (p): ks_menu_step( occurs $all time(s) in main.c, $in in ks_field (want 2 and 1)" if $all != 2 || $in != 1;
            if ($in == 1 && $kf =~ /\bam_disk_select_take\s*\(/) {
                my $tp = $-[0]; $kf =~ /\bks_menu_step\s*\(/; my $mp = $-[0];
                my $pp = ($kf =~ /\bam_disk_io_publish\s*\(/) ? $-[0] : -1;
                push @x, "R10 (p): in ks_field ks_menu_step( is not after am_disk_select_take( and before am_disk_io_publish(" if !($tp < $mp && $mp < $pp);
            }
        }
        # (q) the drive word: one definition; written only in ks_catalogue_boot_drive (1), ks_dm_apply (2) and ks_swap_boundary (2)
        {
            my $def = $cnt->($t, qr/\bstatic\s+uint8_t\s+g_df0_drive\s*;/);
            my $w_all = $cnt->($t, qr/\bg_df0_drive\s*=(?!=)/);
            my %w = map { $_ => ($fn{$_} ? $cnt->($fn{$_}{text}, qr/\bg_df0_drive\s*=(?!=)/) : -1) } qw(ks_catalogue_boot_drive ks_dm_apply ks_swap_boundary);
            push @x, "R10 (q): g_df0_drive has $def definition(s) (want 1)" if $def != 1;
            push @x, "R10 (q): g_df0_drive is written $w_all time(s) in main.c, in ks_catalogue_boot_drive $w{ks_catalogue_boot_drive}, ks_dm_apply $w{ks_dm_apply}, ks_swap_boundary $w{ks_swap_boundary} (want 5: 1, 2, 2 and no other writer)"
                if $w_all != 5 || $w{ks_catalogue_boot_drive} != 1 || $w{ks_dm_apply} != 2 || $w{ks_swap_boundary} != 2;
        }
        # (r) the boot: ks_storage_load calls ks_catalogue_boot( before am_disk_io_load(, the lookup am_disk_select_set_current( after it, and
        #     ks_catalogue_boot_drive( once, after every am_disk_io_insert( (the insert's success test); ks_catalogue_boot sorts after the walk
        {
            my $sl = $fn{ks_storage_load} ? $fn{ks_storage_load}{body} : undef;
            my $cb = $fn{ks_catalogue_boot} ? $fn{ks_catalogue_boot}{body} : undef;
            if (!defined $sl || !defined $cb) { push @x, "R10 (r): ks_storage_load or ks_catalogue_boot not found in main.c"; }
            else {
                my $pos = sub { my ($txt, $re) = @_; return ($txt =~ $re) ? $-[0] : -1; };
                my $p1 = $pos->($sl, qr/\bks_catalogue_boot\s*\(/);
                my $p2 = $pos->($sl, qr/\bam_disk_io_load\s*\(/);
                my $p3 = $pos->($sl, qr/\bam_disk_select_set_current\s*\(/);
                my $nd = $cnt->($sl, qr/\bks_catalogue_boot_drive\s*\(/);
                my $p5 = $pos->($sl, qr/\bks_catalogue_boot_drive\s*\(/);
                my $last_ins = -1; while ($sl =~ /\bam_disk_io_insert\s*\(/g) { $last_ins = $-[0]; }
                push @x, "R10 (r): ks_storage_load's order is not ks_catalogue_boot, am_disk_io_load, am_disk_select_set_current, am_disk_io_insert, ks_catalogue_boot_drive (once)"
                    if !($p1 >= 0 && $p1 < $p2 && $p2 < $p3 && $p3 < $last_ins && $last_ins < $p5) || $nd != 1;
                my $q1 = $pos->($cb, qr/\bam_disk_select_init\s*\(/);
                my $q2 = $pos->($cb, qr/\bam_storage_list_each\s*\(/);
                my $q3 = $pos->($cb, qr/\bam_disk_select_sort\s*\(/);
                push @x, "R10 (r): ks_catalogue_boot's order is not am_disk_select_init, am_storage_list_each, am_disk_select_sort" if !($q1 >= 0 && $q1 < $q2 && $q2 < $q3);
            }
        }
        # R5: the named exception E-RPO - the one insert in rpo_disk_drain_cb
        push @x, "R5: exception E-RPO (main.c's insert in rpo_disk_drain_cb, owner R0525, C-0068-RPO) is STALE - it no longer matches; remove the exception" if $erpo_live == 0;
        if (!@x) {
            emit('PASS', $n, "[R0564: ks_menu_step once in ks_field, after the gesture's take and before the publication (p); the drive word g_df0_drive defined once and written only in ks_catalogue_boot_drive, ks_dm_apply and ks_swap_boundary (q); the boot sorts after the walk and before the lookup, and writes the drive word after the insert's success test (r)] main.c reaches the disk unit only at the listed places: g_disk_io only as the first argument of the unit's functions and g_disk_medium only at its init (R10 a, b); none of the retired names or any read of `generation` (c); the card's read and write each once, in their adapters (d); the machine's insert and eject only in the named exception E-RPO, rpo_disk_drain_cb, in the non-Kickstart images (e, R5, owner R0525, C-0068-RPO); ks_field's order is the port boundary, the swap request, the publication, ks_persist - last (f); ks_persist is the one caller of am_disk_io_persist and is called once in ks_disk_swap and once in ks_field (g); the swap's call order is eject, persist, retry-pending, reinsert, load, insert (h, i); and the cadence's input is pinned: ks_persist passes the unit nothing and names no machine object (j); R0529 (ADR-0071): ks_field's order is the port boundary, ks_swap_boundary, the gesture, the publication, ks_persist (f); ks_disk_swap refuses first, calls no insert and arms the countdown after the load (h, m); the one insert of a swap is in ks_swap_boundary, after the unit's count (i, l); g_swap is named only as the unit's first argument (k); the interval's macro is in the init call and the assertion only, and the transfer bound is asserted against the machine's constants (n); ks_persist names no swap object (o)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (14) the exporter's disk host half
{
    my $n = 14;
    my $f = load($RX);
    if (!stripper_fail($n, $f)) {
        my %fn = map { $_->{name} => $_ } funcs($f);
        my @x;
        my $ae = $fn{apply_event}; my $rr = $fn{rx_run};
        if (!$ae || !$rr) {
            emit('FAIL', $n, "R9: apply_event or rx_run not found in $RX");
        } else {
            my $t = $f->{code};
            my $cnt = sub { my ($txt, $re) = @_; my $c = () = $txt =~ /$re/g; return $c; };
            # the insert block and the eject case of apply_event
            my ($blk) = $ae->{body} =~ /(case\s+RX_EV_DISK_INSERT\s*:\s*\{.*)/s;
            my $blk_t = '';
            if (defined $blk) {
                my ($d, $i) = (0, index($blk, '{'));
                for (; $i < length $blk; $i++) {
                    my $c = substr($blk, $i, 1);
                    $d++ if $c eq '{'; $d-- if $c eq '}';
                    last if $d == 0;
                }
                $blk_t = substr($blk, 0, $i + 1);
            }
            my ($ejc) = $ae->{body} =~ /(case\s+RX_EV_DISK_EJECT\s*:.*?)(?=case\s+RX_EV_DISK_INSERT)/s;
            push @x, "R9: the insert block (case RX_EV_DISK_INSERT) is not found in apply_event" if $blk_t eq '';
            push @x, "R9: the eject case (case RX_EV_DISK_EJECT) is not found in apply_event" unless defined $ejc;
            # every load_file( call other than the definition: its destination argument
            my @dests;
            while ($t =~ /\bload_file\s*\(/g) {
                my $s0 = $-[0];
                next if substr($t, 0, $s0) =~ /\b(?:static\s+)?int\s+$/;
                my ($d, $i, $cur, @args) = (0, $+[0], '');
                for (; $i < length $t; $i++) {
                    my $c = substr($t, $i, 1);
                    if ($c eq '(' || $c eq '[') { $d++; }
                    elsif ($c eq ')' || $c eq ']') { last if $d == 0; $d--; }
                    if ($c eq ',' && $d == 0) { push @args, $cur; $cur = ''; next; }
                    $cur .= $c;
                }
                push @args, $cur;
                my $dst = $args[1] // ''; $dst =~ s/^\s+|\s+$//g; $dst =~ s/\s+/ /g;
                push @dests, [$dst, $s0];
            }
            my %seen; $seen{$_->[0]}++ for @dests;
            # [R0570 (ADR-0091 D8.2, RATIFIED by Francesco 2026-11-24, "a: sì, ratifico (Recommended)"; spec 10.2), amended where it lives: the
            #  XD exporter's DF1-DF3 insert (apply_unit_event, under AM_EXT_DRIVES) loads into ITS unit's spare, xspare->bytes - R0525's rule per
            #  unit. Admitted once, inside apply_unit_event, in the insert block's order (load, eject, insert), the unit's xinserted cleared after
            #  the eject and set to xspare only after a successful insert, xspare the buffer the unit does not hold. Was: three destinations.]
            my @unlisted = sort grep { $_ ne 'spare->bytes' && $_ ne 'g_rom' && $_ ne 's->medium.bytes' && $_ ne 'xspare->bytes' } keys %seen;
            {
                my $ue = $fn{apply_unit_event};
                my $nx = $seen{'xspare->bytes'} // 0;
                if (!$ue) {
                    push @x, "R9 (R0570): load_file( into xspare->bytes outside apply_unit_event" if $nx != 0;
                } else {
                    my $b = $ue->{body};
                    (my $nb = $b) =~ s/\s+/ /g;
                    my $in = $cnt->($b, qr/\bload_file\s*\(\s*[^,]*,\s*xspare->bytes\b/);
                    push @x, "R9 (R0570): load_file( into xspare->bytes occurs $nx time(s) in the file, $in in apply_unit_event (want 1, 1)" if $nx != 1 || $in != 1;
                    my @q;
                    for my $re (qr/\bload_file\s*\(/, qr/\bam_machine_disk_eject_unit\s*\([^)]*\)\s*;\s*s->xinserted\[x\]\s*=\s*NULL\s*;/, qr/\bam_machine_disk_insert_unit\s*\(\s*&s->m\s*,\s*ev->unit\s*,\s*xspare\s*\)/, qr/if\s*\(\s*r\s*==\s*0\s*\)\s*s->xinserted\[x\]\s*=\s*xspare\s*;/) {
                        if ($b =~ $re) { push @q, $-[0]; } else { push @q, undef; }
                    }
                    push @x, "R9 (R0570): apply_unit_event's insert is not load_file, the unit's eject with xinserted cleared, the unit's insert of xspare, xinserted = xspare on success, in that order"
                        if (grep { !defined $_ } @q) || !($q[0] < $q[1] && $q[1] < $q[2] && $q[2] < $q[3]);
                    push @x, "R9 (R0570): xspare is not the buffer the unit does not hold"
                        if $nb !~ /xspare = \(s->xinserted\[x\] == &s->xmedium\[x\]\[1\]\) \? &s->xmedium\[x\]\[0\] : &s->xmedium\[x\]\[1\];/;
                }
            }
            push @x, "R9: load_file( into an unlisted destination: " . join(", ", @unlisted) if @unlisted;
            for my $want (qw(spare->bytes g_rom s->medium.bytes)) {
                push @x, "R9: load_file( into $want occurs " . ($seen{$want} // 0) . " time(s) (want 1)" if ($seen{$want} // 0) != 1;
            }
            my $in_blk = $blk_t ne '' ? $cnt->($blk_t, qr/\bload_file\s*\(\s*[^,]*,\s*spare->bytes\b/) : 0;
            push @x, "R9: the load into spare->bytes is not inside the insert block of apply_event" if $in_blk != 1;
            # the power-on load precedes the first insert of s->medium in rx_run
            {
                my $rt = $rr->{text};
                my ($ld, $in);
                $ld = $-[0] if $rt =~ /\bload_file\s*\(\s*[^,]*,\s*s->medium\.bytes\b/;
                $in = $-[0] if $rt =~ /\bam_machine_disk_insert\s*\(\s*&s->m\s*,\s*&s->medium\s*\)/;
                push @x, "R9: in rx_run the power-on load into s->medium.bytes is not found before the power-on insert" if !defined $ld || !defined $in || $ld >= $in;
            }
            # medium2: the member declaration and the one expression only
            {
                my $all = $cnt->($t, qr/\bmedium2\b/);
                my $decl = $cnt->($t, qr/\bam_disk_medium_t\s+medium2\s*;/);
                (my $norm = $t) =~ s/\s+/ /g;
                my $expr = $cnt->($norm, qr/\(\s*s->inserted\s*==\s*&s->medium2\s*\)\s*\?\s*&s->medium\s*:\s*&s->medium2\b/);
                push @x, "R9: the identifier medium2 occurs $all time(s) ($decl declaration(s), $expr use(s) of the spare expression; want 3: 1 and 1 expression of two)" if $all != 3 || $decl != 1 || $expr != 1;
            }
            if ($blk_t ne '') {
                # order inside the block: load_file, then the first eject, then the first insert
                my @p;
                for my $re (qr/\bload_file\s*\(/, qr/\bam_machine_disk_eject\s*\(/, qr/\bam_machine_disk_insert\s*\(/) {
                    if ($blk_t =~ $re) { push @p, $-[0]; } else { push @p, undef; }
                }
                push @x, "R9: the insert block does not hold load_file, am_machine_disk_eject, am_machine_disk_insert" if grep { !defined $_ } @p;
                push @x, "R9: the insert block's order is not load_file, am_machine_disk_eject, am_machine_disk_insert" if !(grep { !defined $_ } @p) && !($p[0] < $p[1] && $p[1] < $p[2]);
                # every insert takes `spare` and is followed by `s->inserted = spare`
                my @ins; while ($blk_t =~ /\bam_machine_disk_insert\s*\(([^()]*)\)/g) { push @ins, [$1, $-[0], $+[0]]; }
                push @x, "R9: the insert block holds " . scalar(@ins) . " am_machine_disk_insert( call(s) (want 2: one per build)" if @ins != 2;
                for my $k (0 .. $#ins) {
                    my ($args, $s0, $e0) = @{$ins[$k]};
                    my @a = split /,/, $args; my $a2 = $a[1] // ''; $a2 =~ s/\s+//g;
                    push @x, "R9: an am_machine_disk_insert( of the insert block does not take spare as its second argument ($a2)" if $a2 ne 'spare';
                    my $until = ($k < $#ins) ? $ins[$k + 1][1] : length $blk_t;
                    my $seg = substr($blk_t, $e0, $until - $e0);
                    push @x, "R9: an am_machine_disk_insert( of the insert block is not followed by s->inserted = spare" if $seg !~ /\bs->inserted\s*=\s*spare\s*;/;
                }
                push @x, "R9: the insert block does not reset s->inserted = NULL after its eject" if $blk_t !~ /\bam_machine_disk_eject\s*\([^)]*\)\s*;\s*s->inserted\s*=\s*NULL\s*;/;
            }
            push @x, "R9: the eject case does not contain s->inserted = NULL" if defined $ejc && $ejc !~ /\bs->inserted\s*=\s*NULL\s*;/;
            # every assignment to ->inserted is a listed site
            {
                my $tot = $cnt->($t, qr/->\s*inserted\s*=(?!=)/);
                my $po = $cnt->($rr->{text}, qr/->\s*inserted\s*=(?!=)/);
                my $po_ok = $cnt->($rr->{text}, qr/\bs->inserted\s*=\s*&s->medium\s*;/);
                my $in_blk2 = $blk_t ne '' ? $cnt->($blk_t, qr/->\s*inserted\s*=(?!=)/) : 0;
                my $in_ejc = defined $ejc ? $cnt->($ejc, qr/->\s*inserted\s*=(?!=)/) : 0;
                push @x, "R9: assignments to ->inserted: $tot in the file, $po in rx_run ($po_ok of them the power-on s->inserted = &s->medium), $in_blk2 in the insert block, $in_ejc in the eject case (want 5: 1, 3, 1)" if $tot != 5 || $po != 1 || $po_ok != 1 || $in_blk2 != 3 || $in_ejc != 1;
            }
        }
        if (!@x) {
            emit('PASS', $n, "refexport.c, the exporter's disk host half: every load_file( into a listed destination (spare->bytes in the insert block, g_rom, the power-on s->medium.bytes before its insert), medium2 only in the member and the one spare expression, the insert block's order load, eject, insert with both inserts taking the spare, and every assignment of ->inserted at a listed site (R9); that the spare is never the held buffer in every path is the exporter tests' (R-IC-OBS-X)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (15) live reads of the medium's generation; E-STATUS-GEN
{
    my $n = 15;
    my $m = load($MAIN);
    if (!stripper_fail($n, $m)) {
        my @files = (find_files("$ROOT/src/hal", qr/\.[ch]$/), find_files("$ROOT/tools", qr/\.[ch]$/));
        my (@bad, $ex);
        $ex = 0;
        for my $p (@files) {
            (my $rel = $p) =~ s{^\Q$ROOT\E/}{};
            next if $rel =~ m{^tools/research/};
            my $f = load($rel);
            next unless defined $f->{code};
            my $total = () = $f->{code} =~ /\bgeneration\b/g;
            next unless $total;
            if ($rel eq 'src/hal/rpi4/am_storage_rpi4.c' || $rel eq 'src/hal/rpi4/am_storage_rpi4.h') { next; }   # the storage unit's own view field
            if ($rel eq $DIO_C) {
                my $in_mach = 0;
                for my $s (funcs($f)) {
                    next unless ($GROUP_DIO{$s->{name}} // '') eq 'machine';
                    $in_mach += () = $s->{text} =~ /\bgeneration\b/g;
                }
                push @bad, "$rel: " . ($total - $in_mach) . " read(s) of `generation` outside the machine-group functions" if $total != $in_mach;
                next;
            }
            if ($rel eq $GUEST) { $ex = $total; next; }
            push @bad, "$rel: $total use(s) of the identifier `generation`";
        }
        push @bad, "R5: exception E-STATUS-GEN (guest.c's read of the live medium's generation in the status line, owner R0528, A-0068-AUDIT) is STALE - it no longer matches; remove the exception" if $ex == 0;
        push @bad, "R5: exception E-STATUS-GEN matches $ex times, listed once" if $ex > 1;
        if (!@bad) {
            emit('PASS', $n, "the identifier `generation` is read in src/hal and tools/ (research drivers aside) only by the disk unit's machine half, the storage unit's own view field, and E-STATUS-GEN, a member of the instruments' list (ADR-0072 D9), the status line's read in guest.c (owner R0528, A-0068-AUDIT) (R11, R5)");
        } else {
            emit('FAIL', $n, join("; ", @bad));
        }
    }
}

# ================================================================ R0529 (ADR-0071 D11): row (16) - the swap unit
# am_disk_swap's one tag and its reach: the countdown only, it calls nothing (A2.D3 stands untouched).
my $DSW_H = "include/aminds/am_disk_swap.h";
my $DSW_C = "src/hal/am_disk_swap.c";
my @DSW_MEMBERS = qw(interval fields elapsed ejected_at name);
my @DSW_FUNCS = qw(am_disk_swap_init am_disk_swap_interval am_disk_swap_busy am_disk_swap_fields am_disk_swap_due_field am_disk_swap_name am_disk_swap_begin am_disk_swap_boundary);

sub dsw_members {   # the raw header text -> members of am_disk_swap_t with their tags (as dio_members does for am_disk_io_t)
    my ($raw) = @_;
    return (undef, "the header is missing") unless defined $raw;
    my ($body) = $raw =~ /typedef\s+struct\s+am_disk_swap\s*\{(.*?)\}\s*am_disk_swap_t\s*;/s;
    return (undef, "no struct am_disk_swap / am_disk_swap_t in the header") unless defined $body;
    my @mem;
    for my $line (split /\n/, $body) {
        my ($code, $cm) = ($line, '');
        if ($line =~ m{^(.*?)/\*(.*?)\*/\s*$}) { ($code, $cm) = ($1, $2); }
        elsif ($line =~ m{^(.*?)/\*(.*)$}) { ($code, $cm) = ($1, $2); }
        next unless $code =~ /\S/;
        my @tags = $cm =~ /\[([a-z]+)\]/g;
        for my $s (grep { /\S/ } split /;/, $code) {
            for my $p (split /,/, $s) {
                my $q = $p;
                $q =~ s/\[[^\]]*\]//g;
                my ($nm) = $q =~ /(\w+)\s*$/;
                push @mem, { name => $nm, tags => [@tags] } if defined $nm;
            }
        }
    }
    return (\@mem, undef);
}
{
    my $n = 16;
    my $h = load($DSW_H);
    my $c = load($DSW_C);
    my @x;
    my $ok_files = 1;
    $ok_files = 0 if stripper_fail($n, $h);
    $ok_files = 0 if $ok_files && stripper_fail($n, $c);
    if ($ok_files) {
        # (a) tags: R4a'' - every member exactly one tag, [driver]; the set is the pinned five
        my ($mem, $err) = dsw_members($h->{raw});
        if (!defined $mem) { push @x, "R4a'': $err"; }
        else {
            my (@untagged, @multi, @bad, @names);
            for my $m (@$mem) {
                push @names, $m->{name};
                my @t = @{$m->{tags}};
                if (@t == 0) { push @untagged, $m->{name}; next; }
                if (@t > 1) { push @multi, $m->{name}; next; }
                push @bad, "$m->{name}:[$t[0]]" if $t[0] ne 'driver';
            }
            push @x, "R4a'': no tag: " . plist(@untagged) if @untagged;
            push @x, "R4a'': more than one tag: " . plist(@multi) if @multi;
            push @x, "R4a'': a tag that is not [driver]: " . plist(@bad) if @bad;
            push @x, "R4a'': the members are (" . join(" ", sort @names) . "), not the pinned five (" . join(" ", sort @DSW_MEMBERS) . ")" if join(",", sort @names) ne join(",", sort @DSW_MEMBERS);
        }
        # (b) reach: the whole translation unit and its header
        my @all = funcs($c);
        my @incs = $c->{raw} =~ /^[ \t]*#[ \t]*include[ \t]*([<"][^>"]*[>"])/mg;
        my @hinc = $h->{raw} =~ /^[ \t]*#[ \t]*include[ \t]*([<"][^>"]*[>"])/mg;
        my @badinc = grep { $_ ne '"aminds/am_disk_swap.h"' } @incs;
        push @x, "R1: am_disk_swap.c includes " . join(" ", @badinc) . " (only its own header)" if @badinc;
        my @badh = grep { $_ ne '<stdint.h>' && $_ ne '<stddef.h>' } @hinc;
        push @x, "R1: am_disk_swap.h includes " . join(" ", @badh) . " (only <stdint.h> and <stddef.h>: no board, storage, UART, machine or am_disk_io header)" if @badh;
        my $text = join_texts(@all);
        my @r1 = r1_hits($c->{code}, undef);
        push @x, "R1: the unit names " . join(", ", @r1) if @r1;
        my %u;
        $u{$1} = 1 while $c->{code} =~ /\b((?:am_disk_io_|am_disk_select|am_storage_|uart0_|put_dec|ks_|g_ks|g_swap)\w*)/g;
        push @x, "R1 unit extras: the translation unit names " . join(", ", sort keys %u) . " (no am_disk_io, am_disk_select, storage, UART or board identifier)" if %u;
        my @r2 = r2_bad($text, qw(sw));
        push @x, "R2: receivers outside [sw]: " . join(", ", @r2) if @r2;
        my @objs = map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$c->{st}};
        push @x, "R3: non-const file-scope objects: " . join(", ", sort @objs) if @objs;
        my %h6 = r6_hits($c->{code});
        push @x, "R6: names a bare global or its macro: " . join(", ", map { "$_ x$h6{$_}" } sort keys %h6) if %h6;
        my @ext = extern_obj_decls($c->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (@all) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        # (c) the function set: the eight, no other, none calling anything outside the unit
        my %have = map { $_->{name} => 1 } @all;
        my %want = map { $_ => 1 } @DSW_FUNCS;
        my @extra = sort grep { !$want{$_} } keys %have;
        my @gone = sort grep { !$have{$_} } @DSW_FUNCS;
        push @x, "R4b: functions that are not among the eight: " . join(", ", @extra) if @extra;
        push @x, "R4b: listed functions that do not exist: " . join(", ", @gone) if @gone;
        my %kw = map { $_ => 1 } qw(if while for switch return sizeof);
        my %callout;
        for my $s (@all) {
            my $b = $s->{body};
            while ($b =~ /(?<![\w.>])(\w+)\s*\(/g) {
                my $cn = $1;
                next if $kw{$cn} || $want{$cn};
                $callout{"$s->{name} calls $cn"} = 1;
            }
        }
        push @x, "R4b: the unit calls outside itself: " . join("; ", sort keys %callout) if %callout;
        # (d) U4: the three compile-time assertions of the floor are in the header
        my $sa = () = $h->{code} =~ /\b_Static_assert\s*\(\s*AM_DISK_SWAP_(?:INTERVAL_FIELDS\s*>=\s*AM_DISK_SWAP_FLOOR_FIELDS|FLOOR_FIELDS\s*>=\s*AM_DISK_SWAP_POLL_FIELDS\s*\+\s*1u|FLOOR_FIELDS\s*>=\s*AM_DISK_SWAP_WRITE_FIELDS)\s*,/g;
        push @x, "U4: the header holds $sa of the three _Static_asserts of the floor (INTERVAL >= FLOOR, FLOOR >= POLL + 1u, FLOOR >= WRITE; want 3)" if $sa != 3;
    }
    if ($ok_files) {
        if (!@x) {
            emit('PASS', $n, "am_disk_swap.h/.c, the swap's countdown: every one of the " . scalar(@DSW_MEMBERS) . " members of am_disk_swap_t has exactly one tag, [driver], the set the script pins (R4a''); the unit includes only its own header and <stdint.h> and <stddef.h>, names no identifier of another process and no am_disk_io, am_disk_select, storage, UART or board identifier (R1), receivers only sw (R2), no file-scope state (R3), no bare global (R6), no function-local state (R7); it defines exactly the eight functions and calls nothing outside itself (R4b); the header asserts at compile time that the interval is not below the floor and that the floor is the larger of its two bounds (U4)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ================================================================ R0528 (ADR-0072 D10): row (17) - the presentation log: R16, R17, R18
# R14 (row (7)) is amended where it lives. Parsing basis: this script's own machinery (comments neutered, preprocessor lines dropped, both
# branches of any #if read, statements at brace depth 0, a function's sig and body); a stripper that yields nothing fails the check that reads
# that file. All counts are over function bodies.
sub rel_of { my ($p) = @_; (my $r = $p) =~ s/^\Q$ROOT\E\///; return $r; }
my @R_ALL = map { rel_of($_) } (find_files("$ROOT/src", qr/\.[ch]$/), find_files("$ROOT/include", qr/\.h$/), find_files("$ROOT/tools", qr/\.[ch]$/));
my %R_SEEN; @R_ALL = grep { !$R_SEEN{$_}++ } @R_ALL;
my @R_C = grep { /\.c$/ } @R_ALL;
sub body_counts {   # regex, list of rel paths -> { "rel:function" => n } over function BODIES, and "rel:(file scope)" over objects
    my ($re, @files) = @_;
    my %c;
    for my $rel (@files) {
        my $f = load($rel);
        next if $f->{empty};
        for my $s (@{$f->{st}}) {
            my ($k, $txt);
            if ($s->{kind} eq 'func') { $k = "$rel:$s->{name}"; $txt = $s->{body}; }
            elsif ($s->{kind} eq 'obj') { $k = "$rel:(file scope)"; $txt = $s->{text}; }
            else { next; }
            my $n = () = $txt =~ /$re/g;
            $c{$k} += $n if $n;
        }
    }
    return %c;
}
sub func_of { my ($rel, $name) = @_; my $f = load($rel); my ($s) = grep { $_->{name} eq $name } funcs($f); return $s; }
sub flat { my %h = @_; return join(", ", map { "$_ x$h{$_}" } sort keys %h) || "none"; }
sub eq_hash {   # got, want (hash refs)
    my ($g, $w) = @_;
    return join("|", map { "$_=$g->{$_}" } sort keys %$g) eq join("|", map { "$_=$w->{$_}" } sort keys %$w);
}
sub first_if_cond {   # a function body -> the normalised condition of its first if
    my ($b) = @_;
    return undef unless $b =~ /\bif\s*\(/;
    my $c = balanced($b, $+[0] - 1);
    return undef unless defined $c;
    $c =~ s/\s+/ /g; $c =~ s/^ | $//g;
    return $c;
}
my $PATHRE = qr/(?:\s*(?:->|\.)\s*\w+(?:\s*\[[^\]]*\])*)*/;
my $ASGRE  = qr/(?:<<=|>>=|[-+*\/%&|^]=|=(?!=)|\+\+|--)/;
sub norm_pres { my ($t) = @_; $t =~ s/\b\w+(?:\s*(?:->|\.)\s*\w+)*?\s*(?:->|\.)\s*pres\b/__PRES__/g; return $t; }
sub type_map {   # text -> { name => [type, is_pointer] } for the types R17 resolves
    my ($t) = @_;
    my %m;
    while ($t =~ /\b(?:const\s+)?(struct\s+am_present_log|am_present_log_t|am_pres_row_t|am_den_row_t|am_display_line_t|am_denise_t)\s*(\*?)\s*(?:const\s+)?(\w+)\s*(?=[,;)=\[])/g) {
        my ($ty, $ptr, $nm) = ($1, $2, $3);
        $ty =~ s/^struct\s+am_present_log$/am_present_log_t/;
        $m{$nm} = [$ty, $ptr ? 1 : 0];
    }
    return %m;
}
sub writes_in {   # a body (pres-normalised) -> list of [root, path, kind]  (kind: asg | mem)
    my ($t) = @_;
    my @w;
    while ($t =~ /(?<![\w.>])(\w+)(?:\s*\[[^\]]*\])*($PATHRE)\s*$ASGRE/g) { push @w, [$1, $2, 'asg']; }
    while ($t =~ /(?:\+\+|--)\s*(\w+)($PATHRE)/g) { push @w, [$1, $2, 'asg']; }
    while ($t =~ /\b(?:memset|memcpy|memmove)\s*\(\s*&?\s*(\w+)($PATHRE)/g) { push @w, [$1, $2, 'mem']; }
    return @w;
}
my %R17_OWN_LOG = (
    row_w => 'bus_pres_push_row', row_peak => 'bus_pres_push_row', smp_w => 'bus_pres_push_sample', smp_peak => 'bus_pres_push_sample',
    inline_drains => 'bus_pres_make_room', row_r => 'am_bus_present', smp_r => 'am_bus_present', draining => 'am_bus_present',
    field_lace => 'am_bus_present', field_lof => 'am_bus_present',
    win_line0 => 'am_bus_present_window', win_lines => 'am_bus_present_window', win_per0 => 'am_bus_present_window', win_pers => 'am_bus_present_window',   # R0532 (ADR-0072 A1.D1)
    # [R0555 / ADR-0085 D4.1, Amends row 10 (RATIFIED by Francesco 2026-11-09): the drain behind Denise's words, one writer each - the producer's push
    #  (marks, mk_w, mk_last, mk_so), the producer's room check (inline_req), the drain (mk_r, hold_at), the delivery (pulled), the entry
    #  (entry_epoch), the line advance (in_adv)]
    marks => 'am_bus_present_mark', mk_w => 'am_bus_present_mark', mk_last => 'am_bus_present_mark', mk_so => 'am_bus_present_mark',
    inline_req => 'bus_pres_make_room', mk_r => 'am_bus_present', hold_at => 'am_bus_present', pulled => 'am_bus_deliver_rows',
    entry_epoch => 'am_bus_pres_entry', in_adv => 'am_machine_line_advance',
);
sub r17_writes {   # -> (messages, per-function resolved-write counts)
    my @x; my %seen;
    my %fscope;   # file-scope objects of the R17 types, over every file
    for my $rel (@R_ALL) {
        my $f = load($rel); next if $f->{empty};
        for my $s (grep { $_->{kind} eq 'obj' } @{$f->{st}}) { my %m = type_map($s->{text}); $fscope{$_} = $m{$_} for keys %m; }
    }
    for my $rel (@R_ALL) {
        my $f = load($rel); next if $f->{empty};
        for my $s (funcs($f)) {
            my %loc = (%fscope, type_map($s->{sig} . $s->{body}));
            my $b = norm_pres($s->{body});
            for my $w (writes_in($b)) {
                my ($root, $path, $kind) = @$w;
                my ($ty, $ptr);
                if ($root eq '__PRES__') { ($ty, $ptr) = ('am_present_log_t', 1); }
                elsif ($loc{$root}) { ($ty, $ptr) = @{$loc{$root}}; }
                else { next; }
                my ($m1) = $path =~ /^\s*(?:->|\.)\s*(\w+)/;
                my $fn = $s->{name};
                my $what;   # [owner list, description]
                if ($ty eq 'am_present_log_t') {
                    if (!defined $m1) {
                        if ($kind eq 'mem' || $root eq '__PRES__') { $what = [['am_bus_present_start'], $root eq '__PRES__' && $kind eq 'asg' ? "bus->pres (the attachment)" : "the log as a whole"]; }
                        elsif (!$ptr) { $what = [['am_bus_present_start'], "the log object $root as a whole"]; }
                        else { next; }   # a pointer variable assigned, not a word of the log
                    } elsif ($m1 eq 'rows') { $what = [['bus_pres_push_row'], "a slot of the row ring"]; }
                    elsif ($m1 eq 'smp')    { $what = [['bus_pres_push_sample'], "a slot of the sample ring"]; }
                    elsif ($R17_OWN_LOG{$m1}) { $what = [[$R17_OWN_LOG{$m1}], "the log's $m1"]; }
                    else { $what = [[], "a member the table does not list ($m1)"]; }
                } elsif ($ty eq 'am_pres_row_t') {
                    next unless defined $m1;
                    $what = [['bus_pres_push_row'], "the log row's $m1 (through a slot pointer)"];
                } elsif ($ty eq 'am_den_row_t') {
                    next unless defined $m1 && $m1 eq 'flags';
                    $what = [['am_denise_replay'], "the Denise row's flags"];
                } elsif ($ty eq 'am_display_line_t') {
                    next unless defined $m1 && $m1 eq 'flags';
                    $what = [['am_denise_ring_peek', 'am_denise_last_row', 'am_bus_present'], "the line's flags"];
                } elsif ($ty eq 'am_denise_t') {
                    next unless defined $m1 && $m1 eq 'reset_instr_seen';
                    $what = [['den_apply_entry', 'am_denise_replay'], "Denise's reset_instr_seen"];
                } else { next; }
                $seen{"$fn"}++ ;
                my %ok = map { $_ => 1 } @{$what->[0]};
                push @x, "R17: $rel:$fn writes $what->[1] (writers: " . (@{$what->[0]} ? join(", ", @{$what->[0]}) : "none") . ")" unless $ok{$fn};
            }
        }
    }
    return (\@x, \%seen);
}
sub r16 {   # -> messages
    my @x;
    my $bus = "src/machine/am_bus.c"; my $mach = "src/machine/am_machine.c";
    # (a) the sink invocations are closed-world
    my %got;
    for my $tok (qw(on_line on_frame on_sample)) {
        my %h = body_counts(qr/->\s*\Q$tok\E\s*\(/, @R_ALL);
        $got{"$_:$tok"} = $h{$_} for keys %h;
    }
    my %want_a = ("$bus:am_bus_deliver_rows:on_line" => 1, "$bus:am_bus_deliver_rows:on_frame" => 1, "$bus:am_bus_deliver_samples:on_sample" => 1,
                  "$bus:am_bus_present:on_line" => 1, "$bus:am_bus_present:on_frame" => 1, "$bus:am_bus_present:on_sample" => 1);
    if ($CORES_ON ne '0') { $want_a{"$bus:am_bus_present:$_"} = 2 for qw(on_line on_frame on_sample); }   # [R0555 / ADR-0085 Amends row 10: the cores branch]
    push @x, "R16 (a): the sink invocations (->on_line(, ->on_frame(, ->on_sample() are at [" . flat(%got) . "], want exactly [" . flat(%want_a) . "]" unless eq_hash(\%got, \%want_a);
    # (b) the drain's call sites
    my %b = body_counts(qr/\bam_bus_present\s*\(/, @R_C);
    my %want_b = map { $_ => 1 } ("$bus:am_bus_display_attach", "$bus:am_bus_display_detach", "$bus:bus_audio_change", "$bus:bus_pres_make_room", "$mach:am_machine_step", "$mach:am_machine_reset");
    push @x, "R16 (b): am_bus_present( is called from [" . flat(%b) . "], want once each from [" . join(", ", sort keys %want_b) . "]" unless eq_hash(\%b, \%want_b);
    # (c) the inline call has one source
    my %c = body_counts(qr/\bbus_pres_make_room\s*\(/, @R_C);
    my %want_c = map { $_ => 1 } ("$bus:bus_pres_push_row", "$bus:bus_pres_push_sample");
    push @x, "R16 (c): bus_pres_make_room( is called from [" . flat(%c) . "], want once each from bus_pres_push_row and bus_pres_push_sample (E-PRES-FULL)" unless eq_hash(\%c, \%want_c);
    # (d) the in-clock branches are guarded, in source order
    my $dr = func_of($bus, 'am_bus_deliver_rows');
    if (!$dr) { push @x, "R16 (d): am_bus_deliver_rows does not exist"; }
    else {
        my $b = $dr->{body}; my $ok = 0;
        while ($b =~ /\bif\s*\(\s*bus->pres\s*!=\s*NULL\s*\)\s*\{/g) {
            my $blk = balanced($b, $+[0] - 1);
            next unless defined $blk;
            my $end = $+[0] + length($blk) + 1;
            my $first = ($b =~ /->\s*on_line\s*\(/) ? $-[0] : -1;
            $ok = 1 if $blk =~ /\bcontinue\s*;/ && $first > $end && $end > 0;
        }
        push @x, "R16 (d): in am_bus_deliver_rows the first ->on_line( does not follow an if (bus->pres != NULL) block that contains continue;" unless $ok;
    }
    my $ds = func_of($bus, 'am_bus_deliver_samples');
    if (!$ds) { push @x, "R16 (d): am_bus_deliver_samples does not exist"; }
    else {
        my $b = $ds->{body}; my $ok = 0;
        if ($b =~ /\bif\s*\(\s*bus->pres\s*!=\s*NULL\s*\)/g) {
            my $p = $+[0]; my $then_end;
            $p++ while substr($b, $p, 1) =~ /\s/;
            if (substr($b, $p, 1) eq '{') { my $blk = balanced($b, $p); $then_end = $p + (defined $blk ? length($blk) + 2 : 0); }
            else { $then_end = index($b, ';', $p) + 1; }
            my $rest = substr($b, $then_end);
            if ($rest =~ /^\s*else\b(.*)/s) {
                my $then = substr($b, $p, $then_end - $p); my $els = $1;
                $ok = 1 if $els =~ /->\s*on_sample\s*\(/ && $then !~ /->\s*on_sample\s*\(/;
            }
        }
        push @x, "R16 (d): in am_bus_deliver_samples the ->on_sample( call does not lie in the else of an if (bus->pres != NULL)" unless $ok;
    }
    # (e) the closed list of sink attach sites outside src/machine, and the log's attachment
    my @outside = grep { !m{^src/machine/} } @R_C;
    my %e = body_counts(qr/\bam_machine_attach_display_sink\s*\(|\bam_machine_attach_audio_sink\s*\(|\bam_bus_display_attach\s*\(|\bam_bus_audio_attach\s*\(/, @outside);
    my %want_e = ("src/hal/rpi4/guest.c:guest_run_kickstart" => 2, "tools/refexport/refexport.c:rx_run" => 2, "src/hal/rpi4/guest.c:guest_measure_busy" => 2,
                  "src/hal/rpi4/guest.c:guest_measure_pacing" => 2, "src/hal/rpi4/guest.c:guest_play_image" => 1, "src/hal/rpi4/main.c:kernel_main" => 2);
    push @x, "R16 (e): the sink attach sites outside src/machine are [" . flat(%e) . "], want the closed list of 11 calls [" . flat(%want_e) . "]" unless eq_hash(\%e, \%want_e);
    my %ps = body_counts(qr/\bam_machine_present_start\s*\(/, @outside);
    my %want_ps = ("src/hal/rpi4/guest.c:guest_run_kickstart" => 1, "tools/refexport/refexport.c:rx_run" => 1);
    push @x, "R16 (e): am_machine_present_start( is called from [" . flat(%ps) . "], want exactly one each in guest_run_kickstart and rx_run (the other four attaching functions are the named in-clock population)" unless eq_hash(\%ps, \%want_ps);
    # (f) the refusals exist
    my $dd = func_of($bus, 'am_bus_den_defer');
    if (!$dd) { push @x, "R16 (f): am_bus_den_defer does not exist"; }
    else {
        my $b = $dd->{body}; my $c = first_if_cond($b);
        my ($blk) = $b =~ /\bif\s*\([^{;]*\bbus->pres\s*!=\s*NULL[^{;]*\)\s*(.*?;)/s;
        push @x, "R16 (f): am_bus_den_defer's body does not begin with a refusal of a logged bus (if (... bus->pres != NULL) return AM_ERROR_INVALID_ARGUMENT;)" unless defined $c && $c =~ /\bbus->pres\s*!=\s*NULL\b/ && defined $blk && $blk =~ /return\s+AM_ERROR_INVALID_ARGUMENT\s*;/;
    }
    my $ps = func_of($bus, 'am_bus_present_start');
    if (!$ps) { push @x, "R16 (f): am_bus_present_start does not exist"; }
    else {
        my $c = first_if_cond($ps->{body});
        my ($ret) = $ps->{body} =~ /\bif\s*\(.*?\)\s*\{\s*return\s+(\w+)\s*;/s;
        push @x, "R16 (f): am_bus_present_start's body does not refuse a deferred schedule and an attached log (its first if must test bus->den_defer and bus->pres != NULL and return AM_ERROR_INVALID_ARGUMENT)" unless defined $c && $c =~ /\bbus->den_defer\b/ && $c =~ /\bbus->pres\s*!=\s*NULL\b/ && defined $ret && $ret eq 'AM_ERROR_INVALID_ARGUMENT';
    }
    # (g) the board's field work (Form H) and its on_frame pins
    my $mn = load($MAIN);
    my $kf = func_of($MAIN, 'ks_field');
    if (!$kf) { push @x, "R16 (g): ks_field does not exist in main.c"; }
    else {
        my $b = $kf->{body};
        my $nat = () = $b =~ /\bgov_field_at\s*\(/g; my $npc = () = $b =~ /\bgov_field_paced\s*\(/g;
        push @x, "R16 (g): ks_field contains $nat gov_field_at( (want exactly 1) and $npc gov_field_paced( (want 0)" unless $nat == 1 && $npc == 0;
        my ($third);
        if ($b =~ /\bgov_field_at\s*\(\s*g_pres_log\s*\.\s*field_lace\s*,\s*g_pres_log\s*\.\s*field_lof\s*,/g) {
            my $open = index($b, '(', $-[0]);
            my $args = balanced($b, $open);
            $third = $args; $third =~ s/^.*?,.*?,//s if defined $third; $third =~ s/\s+//g if defined $third;
        }
        push @x, "R16 (g): ks_field's gov_field_at( does not begin gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, and end with the third argument g_machine.timing.cck (the driver's one boundary clock read); found third argument '" . (defined $third ? $third : "-") . "'" unless defined $third && $third eq 'g_machine.timing.cck';
        my $nt = () = $b =~ /\btiming\b/g;
        push @x, "R16 (g): ks_field names the token timing $nt times (want exactly 1: the driver's clock read)" unless $nt == 1;
    }
    my $gp = func_of($MAIN, 'gov_field_paced');
    if (!$gp) { push @x, "R16 (g): gov_field_paced does not exist in main.c"; }
    else { my $n = () = $gp->{body} =~ /\bgov_field_at\s*\(/g; push @x, "R16 (g): gov_field_paced's body contains $n gov_field_at( (want exactly 1)" unless $n == 1; }
    push @x, "R16 (g): a function named ks_on_frame exists in main.c (Form C is not adopted)" if grep { $_->{name} eq 'ks_on_frame' } funcs($mn);
    # (i) am_fb_rpi4_sink assigns a non-NULL on_frame, and defines it
    my $fbf = load("src/hal/rpi4/am_fb_rpi4.c");
    if ($fbf->{empty}) { push @x, "R16 (g) (i): cannot read am_fb_rpi4.c"; }
    else {
        my ($sk) = grep { $_->{name} eq 'am_fb_rpi4_sink' } funcs($fbf);
        my @asg = $sk ? ($sk->{body} =~ /\bon_frame\s*=(?!=)[^;]*;/g) : ();
        (my $a0 = ($asg[0] // '')) =~ s/\s+/ /g;
        push @x, "R16 (g) (i): am_fb_rpi4_sink's body must contain exactly one assignment to on_frame, 's.on_frame = fb_on_frame;' (found " . scalar(@asg) . ": '$a0')" unless @asg == 1 && $sk->{body} =~ /\bs\s*\.\s*on_frame\s*=\s*fb_on_frame\s*;/;
        push @x, "R16 (g) (i): fb_on_frame is not defined in am_fb_rpi4.c" unless grep { $_->{name} eq 'fb_on_frame' } funcs($fbf);
        # [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15, D16.1 (Gate 3 part B): fb_on_frame is no longer a no-op in a flip image - it zeroes
        #  the draw buffer's after-marker count and, with the cut, calls the hook fc_start installs (ks_cut). Pinned here, in every view: its body names
        #  no machine object (g_machine, m->, am_machine_t, a timing member, the log) and calls nothing but bh_frame_end( (the hash images) and the
        #  installed hook through fb->fc_cut_hook(. (ii) below is unchanged: the hook is installed by am_fb_rpi4_set_cut_hook, never by an
        #  assignment to g_fb_sink or its on_frame.]
        my ($ff) = grep { $_->{name} eq 'fb_on_frame' } funcs($fbf);
        if ($ff) {
            my $b = $ff->{body}; my @hit;
            push @hit, 'g_machine' if $b =~ /\bg_machine\b/; push @hit, 'm->' if $b =~ /\bm\s*->/; push @hit, 'am_machine_t' if $b =~ /\bam_machine_t\b/;
            push @hit, 'a timing member' if $b =~ /(?:\.|->)\s*timing\b/; push @hit, 'the log' if $b =~ /\bg_pres_log\b|\bam_present_log_t\b|\bfield_l(?:ace|of)\b/;
            my @calls = grep { $_ !~ /^(?:if|for|while|switch|return|sizeof)$/ } ($b =~ /\b(\w+)\s*\(/g);
            my @bad = grep { $_ ne 'bh_frame_end' && $_ ne 'fc_cut_hook' } @calls;
            push @x, "R16 (g) (i): fb_on_frame names a machine object (" . join(", ", @hit) . ")" if @hit;
            push @x, "R16 (g) (i): fb_on_frame calls " . join(", ", @bad) . " (want only bh_frame_end and the installed hook fb->fc_cut_hook)" if @bad;
        }
    }
    # (ii) main.c assigns no .on_frame to the Kickstart sink
    {
        my $code = $mn->{code};
        my $n1 = () = $code =~ /\bg_fb_sink\s*\.\s*on_frame\s*=(?!=)/g;
        push @x, "R16 (g) (ii): main.c assigns g_fb_sink.on_frame ($n1 time(s)); the Kickstart sink's on_frame must stay am_fb_rpi4_sink's non-NULL one" if $n1;
        my @gs = $code =~ /\bg_fb_sink\s*=(?!=)([^;]*;)/g; my @badg = grep { my $t = $_; $t =~ s/\s+//g; $t ne 'am_fb_rpi4_sink(&g_fb);' } @gs;
        push @x, "R16 (g) (ii): main.c assigns g_fb_sink other than by 'g_fb_sink = am_fb_rpi4_sink(&g_fb);': " . join(" | ", @badg) if @badg;
        my @of = sort($code =~ /\b(\w+)\s*\.\s*on_frame\s*=(?!=)/g);
        push @x, "R16 (g) (ii): main.c's .on_frame assignments are [" . join(", ", @of) . "], want exactly the stage images' null-fill sinks [eff_sink, lut_sink, null_sink]" unless join(",", @of) eq 'eff_sink,lut_sink,null_sink';
        my @calls; while ($code =~ /\bguest_run_kickstart\s*\(/g) { push @calls, $-[0]; }
        my $okc = 0;
        if (@calls == 1) {
            my $args = balanced($code, index($code, '(', $calls[0]));
            if (defined $args) { my @al = map { my $t = $_; $t =~ s/\s+//g; $t } split(/,/, $args); $okc = 1 if @al >= 2 && $al[1] eq '&g_fb_sink'; }
            for my $o (qw(null_sink eff_sink lut_sink)) { $okc = 0 if defined $args && $args =~ /\b\Q$o\E\b/; }
        }
        push @x, "R16 (g) (ii): main.c must call guest_run_kickstart exactly once, passing &g_fb_sink (and none of null_sink, eff_sink, lut_sink)" unless $okc;
    }
    # [Added by ADR-0086 (R0564), Amendment A1 RATIFIED by Francesco 2026-11-18, Amends row 23c; spec revision 3, 10.3:]
    # (iii) the Kickstart sink's on_line is written only by am_fb_rpi4_panel_latch, to panel_line_open or panel_line_closed; its on_frame and
    # ctx only by am_fb_rpi4_sink's return; the switch's four pointers are set only in am_fb_rpi4_panel_attach. Read from am_fb_rpi4.c.
    {
        my $fb3 = load("src/hal/rpi4/am_fb_rpi4.c");
        if ($fb3->{empty}) { push @x, "R16 (g) (iii): cannot read am_fb_rpi4.c"; }
        else {
            my %fn3 = map { $_->{name} => $_ } funcs($fb3);
            my $c3 = $fb3->{code};
            my $nol = () = $c3 =~ /->\s*on_line\s*=(?!=)/g;
            my $lat = $fn3{am_fb_rpi4_panel_latch} ? $fn3{am_fb_rpi4_panel_latch}{body} : '';
            my @vals = $lat =~ /\bpanel_sink\s*->\s*on_line\s*=(?!=)([^;]*);/g;
            my $nlat = scalar @vals;
            my @badv = grep { my $v = $_; $v =~ s/\s+//g; $v ne '(fb->panel_top_x!=0u)?fb->panel_line_open:fb->panel_line_closed' } @vals;
            push @x, "R16 (g) (iii): am_fb_rpi4.c writes a sink's ->on_line $nol time(s), $nlat in am_fb_rpi4_panel_latch through panel_sink (want 1 and 1)" if $nol != 1 || $nlat != 1;
            push @x, "R16 (g) (iii): the latch writes on_line a value other than (fb->panel_top_x != 0u) ? fb->panel_line_open : fb->panel_line_closed: " . join(" | ", @badv) if @badv;
            my $nof = () = $c3 =~ /\bpanel_sink\s*->\s*(?:on_frame|ctx)\s*=(?!=)/g;
            push @x, "R16 (g) (iii): am_fb_rpi4.c writes panel_sink->on_frame or ->ctx ($nof time(s)); only am_fb_rpi4_sink's return sets them" if $nof;
            my $att = $fn3{am_fb_rpi4_panel_attach} ? $fn3{am_fb_rpi4_panel_attach}{body} : '';
            for my $mbr (qw(panel_sink panel_line_closed panel_line_open panel_base)) {
                my $all = () = $c3 =~ /->\s*\Q$mbr\E\s*=(?!=)/g;
                my $in  = () = $att =~ /->\s*\Q$mbr\E\s*=(?!=)/g;
                push @x, "R16 (g) (iii): $mbr is assigned $all time(s), $in in am_fb_rpi4_panel_attach (want all of them there, at least one)" if $all != $in || $in < 1;
            }
        }
    }
    # (h) the governor's body names no machine object
    for my $fnm (qw(gov_field_at gov_present_gated gov_present_and_track gov_arm_instrument gov_deadline)) {
        my $s = func_of($MAIN, $fnm);
        if (!$s) { push @x, "R16 (h): $fnm does not exist in main.c"; next; }
        my @hit;
        push @hit, 'g_machine' if $s->{body} =~ /\bg_machine\b/;
        push @hit, 'm->' if $s->{body} =~ /\bm\s*->/;
        push @hit, 'am_machine_t' if $s->{body} =~ /\bam_machine_t\b/ || $s->{sig} =~ /\bam_machine_t\b/;
        push @hit, 'a timing member' if $s->{body} =~ /(?:\.|->)\s*timing\b/;
        push @x, "R16 (h): $fnm names a machine object (" . join(", ", @hit) . "); the governor takes its parity and clock as arguments" if @hit;
    }
    return @x;
}
sub r17 {   # -> messages
    my @x;
    my ($w, $seen) = r17_writes();
    push @x, @$w;
    # a rule that resolves nothing passes vacuously: every owner function must have been seen writing
    for my $own (qw(bus_pres_push_row bus_pres_push_sample bus_pres_make_room am_bus_present am_bus_present_start am_bus_present_window am_denise_replay den_apply_entry)) {
        push @x, "R17: the resolver saw no write by $own - the rule is not resolving the log's objects (refusing to pass vacuously)" unless $seen->{$own};
    }
    # the type is named in two files only
    my @rowtype;
    for my $rel (@R_ALL) { my $f = load($rel); next if $f->{empty}; push @rowtype, $rel if $f->{code} =~ /\bam_pres_row_t\b/; }
    push @x, "R17: am_pres_row_t is named in [" . join(", ", @rowtype) . "], want only src/machine/am_bus.c and include/aminds/am_present.h" unless join(",", sort @rowtype) eq 'include/aminds/am_present.h,src/machine/am_bus.c';
    # reads: draining
    my %d = body_counts(qr/\bdraining\b/, @R_ALL);
    my %okd = map { $_ => 1 } qw(am_bus_present am_machine_step am_machine_reset machine_reset am_bus_present_start am_bus_present_window am_bus_display_attach am_bus_display_detach bus_audio_change);
    my @badd = grep { my ($fn) = /:([^:]+)$/; $_ !~ /^include\/aminds\/am_present\.h:/ && !$okd{$fn} } sort keys %d;
    push @x, "R17: draining is named outside the listed functions: " . join(", ", @badd) if @badd;
    # reads: the HAL and tools name the log's members only in ks_on_status and ks_field
    my %fs;
    for my $rel (grep { m{^(?:src/hal|tools)/} } @R_C) {
        my $f = load($rel); next if $f->{empty};
        for my $s (grep { $_->{kind} eq 'obj' } @{$f->{st}}) { my %m = type_map($s->{text}); for my $nm (keys %m) { $fs{$rel}{$nm} = 1 if $m{$nm}[0] eq 'am_present_log_t'; } }
    }
    my %acc;
    for my $rel (grep { m{^(?:src/hal|tools)/} } @R_C) {
        my $f = load($rel); next if $f->{empty};
        my @objs = $fs{$rel} ? sort keys %{$fs{$rel}} : ();
        for my $s (funcs($f)) {
            my $b = norm_pres($s->{body});
            for my $o (@objs, '__PRES__') {
                while ($b =~ /\b\Q$o\E\s*(?:\.|->)\s*(\w+)/g) { $acc{"$rel:$s->{name}"}{$1} = 1; }
            }
        }
    }
    my %want_acc = ("src/hal/rpi4/main.c:ks_on_status" => "inline_drains,row_peak,smp_peak", "src/hal/rpi4/main.c:ks_field" => "field_lace,field_lof",
                    # [R0555 / ADR-0085 D4.7 (the trigger "inline_drains > 0 ... the exporter's log"), D10.3: the cores exporter's log line reads the three
                    #  instrument words, as the board's status line does; nothing else of the log]
                    "tools/refexport/refexport.c:rx_run" => "inline_drains,row_peak,smp_peak");
    # [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D6.1, D16.1 (Gate 3 part B): in the F view (the flip
    #  image with the cut at the marker) ks_cut is ONE NEW READER SITE of the two words ADR-0072 D6 lets the HAL read - field_lace and field_lof, read
    #  at the marker by the hook fb_on_frame calls - and nothing else of the log; in views 0, 1 and C ks_cut does not exist and the list is as before.]
    $want_acc{"src/hal/rpi4/main.c:ks_cut"} = "field_lace,field_lof" if $CORES_ON eq 'F';
    my %got_acc = map { $_ => join(",", sort keys %{$acc{$_}}) } keys %acc;
    push @x, "R17: src/hal and tools name the log's members at [" . join("; ", map { "$_: $got_acc{$_}" } sort keys %got_acc) . "], want only [" . join("; ", map { "$_: $want_acc{$_}" } sort keys %want_acc) . "]" unless eq_hash(\%got_acc, \%want_acc);
    return @x;
}
# R18 - the driver's reads of the machine in guest_run_kickstart, by class (ADR-0072 D9; specification section 3.1)
my %R18_TABLE = (   # path => [class I sites, class B sites, ROM-load sites]
    'chipset.bplcon0' => [1,0,0], 'chipset.cia_a' => [2,0,0], 'chipset.dmacon' => [1,0,0], 'chipset.dsk_active' => [1,0,0], 'chipset.dsk_len' => [1,0,0],
    'chipset.dsk_overflows' => [2,0,0], 'chipset.dsk_underruns' => [2,0,0], 'cpu.pc' => [3,0,0], 'denise.colour[0]' => [1,0,0],
    'drive.chng' => [1,0,0], 'drive.cyl' => [1,0,0], 'drive.medium' => [1,0,0], 'drive.medium->generation' => [1,0,0], 'drive.motor' => [1,0,0],
    'drive.side' => [1,0,0], 'drive.trk_dirty' => [1,0,0], 'memory' => [0,0,1], 'timing.cck' => [6,7,0], 'timing.frame' => [4,0,0], 'timing.vpos' => [0,1,0],
);
sub enclosing_call {   # text, position -> the name of the innermost call whose argument list contains the position, or undef
    my ($t, $pos) = @_;
    my $d = 0;
    for (my $i = $pos - 1; $i >= 0; $i--) {
        my $c = substr($t, $i, 1);
        if ($c eq ')') { $d++; }
        elsif ($c eq '(') {
            if ($d == 0) { my $pre = substr($t, 0, $i); return $pre =~ /(\w+)\s*$/ ? $1 : undef; }
            $d--;
        } elsif ($c eq ';' || $c eq '{' || $c eq '}') { return undef; }
    }
    return undef;
}
sub stmt_around {   # text, position -> the enclosing statement (up to ; or { at paren depth 0), whitespace collapsed
    my ($t, $pos) = @_;
    my $s = $pos; $s-- while $s > 0 && substr($t, $s - 1, 1) !~ /[;{}]/;
    my ($d, $e) = (0, $s);
    for ($e = $s; $e < length $t; $e++) {
        my $c = substr($t, $e, 1);
        if ($c eq '(') { $d++; } elsif ($c eq ')') { $d--; }
        elsif ($d <= 0 && ($c eq ';' || $c eq '{')) { last; }
    }
    my $st = substr($t, $s, $e - $s); $st =~ s/\s+/ /g; $st =~ s/^ | $//g;
    return $st;
}
sub r18 {   # -> messages
    my @x;
    my $gk = func_of("src/hal/rpi4/guest.c", 'guest_run_kickstart');
    if (!$gk) { return ("R18: guest_run_kickstart does not exist in guest.c"); }
    my $b = $gk->{body};
    # (a) the list, by class
    my (%cnt, @unclass);
    while ($b =~ /(?<![\w.>])m\s*->\s*(\w+(?:\s*(?:\.|->)\s*\w+|\s*\[[^\]]*\])*)/g) {
        my ($path, $pos) = ($1, $-[0]); $path =~ s/\s+//g;
        my $st = stmt_around($b, $pos);
        my $cls;
        if ($path eq 'memory' && $st =~ /^if\s*\(\s*am_memory_load_rom\s*\(/) { $cls = 2; }
        elsif ($st =~ /\b(?:mark_cck|next_status|d_cck)\b/ || $st =~ /^g_ks_key_line\s*=/) { $cls = 1; }
        elsif ($st =~ /^(?:put_dec_width|put_dec|ks_put_hex|uart0_puts)\s*\(/ || $st =~ /^(?:uint32_t pc|uint64_t cck0|int p|led|max_step_cck)\s*=/ || $st =~ /^if\s*\(\s*m->timing\.cck\s*-\s*cck0\s*>\s*max_step_cck\s*\)/
                 || $st =~ /^if\s*\(\s*m->chipset\.(?:dsk_overflows|dsk_underruns)\s*==\s*0xFFFFu\s*\)/) { $cls = 0; }
        else { push @unclass, "$path in '$st'"; next; }
        $cnt{$path}[$cls]++;
    }
    push @x, "R18 (a): a read through m-> whose statement is in neither class (a print, a comparison selecting a print, a printed loop local; or a baseline statement): " . join("; ", @unclass) if @unclass;
    my @diff;
    for my $p (sort(keys %R18_TABLE, keys %cnt)) {
        my @want = @{ $R18_TABLE{$p} // [0,0,0] }; my @got = map { $_ // 0 } @{ $cnt{$p} // [] }; push @got, 0 while @got < 3;
        push @diff, "$p (I/B/ROM: found " . join("/", @got) . ", listed " . join("/", @want) . ")" if join("/", @want) ne join("/", @got);
    }
    my %seenp; @diff = grep { !$seenp{$_}++ } @diff;
    push @x, "R18 (a): the instruments' list (every m-> path, its sites and class) differs at: " . join("; ", @diff) if @diff;
    # (b) read-only
    my @tw = grep { $_->[0] eq 'm' && $_->[1] =~ /\S/ } writes_in($b);
    push @x, "R18 (b): " . scalar(@tw) . " m-> expression(s) are the target of a write in guest_run_kickstart" if @tw;
    my ($amp, $amp_ok) = (0, 0);
    while ($b =~ /&\s*m\s*->/g) { $amp++; my $fn = enclosing_call($b, $-[0]); $amp_ok++ if defined $fn && ($fn eq 'am_cia_port_a_pin' || $fn eq 'am_memory_load_rom'); }
    push @x, "R18 (b): &m-> occurs $amp time(s), $amp_ok as the argument of am_cia_port_a_pin( or am_memory_load_rom( (the only two)" unless $amp == $amp_ok;
    my %okm = map { $_ => 1 } qw(am_machine_init am_machine_reset am_machine_step am_machine_shutdown am_machine_attach_display_sink am_machine_attach_audio_sink am_machine_present_start am_machine_present_window am_line_attach am_line_watch_init am_line_watch_step am_line_watch_rebase am_machine_line_barriers);
    my @badm;
    while ($b =~ /(?<![\w.>&])m\b(?!\s*->)/g) { my $fn = enclosing_call($b, $-[0]); push @badm, defined $fn ? $fn : "(not a call argument)" unless defined $fn && $okm{$fn}; }
    push @x, "R18 (b): m is passed bare to " . join(", ", @badm) . ", which is not a listed machine-facing call" if @badm;
    # (c) ks_on_status
    my $ks = func_of($MAIN, 'ks_on_status');
    if (!$ks) { push @x, "R18 (c): ks_on_status does not exist in main.c"; }
    else {
        my @mo; push @mo, 'g_machine' if $ks->{body} =~ /\bg_machine\b/; push @mo, 'm->' if $ks->{body} =~ /\bm\s*->/;
        push @x, "R18 (c): ks_on_status names a machine object (" . join(", ", @mo) . ")" if @mo;
        my $nr = () = $ks->{body} =~ /\bkbd_input_port\s*\(\s*\)\s*->\s*refused\b/g; my $nk = () = $ks->{body} =~ /\bkbd_input_port\s*\(/g;
        push @x, "R18 (c): ks_on_status reads kbd_input_port()->refused $nr time(s) and calls kbd_input_port( $nk time(s) (want once each: its one input from another process)" unless $nr == 1 && $nk == 1;
    }
    # (e) class (B)'s one file-scope destination
    my @gt;   # assignments whose target is a g_-prefixed object and whose right-hand side has an m-> expression
    while ($b =~ /(?<![\w.>])(g_\w+)((?:\s*(?:->|\.)\s*\w+|\s*\[[^\]]*\])*)\s*(?:<<=|>>=|[-+*\/%&|^]=|=(?!=))([^;]*);/g) { my ($tg, $rhs) = ($1, $3); push @gt, $tg if $rhs =~ /(?<![\w.>])m\s*->/; }
    push @x, "R18 (e): the assignments in guest_run_kickstart to a file-scope object with an m-> expression on the right are [" . join(", ", @gt) . "], want exactly [g_ks_key_line]" unless @gt == 1 && $gt[0] eq 'g_ks_key_line';
    my ($asg_key) = ($b =~ /\bg_ks_key_line\s*=\s*m\s*->\s*timing\s*\.\s*vpos\s*;/) ? 1 : 0;
    push @x, "R18 (e): g_ks_key_line is not assigned 'm->timing.vpos' in guest_run_kickstart" unless $asg_key;
    my %kl = body_counts(qr/\bg_ks_key_line\b/, "src/hal/rpi4/guest.c");
    my %want_kl = ("src/hal/rpi4/guest.c:guest_run_kickstart" => 2, "src/hal/rpi4/guest.c:guest_boundary_key" => 1, "src/hal/rpi4/guest.c:(file scope)" => 1);
    push @x, "R18 (e): g_ks_key_line occurs at [" . flat(%kl) . "], want [" . flat(%want_kl) . "] (the declaration; the one assignment and the argument of bh_boundary_key; guest_boundary_key's read)" unless eq_hash(\%kl, \%want_kl);
    my $kb = func_of("src/hal/rpi4/guest.c", 'guest_run_kickstart');
    push @x, "R18 (e): g_ks_key_line is not the argument of bh_boundary_key( in guest_run_kickstart" unless $kb->{body} =~ /\bbh_boundary_key\s*\(\s*g_ks_key_line\b|\bbh_boundary_key\s*\([^;]*,\s*g_ks_key_line\b/;
    my %gbk = body_counts(qr/\bguest_boundary_key\s*\(/, grep { $_ ne 'src/hal/rpi4/guest.c' } @R_C);
    push @x, "R18 (e): guest_boundary_key( is called outside guest.c from [" . flat(%gbk) . "], want only src/hal/rpi4/kbd_input.c" unless join(",", sort keys %gbk) =~ /^src\/hal\/rpi4\/kbd_input\.c:[\w]+$/;
    return @x;
}
# R17 (e) (R0532, ADR-0072 A1.D3; specification 2.2) - the window's pins: R-WINDOW-COUPLING's mechanical half (T-PICT-W's poison is the other)
sub r17e {
    my @x;
    # (1) am_machine_present_window( is called from guest_run_kickstart only (the exporter and every other driver keep the whole row); am_bus_present_window( from its machine wrapper only
    my %c1 = body_counts(qr/\bam_machine_present_window\s*\(/, @R_C);
    push @x, "R17 (e) (1): am_machine_present_window( is called at [" . flat(%c1) . "], want only src/hal/rpi4/guest.c:guest_run_kickstart" unless join(",", sort keys %c1) eq 'src/hal/rpi4/guest.c:guest_run_kickstart';
    my %c1b = body_counts(qr/\bam_bus_present_window\s*\(/, @R_C);
    push @x, "R17 (e) (1): am_bus_present_window( is called at [" . flat(%c1b) . "], want only src/machine/am_machine.c:am_machine_present_window" unless join(",", sort keys %c1b) eq 'src/machine/am_machine.c:am_machine_present_window';
    # (2) main.c calls guest_set_present_window( exactly once, with the four arguments in order (a literal fails).
    #     R0550 (ADR-0058 Amendment A3, RATIFIED 2026-11-02; specs/presented_area.md 3): the first two are the model's identifiers, the last two the
    #     presented rectangle's copy range through the HAL header's helpers (the rectangle is the standard window plus 8 lores pixels each side, clipped to the log slot)
    #     [Amended in place by R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; A5.D8; specs/visible_area.txt
    #      VA-4.1, section 4), dated 2026-12-04: R-WINDOW-COUPLING FIRES and this is its check. The declared range is now the rung's: (0, 908) over the 257
    #      lines 44..300 on the WIDE and MID rungs (a row's tail is the next row's periods 0..tail-1), (258, 640) over 256 on STD, so the LINES argument is
    #      am_fb_rpi4_copy_lines(&g_fb). Was: AM_CHIPSET_PAL_STD_WINDOW_LINES. This file is shared with R0578 (non-adjacent hunks): re-verified at integration.]
    #     [R0581: A6 replaced this rule. Amended in place by R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci;
    #      Q-2 compila (Recommended)"; A6.D8, ADR-0072 A1.D3 annotated; specs/full_height.txt FH-4.1, section 4), dated 2026-12-06: the declared range is the
    #      frame's: (29, 284, 0, 908) on the tall frame, (44, 257, 0, 908) on WIDE and MID, (44, 256, 258, 640) on STD, so the FIRST-LINE argument is
    #      am_fb_rpi4_copy_first_line(&g_fb) (29 or 44). Was: AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE. Found by R0581 Gate 3's development pass over the verify recipe.]
    my %c2 = body_counts(qr/\bguest_set_present_window\s*\(/, $MAIN);
    push @x, "R17 (e) (2): $MAIN calls guest_set_present_window( at [" . flat(%c2) . "], want exactly one call" unless scalar(keys %c2) == 1 && (values %c2)[0] == 1;
    my $mf = load($MAIN);
    push @x, "R17 (e) (2): $MAIN's guest_set_present_window call does not take am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb), am_fb_rpi4_copy_first(&g_fb), am_fb_rpi4_copy_periods(&g_fb) in that order (identifiers, not literals)"
        unless !$mf->{empty} && $mf->{code} =~ /\bguest_set_present_window\s*\(\s*am_fb_rpi4_copy_first_line\s*\(\s*&g_fb\s*\)\s*,\s*am_fb_rpi4_copy_lines\s*\(\s*&g_fb\s*\)\s*,\s*am_fb_rpi4_copy_first\s*\(\s*&g_fb\s*\)\s*,\s*am_fb_rpi4_copy_periods\s*\(\s*&g_fb\s*\)\s*\)/;
    # (3) am_fb_rpi4.c indexes colour[ only as line->colour[x + first], twice, in fb_on_line, where `first` is am_fb_rpi4_pres_first( (R0550, A3: the standard
    #     window's first period less the margin); its line guards use the window's constants (unchanged)
    #     [Amended in place by R0579 (ADR-0058 A5.D2; specs/visible_area.txt VA-2.1 .. VA-2.4, section 4), dated 2026-12-04: A5 replaced this rule. fb_on_line
    #      indexes colour[ exactly as [x + first] twice (the head, woven and doubled) and [x] twice (the tail: the arriving row's periods 0..tail-1, woven and
    #      doubled), nothing else; the guards are the tail/head dispatch of VA-2.4 - row 300 passes the window guard only on a rung with a tail
    #      (win_row > LINES || (win_row == LINES && tail == 0u)), the head is refused at win_row >= LINES, and tail is am_fb_rpi4_tail_cols(. Was: exactly two
    #      colour[ sites, both [x + first]; the line-count guard win_row >= LINES alone.]
    #     [R0581: A6 replaced this rule. Amended in place by R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; A6.D2, specs/full_height.txt
    #      FH-2.1 .. FH-2.4, section 4), dated 2026-12-06: the frame's first line and line count come from the helpers - fl = am_fb_rpi4_first_line( (29 on
    #      the tall frame, 44 on the 512 frames) and nl = am_fb_rpi4_lines( (284; 256 + 1 with a tail) - so the first-line guard is vpos < fl and the
    #      dispatch is VA-2.4's on nl with the tall frame's one addition: no row writes past win_row nl - 1 on it (win_row > nl || (win_row == nl &&
    #      (tail == 0u || tall))), the head refused at win_row >= nl. The colour[ count (two and two, all in fb_on_line) is unchanged: the black at vpos 311
    #      (FH-2.3b) reads no colour. Was: vpos < AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, win_row >= / > / == AM_CHIPSET_PAL_STD_WINDOW_LINES. Found by R0581
    #      Gate 3's development pass over the verify recipe.]
    my $ff = load("src/hal/rpi4/am_fb_rpi4.c");
    if ($ff->{empty}) { push @x, "R17 (e) (3): cannot read src/hal/rpi4/am_fb_rpi4.c"; }
    else {
        my @idx = $ff->{code} =~ /\bcolour\s*\[\s*([^\]]*?)\s*\]/g;
        my @head = grep { /^x\s*\+\s*first$/ } @idx;
        my @tail = grep { /^x$/ } @idx;
        my @bad = grep { !/^x\s*\+\s*first$/ && !/^x$/ } @idx;
        push @x, "R17 (e) (3): am_fb_rpi4.c indexes colour[ " . scalar(@idx) . " time(s): " . scalar(@head) . " as [x + first], " . scalar(@tail) . " as [x], " . scalar(@bad) . " otherwise (" . join(" | ", @bad) . "); want exactly two and two"
            if @head != 2 || @tail != 2 || @bad;
        my $fo = func_of("src/hal/rpi4/am_fb_rpi4.c", 'fb_on_line');
        push @x, "R17 (e) (3): fb_on_line does not define first from am_fb_rpi4_pres_first(" unless $fo && $fo->{body} =~ /\bfirst\s*=\s*am_fb_rpi4_pres_first\s*\(/;
        push @x, "R17 (e) (3): fb_on_line does not define tail from am_fb_rpi4_tail_cols(" unless $fo && $fo->{body} =~ /\btail\s*=\s*am_fb_rpi4_tail_cols\s*\(/;
        my @inb = $fo ? ($fo->{body} =~ /\bcolour\s*\[/g) : ();
        push @x, "R17 (e) (3): the four colour[ sites are not all in fb_on_line" unless @inb == 4;
        push @x, "R17 (e) (3): fb_on_line's first-line guard does not read fl = am_fb_rpi4_first_line(, or its dispatch is not the tail/head one of VA-2.4 and FH-2.3 on nl = am_fb_rpi4_lines("
            unless $fo && $fo->{body} =~ /\bfl\s*=\s*am_fb_rpi4_first_line\s*\(\s*fb\s*\)/ && $fo->{body} =~ /\bnl\s*=\s*am_fb_rpi4_lines\s*\(\s*fb\s*\)/
                && $fo->{body} =~ /\bvpos\s*<\s*fl\b/ && $fo->{body} =~ /\bwin_row\s*>=\s*nl\b/
                && $fo->{body} =~ /\bwin_row\s*>\s*nl\s*\|\|\s*\(\s*win_row\s*==\s*nl\s*&&\s*\(\s*tail\s*==\s*0u\s*\|\|\s*tall\s*\)\s*\)/;
    }
    # (4) the window words are named by no function of src/hal or tools
    my %c4 = body_counts(qr/\bwin_(?:line0|lines|per0|pers)\b/, grep { m{^(?:src/hal|tools)/} } @R_C);
    push @x, "R17 (e) (4): the log's window words are named in src/hal or tools at [" . flat(%c4) . "], want none" if %c4;
    return @x;
}
# R19 (R0532, ADR-0072 A1.D4; specification 2.4) - the memcpy pins. The image check (tools/check_rpi4_boot_image.sh) and
# tests/check_fatfs_vendoring.sh carry the no-self-call proofs; this row pins the text.
sub r19 {
    my @x;
    my $fs = "src/hal/rpi4/freestanding.c";
    my $f = load($fs);
    if ($f->{empty}) { return ("R19: cannot read $fs"); }
    my $mc = func_of($fs, 'memcpy');
    if (!$mc) { push @x, "R19 (1): $fs defines no memcpy"; return @x; }
    # (2) the body calls nothing (no identifier followed by an opening parenthesis other than the statement keywords)
    my %kw = map { $_ => 1 } qw(if while for switch return sizeof);
    my @calls = grep { !$kw{$_} } ($mc->{body} =~ /\b([A-Za-z_]\w*)\s*\(/g);
    push @x, "R19 (2): memcpy's body calls " . join(", ", @calls) . "; a freestanding copy loop must contain no call" if @calls;
    # the word types are may_alias and not aligned(1)
    for my $t (qw(am_u64 am_u32)) {
        push @x, "R19 (2): the word type $t is not declared with __attribute__((may_alias))" unless $f->{code} =~ /\btypedef\s+\w+\s+\Q$t\E\s+__attribute__\s*\(\(\s*may_alias\s*\)\)\s*;/;
    }
    push @x, "R19 (2): freestanding.c names aligned( - the unaligned form of revision 1 (ADR-0072 A1, Alternative 6)" if $f->{code} =~ /\baligned\s*\(/ || $f->{code} =~ /__attribute__\s*\(\(\s*[^)]*\baligned\b/;
    # (3) memcpy( is called, in src/, only in the files of the sweep (specification 1.7)
    # [R0561 / ADR-0022 Amendment A1 D4, D5 O8 (RATIFIED by Francesco 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"); amended where it lives
    # because a ratified rule added a caller: src/machine/am_chipset.c's am_chipset_cia_exact copies the stored CIA (am_cia_t, 52 bytes on the
    # host) with memcpy into its caller's copy, which A1 D4 specifies ("memcpy of the stored CIA": the exact view is compared byte for byte by
    # am_chipset_state_equal, so its padding must be the stored bytes, which a struct assignment does not promise). The sweep's answer for
    # it (specification 1.7): a machine struct inside the chipset to a caller's local or a test's object - NOT the peripheral window; on core
    # 0 only, after mmu_enable, like every other bus-process copy. Was: am_bus.c, am_denise.c, am_memory.c.]
    my %c3 = body_counts(qr/\bmemcpy\s*\(/, grep { m{^src/} } @R_C);
    my %files = map { my ($fl) = /^(.*):/; $fl => 1 } keys %c3;
    push @x, "R19 (3): memcpy( is called in [" . join(", ", sort keys %files) . "], want only src/machine/am_bus.c, src/machine/am_chipset.c, src/machine/am_denise.c, src/machine/am_memory.c (a new caller is a question for the sweep)"
        unless join(",", sort keys %files) eq 'src/machine/am_bus.c,src/machine/am_chipset.c,src/machine/am_denise.c,src/machine/am_memory.c';
    return @x;
}
{
    my $n = 17;
    my @x;
    my @need = ("src/machine/am_bus.c", "src/machine/am_machine.c", "src/machine/am_denise.c", $MAIN, "src/hal/rpi4/guest.c", $RX, "src/hal/rpi4/am_fb_rpi4.c", "include/aminds/am_present.h", "src/hal/rpi4/freestanding.c");
    my @unread = map { $_->{rel} } grep { $_->{empty} } map { load($_) } @need;
    if (@unread) { push @x, "cannot read " . join(", ", @unread) . " (R16-R18 read them): refusing to pass on missing text"; }
    else {
        push @x, r16();
        push @x, r17();
        push @x, r18();
        push @x, r17e();
        push @x, r19();
    }
    if (!@x) {
        emit('PASS', $n, "the presentation log (R0528, ADR-0072): the sinks are invoked only from am_bus_deliver_rows, am_bus_deliver_samples and the drain am_bus_present, which is called only from the step's and the reset's last statement, the sinks' attach and detach and the one inline call E-PRES-FULL (R16 (a)-(c)); the in-clock branches are guarded and the closed list of 11 attach sites holds with the log given only to guest_run_kickstart and rx_run (R16 (d), (e)); the refusals exist (R16 (f)); the board's field work is gov_field_at called from ks_field with the log's parity and the driver's one clock read, the Kickstart sink's on_frame is am_fb_rpi4_sink's non-NULL one, and the governor's body names no machine object (R16 (g), (h)); every word of the log, the three flags and Denise's latch have their writers by object and function (R17); guest_run_kickstart's 40 reads of the machine are the listed 20 paths at their counts and classes, read-only, with class (B)'s one file-scope destination (R18); R0532 (ADR-0072 A1): the copy range's four words have their one writer am_bus_present_window, declared only by guest_run_kickstart from the constants fb_on_line reads (R17 (e)), and the board's memcpy is the tiered, call-free, may_alias form called only from the swept files (R19)");
    } else {
        emit('FAIL', $n, join("; ", @x));
    }
}

# ================================================================ R0541 (ADR-0080): row (7c) - the ON configuration's declared differences
{
    my $n = '7c';
    local $CORES_ON = 1;
    my @got;
    my $den = load($DEN);
    my ($bus, $mach) = (load("src/machine/am_bus.c"), load("src/machine/am_machine.c"));
    my $denh = load("include/aminds/am_denise.h");
    my $pau = load($PAU);
    push @got, map { "R12 am_denise.c: $_" } r12($den);
    push @got, map { "R12 am_paula.c: $_" } r12($pau);
    push @got, r13_denise($den, $denh->{code});
    push @got, r13_bus($bus, $mach);
    push @got, r14($bus, $mach, $den);
    push @got, r15($pau, $bus, $mach, $den);
    push @got, r17();
    # R13 (a), (b), (f) in the ON view: the cell words are written by atomic_store_explicit (ADR-0080 D3.1, D4.2), never by an assignment,
    # so the base's assignment counts read none there; the amended rule counts the explicit stores by function instead.
    my %st;
    for my $s (funcs($den)) {
        for my $w (qw(ring_w ring_r ring_overflow replayed_serial)) {
            my $k = () = $s->{text} =~ /\batomic_store_explicit\s*\(\s*&\s*den\s*->\s*\Q$w\E\b/g;
            $st{$w}{$s->{name}} += $k if $k;
        }
    }
    my %want_st = (ring_w => { am_denise_replay => 1, am_denise_init => 1 }, ring_r => { am_denise_ring_release => 1, am_denise_init => 1 },
                   ring_overflow => { am_denise_replay => 1, am_denise_init => 1 },
                   replayed_serial => { am_denise_replay => 1, am_denise_process_reset_only => 1, am_denise_init => 1 });
    my @stx;
    for my $w (sort keys %want_st) {
        push @stx, "R13-ON: $w is stored at [" . cnt_str(%{$st{$w} // {}}) . "] (want " . cnt_str(%{$want_st{$w}}) . ")" unless same_counts($st{$w} // {}, $want_st{$w});
    }
    my $o1 = 0; my $o0 = 0;
    for my $s (funcs($den)) {
        $o1++ if $s->{name} eq 'am_denise_replay' && $s->{text} =~ /atomic_store_explicit\s*\(\s*&\s*den->ring_overflow\s*,\s*1u\b/;
        $o0++ if $s->{name} eq 'am_denise_init' && $s->{text} =~ /atomic_store_explicit\s*\(\s*&\s*den->ring_overflow\s*,\s*0u\b/;
    }
    push @stx, "R13-ON: ring_overflow is not stored 1u by the replay and 0u by init" unless $o1 == 1 && $o0 == 1;
    # the declared differences, each with its decision (exact strings of the base rules' findings in the ON view)
    my %declared = (
        "R13 (a): ring_w is assigned at [none] (want exactly am_denise_replay x1 and am_denise_init x1)" => "D3.1: a cell word, stored with release (R13-ON above)",
        "R13 (b): ring_r is assigned at [none] (want exactly am_denise_ring_release x1 and am_denise_init x1)" => "D3.1: a cell word, stored with release (R13-ON above)",
        "R13 (f): ring_overflow is assigned at [none] (want exactly am_denise_replay x1 and am_denise_init x1)" => "D3.1: a cell word (R13-ON above)",
        "R13 (f): the replay does not assign ring_overflow = 1u exactly once" => "D3.1: stored 1u with release (R13-ON above)",
        "R13 (f): init does not assign ring_overflow = 0u exactly once" => "D3.1: stored 0u, relaxed, before any worker (R13-ON above)",
        "R13 (h): the bus reads Denise's ring_overflow at [src/machine/am_bus.c:bus_den_process, src/machine/am_bus.c:am_bus_cores_step_end] (want exactly one site, src/machine/am_bus.c:bus_den_process)"
            => "D4.7: on the cores schedule the latch is read at the step's end, after the waits, with acquire",
        "R15 (a): a call of a token at a function: bus_pa_through\@src/machine/am_bus.c:bus_den_hand_over occurs 2 time(s) (want 1)"
            => "D8.2 gate 1: on the cores schedule Paula goes through on core 0, then the record is published",
        "R15 (b): a read of Paula's word at a function: cursor\@src/machine/am_bus.c:cores_stall occurs 1 time(s) and is not listed"
            => "D10.4: the stall record's paula field",
        "R17: draining is named outside the listed functions: src/machine/am_machine.c:am_machine_cores_set_class, src/machine/am_machine.c:am_machine_cores_start, src/machine/am_machine.c:am_machine_cores_stop"
            => "D8.4 site 9 and D3.4: the cores entries are refused from inside a sink callback, as the step and the reset are",
        "R13 (a): ring_w occurs outside the replay, init, peek, release and the test-only last_row: am_denise_ring_mark"
            => "D7.2: am_denise_ring_mark, peek's twin, reads the oldest undelivered row's mark (ring_w with acquire)",
        "R13 (b): ring_r occurs outside init, the replay's guard, peek and release: am_denise_ring_mark"
            => "D7.2: am_denise_ring_mark reads ring_r, core 0's own word, as peek does",
    );
    # ---- [Amended by ADR-0081 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."), D17.4 and
    # D17.6; Amends row 26 (ADR-0072 D9's inventory amended for the cores images BY DECLARATION) and row 32 (ADR-0080 D4.2: one HAL read
    # of pub).] Row (7c) now runs ALL OF ROW (17) in the cores view - R16, R17 (above, R0541's), R18, R17 (e) and R19 - and requires their
    # findings to be EXACTLY ADR-0081 D17.4's list: R18 (a) one finding of eleven class (I) paths at 22 sites (matched site by site below),
    # R18 (b) two, R17 (e) (2) two, plus R0541's R17 item above. A finding not on the list, or a listed one (or site) gone, fails (7c). The
    # cores view is the UNION of every AM_CORES* macro (H and W's AM_CORES_FRAME_HASH with K's AM_CORES_SWITCH), which no image has
    # (D17.7): each item names the image kinds that hold it. The text of R16, R17, R18 and R19 is not edited; rows (1)-(17) still read the
    # OFF view, unchanged. Francesco accepted this knowingly as a change of the kind he refused at R0532 Q2b (ADR-0081, A-Q2).
    # [Annotated by ADR-0082 (R0543), RATIFIED by Francesco 2026-10-13 ("R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."), D10 and SPEC 5.4: "which no image has" held until R0543; since
    # R0543 image C (AM_CORES alone) is the shipped image and row (7d) below declares its inventory. (7c) still reads the union, for H, W and K.]
    my %r18a_declared = (   # "path in 'statement'" => [sites, decision, image kinds]
        "bus.stall in 'am_cores_stall_t sr = m->bus.stall'"
            => [3, "ADR-0080 D10.4 and ADR-0081 D7.4: the stall record by value for the FATAL printer - the step's stall (C H W K), the class switch's P -> S drain stall (K) and the status drain's (C H W K)", "C H W K"],
        "bus.fqw in 'o.fqw = m->bus.fqw'" => [2, "ADR-0080 D14 and Q3 (a): the full-queue wait count - the cores: block (H W K) and the field-end read (K)", "H W K"],
        "bus.ww in 'o.ww = m->bus.ww'" => [2, "ADR-0080 D14: the wrap wait count - the cores: block and the field-end read", "H W K"],
        "bus.mw in 'o.mw = m->bus.mw'" => [2, "ADR-0080 D15.4 and Q3 (a): the merge wait count - the cores: block and the field-end read", "H W K"],
        "bus.wait_spun[AM_CORES_W_WRAP] in 'o.wws = m->bus.wait_spun[AM_CORES_W_WRAP]'" => [2, "ADR-0081 D7.2 and A-Q3 (c): wws, the wrap waits that really waited - the cores: block and the field-end read", "H W K"],
        "bus.fqw_t in 'o.fqt = m->bus.fqw_t'" => [2, "Q3 (a): the full-queue wait's ticks - the cores: block and the field-end read", "H W K"],
        "bus.ww_t in 'o.wwt = m->bus.ww_t'" => [2, "Q3 (a): the wrap wait's ticks - the cores: block and the field-end read", "H W K"],
        "bus.mw_t in 'o.mwt = m->bus.mw_t'" => [2, "Q3 (a): the merge wait's ticks - the cores: block and the field-end read", "H W K"],
        "cores.P.pub in 'o.pub = m->cores.P.pub'" => [2, "ADR-0081 D7.2, D10.5 (pend, lag) and D17.8: the one HAL read of pub, a plain lvalue copy (Amends row 32, ADR-0080 D4.2) - the cores: block and the field-end read", "H W K"],
        "denise.replayed_serial in 'o.repl = m->denise.replayed_serial'" => [2, "ADR-0081 D7.2, D10.5: pend and lag - the cores: block and the field-end read", "H W K"],
        # [Amended by ADR-0085 A2 (R0558), RATIFIED by Francesco 2026-11-14 ("R0558: Q1 b, ... Q5 sì"), A2.1: the K stage reads the class that is ending, a plain lvalue, to bracket a class CHANGE only]
        "bus.den_cores in 'board_cores_k_switch_begin(m->bus.den_cores != 0u, want_p)'" => [1, "ADR-0085 A2.1 (R0555-KSW): the class of the interval that is ending, read by the K stage's switch bracket so that a call that changes nothing is not counted as a wait (the K image's field boundary)", "K"],
        "bus in 'if (am_bus_cores_quiesce(&m->bus) != AM_OK)'" => [1, "ADR-0080 D3.5 (2) and D15.6: the drain behind the status print's colour[0] read, a second call site of D9's quiesce (a section 14.2 point, Amends row 25)", "C H W K"],
    );
    my %row17_declared = (
        "R18 (b): &m-> occurs 4 time(s), 3 as the argument of am_cia_port_a_pin( or am_memory_load_rom( (the only two)"
            => "ADR-0080 D3.5 (2): the one more &m-> is the status drain's am_bus_cores_quiesce(&m->bus) (C H W K)",
        "R18 (b): m is passed bare to am_machine_cores_start, am_machine_cores_set_class, which is not a listed machine-facing call"
            => "ADR-0080 D15.6 and D15.4: the cores start after the window (C H W K) and the class switch at the field boundary (K)",
        "R17 (e) (2): src/hal/rpi4/main.c calls guest_set_present_window( at [none], want exactly one call"
            => "ADR-0081 D8.3 (R-BF-WINDOW): the H and W images declare no window (#ifndef AM_CORES_FRAME_HASH around main.c's call); K and C call it",
        # [Amended in place by R0579 (ADR-0058 A5.D8; specs/visible_area.txt section 4), dated 2026-12-04: the message of R17 (e) (2) names the call's new
        #  second argument, am_fb_rpi4_copy_lines(&g_fb); the declared difference is the same skip. Was: "... FIRST_LINE, _LINES, am_fb_rpi4_copy_first ..."]
        # [R0581: A6 replaced this rule. Amended in place by R0581 (ADR-0058 A6.D8; specs/full_height.txt section 4), dated 2026-12-06: the message of R17 (e) (2)
        #  names the call's new first argument, am_fb_rpi4_copy_first_line(&g_fb); the declared difference is the same skip. Was: "... take AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, ..."]
        "R17 (e) (2):  guest_set_present_window call does not take am_fb_rpi4_copy_first_line(&g_fb), am_fb_rpi4_copy_lines(&g_fb), am_fb_rpi4_copy_first(&g_fb), am_fb_rpi4_copy_periods(&g_fb) in that order (identifiers, not literals)"
            => "ADR-0081 D8.3: the same skip, seen by the rule's second clause (H and W)",
    );
    my $r18a_pre = "R18 (a): a read through m-> whose statement is in neither class (a print, a comparison selecting a print, a printed loop local; or a baseline statement): ";
    my (@row17x, %r18a_got);
    for my $f (r16(), r18(), r17e(), r19()) {
        if (index($f, $r18a_pre) == 0) { $r18a_got{$_}++ for split(/; /, substr($f, length $r18a_pre)); next; }
        if (exists $row17_declared{$f}) { $row17_declared{$f} = undef; next; }   # seen
        push @row17x, "an undeclared finding of row (17) in the cores view: $f";
    }
    for my $k (sort keys %row17_declared) {
        push @row17x, "a declared difference of row (17) is gone (remove it from the list): $k" if defined $row17_declared{$k};
    }
    my $r18a_sites = 0;
    for my $k (sort(keys %r18a_got, grep { !exists $r18a_got{$_} } keys %r18a_declared)) {
        my $got = $r18a_got{$k} // 0; my $want = exists $r18a_declared{$k} ? $r18a_declared{$k}[0] : 0;
        $r18a_sites += $got if $got == $want;
        next if $got == $want;
        push @row17x, $want == 0 ? "an undeclared R18 (a) read in the cores view: $k ($got site(s))"
                                 : "R18 (a) in the cores view: $k at $got site(s), declared $want (" . $r18a_declared{$k}[1] . "; images " . $r18a_declared{$k}[2] . ")";
    }
    my %g = map { $_ => 1 } @got;
    my @undeclared = grep { !exists $declared{$_} } @got;
    my @gone = grep { !exists $g{$_} } sort keys %declared;
    my @x = (@stx, map { "an undeclared finding: $_" } @undeclared);
    push @x, map { "a declared difference is gone (remove it from the list): $_" } @gone;
    push @x, @row17x;
    if (!@x) {
        emit('PASS', $n, "R0541 (ADR-0080): in the ON configuration (AM_CORES, AM_CORES_CHECK, AM_CORES_SWITCH) R12, R14 and the rest of R13, R15 and R17 hold as written; their findings are exactly the " . scalar(keys %declared) . " declared differences (the cell words written by explicit release stores - ring_w by the replay and init, ring_r by the release and init, ring_overflow 1u by the replay and 0u by init, replayed_serial last by the replay and the reset-only processing - the latch's read at the step's end, Paula through before the publication, the stall record's paula field, the cores entries' refusals from inside a callback, the mark's accessor am_denise_ring_mark reading the ring's two words as peek does); R0542 (ADR-0081 D17.4, A-Q2 (a)): all of row (17) in the cores view - R16 0, R19 0, R18 (c) and (e) 0 - holds but for exactly the declared list: R18 (a) " . scalar(keys %r18a_declared) . " paths at $r18a_sites sites (the stall copies, the cores: block's and the field-end read's copies, the quiesce), R18 (b) 2 (the quiesce's &m->; m bare to am_machine_cores_start and am_machine_cores_set_class), R17 (e) (2) 2 (the H and W window skip)");
    } else {
        emit('FAIL', $n, join("; ", @x));
    }
}


# ================================================================ R0543 (ADR-0082 D10): row (7d) - image C's declared inventory
# R-CORES-ONVIEW (ADR-0081 D17, A-Q2 (a); its default-flip trigger fired at R0543): the shipped image runs the cores schedule, so ADR-0072 D9's
# inventory for it is no longer the OFF view's and is not the union of (7c) either (the union holds items that only H, W and K carry). Row (7d)
# runs ALL OF ROW (17) - R16, R17 (R0541's, above), R18, R17 (e), R19 - in the C view (AM_CORES and nothing else) and requires the findings to be
# EXACTLY the "C" part of ADR-0081 D17.4's list: R17 x1, R18 (a) x1 (two paths at three sites, class (I)), R18 (b) x2. Nothing in R16-R19 is
# edited; (7c) is untouched (the union, for H, W and K).
# [Amended by ADR-0084 (R0546), RATIFIED by Francesco 2026-10-15 ("R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D16.1: the row now runs row (17) in
#  TWO views - C (above) and F, image C with AM_CORES_FLIP and AM_CORES_FLIP_CUT defined - and requires each to find exactly the list below. F's list
#  was derived by running (Gate 3 part A): it is C's list, item for item and site for site - the flip core's core-0 code (fc_start, the status block,
#  the governor's cut, the watch) names no machine object and reads no log word. A difference in either view fails the row.]
# [Amended again by ADR-0084 (R0546), D6.1, D16.1 (Gate 3 part B, the cut at the marker): F's list is still C's list, item for item - because R17's
#  reader list itself now names ks_cut's reads of field_lace and field_lof in the F view (R17, above: one new reader site, the only log words the cut
#  reads). Derived by running at part B: without that line the F view finds exactly one more item, the R17 reader list with ks_cut in it.]
# [Amended by R0546 Gate 5, the freeze (ADR-0084 D8.5, D16.1): from the freeze commit the F view IS the shipped image's (the default Kickstart image
#  computes AMINDS_FLIP_CORE and AMINDS_FLIP_CUT ON) and C is the flip-off image, typed -DAMINDS_FLIP_CORE=OFF. The F list is re-derived by running at
#  the freeze, after the diagnostic options' removal (their AM_CORES_FLIP_DIAG_* blocks were undefined in every view): unchanged, C's list item for
#  item with ks_cut's two log words declared in R17's F-view reader list. Nothing in the row's code changes.]
{
    my $n = '7d';
    my %r17_declared = (
        "R17: draining is named outside the listed functions: src/machine/am_machine.c:am_machine_cores_start, src/machine/am_machine.c:am_machine_cores_stop"
            => "ADR-0080 D8.4 site 9 and D3.4: the cores entries are refused from inside a sink callback, as the step and the reset are (the class switch is K's)",
    );
    my %r18a_declared = (   # "path in 'statement'" => [sites, decision]
        "bus.stall in 'am_cores_stall_t sr = m->bus.stall'"
            => [2, "ADR-0080 D10.4 and ADR-0081 D7.4: the stall record by value for the FATAL printer - the step's stall and the status drain's (the class switch's is K's)"],
        "bus in 'if (am_bus_cores_quiesce(&m->bus) != AM_OK)'"
            => [1, "ADR-0080 D3.5 (2) and D15.6: the drain behind the status print's colour[0] read (Amends row 25)"],
    );
    my %r18b_declared = (
        "R18 (b): &m-> occurs 4 time(s), 3 as the argument of am_cia_port_a_pin( or am_memory_load_rom( (the only two)"
            => "ADR-0080 D3.5 (2): the one more &m-> is the status drain's am_bus_cores_quiesce(&m->bus)",
        "R18 (b): m is passed bare to am_machine_cores_start, which is not a listed machine-facing call"
            => "ADR-0080 D15.6: the cores start after the window call",
    );
    my $r18a_pre = "R18 (a): a read through m-> whose statement is in neither class (a print, a comparison selecting a print, a printed loop local; or a baseline statement): ";
    my @x; my $sites = 0;
    for my $view ('C', 'F') {   # [R0546, D16.1: the F view beside C]
    local $CORES_ON = $view;
    my %r18a_got;
    my %seen;
    for my $f (r17(), r16(), r18(), r17e(), r19()) {
        if (index($f, $r18a_pre) == 0) { $r18a_got{$_}++ for split(/; /, substr($f, length $r18a_pre)); next; }
        if (exists $r17_declared{$f} || exists $r18b_declared{$f}) { $seen{$f}++; next; }
        push @x, "an undeclared finding of row (17) in the $view view: $f";
    }
    for my $k (sort(keys %r17_declared, keys %r18b_declared)) {
        push @x, "a declared difference of row (17) is gone from the $view view (remove it from the list): $k" unless $seen{$k};
    }
    $sites = 0;
    for my $k (sort(keys %r18a_got, grep { !exists $r18a_got{$_} } keys %r18a_declared)) {
        my $got = $r18a_got{$k} // 0; my $want = exists $r18a_declared{$k} ? $r18a_declared{$k}[0] : 0;
        $sites += $got if $got == $want;
        next if $got == $want;
        push @x, $want == 0 ? "an undeclared R18 (a) read in the $view view: $k ($got site(s))"
                            : "R18 (a) in the $view view: $k at $got site(s), declared $want (" . $r18a_declared{$k}[1] . ")";
    }
    }
    if (!@x) {
        emit('PASS', $n, "R0543 (ADR-0082): in image C's configuration (AM_CORES alone) row (17) - R16, R17, R18, R17 (e), R19 - finds exactly the C part of ADR-0081 D17.4: R17 x1 (the cores entries), R18 (a) x1 (2 paths at $sites sites, class (I): the step's and the status drain's stall copies and the quiesce), R18 (b) x2 (the one more &m->, the bare m to am_machine_cores_start); nothing the H, W and K images carry (the cores: block's counters, the field-end reads, the class switch, the skipped window call) is in the shipped inventory, and R16-R19's text is not edited; R0546 (ADR-0084 D16.1): the F view (C with AM_CORES_FLIP and AM_CORES_FLIP_CUT) finds the same list, item for item, with ks_cut's reads of field_lace and field_lof declared in R17's F-view reader list (Gate 3 part B)");
    } else {
        emit('FAIL', $n, join("; ", @x));
    }
}

# ---------------------------------------------------------------- (19) R0571: the XD view of the disk unit and its driver
# [R0571, ADR-0092 D5.1, D7, D11, RATIFIED by Francesco 2026-11-24; spec 11.3] In the AM_EXT_DRIVES view: am_disk_io_t is the default
# view's 21 members plus `unit`, tagged [machine]; am_disk_io_init_unit is the wiring's (it and am_disk_io_init are the only functions the
# view adds or reshapes); the driver's DF1-DF3 sites are counted by function: am_disk_io_load( in ks_storage_load 1, ks_xd_poweron 1,
# ks_disk_swap 1 and nowhere else; am_disk_io_insert( in ks_storage_load 2, ks_xd_poweron 2, ks_swap_boundary 1 and nowhere else;
# ks_xd_poweron( only in ks_storage_load, three times, each after DF0's load (R10 (r): DF0's order unchanged, 6.1's order after it);
# am_disk_io_persist( in ks_persist and ks_xd_persist_unit only; the new [driver] words g_swap_unit and g_xd_ident carry the tag, g_swap_unit
# is written only in ks_disk_swap and g_xd_ident only in ks_storage_load, ks_xd_poweron, ks_disk_swap and ks_swap_boundary; g_df0_drive's
# writers are the default view's (ks_catalogue_boot_drive 1, ks_dm_apply 2, ks_swap_boundary 2); guest.c's one new machine-facing call is
# am_machine_init_with_profile, in guest_run_kickstart; refexport.c's one new load_file( destination is s->xmedium[i][0].bytes.
{
    my $n = 19;
    local $XD_ON = 1;
    my @x;
    my $h = load("include/aminds/am_disk_io.h");
    my ($sb) = ($h->{str} // '') =~ /typedef\s+struct\s+am_disk_io\s*\{(.*?)\}\s*am_disk_io_t\s*;/s;
    my ($rb) = (load_raw_xd("include/aminds/am_disk_io.h") // '') =~ /typedef\s+struct\s+am_disk_io\s*\{(.*?)\}\s*am_disk_io_t\s*;/s;
    if (!defined $sb || !defined $rb) { push @x, "am_disk_io_t not found in the XD view"; }
    else {
        my @mem = grep { /\S/ } split /;/, $sb;
        my $dh; { local $XD_ON = 0; $dh = load("include/aminds/am_disk_io.h"); }
        my ($db) = ($dh->{str} // '') =~ /typedef\s+struct\s+am_disk_io\s*\{(.*?)\}\s*am_disk_io_t\s*;/s;
        my @dm = grep { /\S/ } split /;/, ($db // '');
        push @x, "am_disk_io_t has " . scalar(@mem) . " member declarations in the XD view (want the default view's " . scalar(@dm) . " plus unit)" if @mem != @dm + 1;
        push @x, "am_disk_io_t's `unit` is not tagged [machine] in the XD view" if $rb !~ /\buint8_t\s+unit\s*;\s*\/\*\s*\[machine\]/;
    }
    my $io = load("src/hal/am_disk_io.c");
    my %iof = map { $_->{name} => $_ } funcs($io);
    push @x, "am_disk_io_init_unit is not defined in the XD view" if !$iof{am_disk_io_init_unit};
    push @x, "am_disk_io_init is not exactly a call of am_disk_io_init_unit(io, 0u, ...) in the XD view"
        if !$iof{am_disk_io_init} || $iof{am_disk_io_init}{body} !~ /^\{\s*am_disk_io_init_unit\s*\(\s*io\s*,\s*0u\s*,\s*medium\s*,\s*card\s*,\s*long_stop_us\s*\)\s*;\s*\}$/;
    my $m = load("src/hal/rpi4/main.c");
    my %fn = map { $_->{name} => $_ } funcs($m);
    my $cnt = sub { my ($t, $re) = @_; my $c = () = $t =~ /$re/g; return $c; };
    my $sites = sub {
        my ($re) = @_; my %s;
        for my $f (funcs($m)) { my $c = $cnt->($f->{body}, $re); $s{$f->{name}} = $c if $c; }
        return join(", ", map { "$_ $s{$_}" } sort keys %s);
    };
    my $ld = $sites->(qr/\bam_disk_io_load\s*\(/);
    push @x, "R10 (i) XD: am_disk_io_load( sites are '$ld' (want 'ks_disk_swap 1, ks_storage_load 1, ks_xd_poweron 1')" if $ld ne 'ks_disk_swap 1, ks_storage_load 1, ks_xd_poweron 1';
    my $in = $sites->(qr/\bam_disk_io_insert\s*\(/);
    push @x, "R10 (i) XD: am_disk_io_insert( sites are '$in' (want 'ks_storage_load 2, ks_swap_boundary 1, ks_xd_poweron 2')" if $in ne 'ks_storage_load 2, ks_swap_boundary 1, ks_xd_poweron 2';
    my $po = $sites->(qr/\bks_xd_poweron\s*\(/);
    push @x, "R10 (r) XD: ks_xd_poweron( is called at '$po' (want 'ks_storage_load 3')" if $po ne 'ks_storage_load 3';
    if ($fn{ks_storage_load}) {
        my $b = $fn{ks_storage_load}{body};
        my $l0 = index($b, 'am_disk_io_load(&g_disk_io'); my @p; while ($b =~ /\bks_xd_poweron\s*\(/g) { push @p, $-[0]; }
        push @x, "R10 (r) XD: a ks_xd_poweron( call precedes DF0's am_disk_io_load in ks_storage_load" if $l0 < 0 || grep { $_ < $l0 } @p;
        my $i0 = rindex($b, 'am_disk_io_published_generation(&g_disk_io)');
        push @x, "R10 (r) XD: the last ks_xd_poweron( is not after DF0's `sd: inserted df0` line (its generation read)" if $i0 < 0 || !@p || $p[-1] < $i0;
    }
    my $pe = $sites->(qr/\bam_disk_io_persist\s*\(/);
    push @x, "R10 (g) XD: am_disk_io_persist( sites are '$pe' (want 'ks_persist 1, ks_xd_persist_unit 1')" if $pe ne 'ks_persist 1, ks_xd_persist_unit 1';
    my $raw = load_raw_xd("src/hal/rpi4/main.c") // '';
    for my $w (qw(g_swap_unit g_xd_ident)) {
        push @x, "the word $w is not defined with a [driver] tag in the XD view" if $raw !~ /^static\s+uint(?:8|32)_t\s+$w\b[^;]*;\s*\/\*\s*\[driver\]/m;
    }
    my $wr = sub { my ($w) = @_; my %s; for my $f (funcs($m)) { my $c = () = $f->{body} =~ /\b$w(?:\[[^\]]*\])?\s*=(?!=)/g; $s{$f->{name}} = $c if $c; } return join(", ", sort keys %s); };
    my $su = $wr->('g_swap_unit'); push @x, "g_swap_unit is written in '$su' (want 'ks_disk_swap')" if $su ne 'ks_disk_swap';
    my $xi = $wr->('g_xd_ident'); push @x, "g_xd_ident is written in '$xi' (want 'ks_disk_swap, ks_storage_load, ks_swap_boundary, ks_xd_poweron')" if $xi ne 'ks_disk_swap, ks_storage_load, ks_swap_boundary, ks_xd_poweron';
    my %dw; for my $f (funcs($m)) { my $c = () = $f->{body} =~ /\bg_df0_drive\s*=(?!=)/g; $dw{$f->{name}} = $c if $c; }
    my $dws = join(", ", map { "$_ $dw{$_}" } sort keys %dw);
    push @x, "R10 (q) XD: g_df0_drive's writers are '$dws' (want 'ks_catalogue_boot_drive 1, ks_dm_apply 2, ks_swap_boundary 2')" if $dws ne 'ks_catalogue_boot_drive 1, ks_dm_apply 2, ks_swap_boundary 2';
    my $g = load("src/hal/rpi4/guest.c");
    my %gf = map { $_->{name} => $_ } funcs($g);
    my $gi = join(", ", sort grep { $cnt->($gf{$_}{body}, qr/\bam_machine_init_with_profile\s*\(/) } keys %gf);
    push @x, "guest.c: am_machine_init_with_profile( is called in '$gi' (want 'guest_run_kickstart')" if $gi ne 'guest_run_kickstart';
    my $rx = load_raw_xd("tools/refexport/refexport.c") // '';
    my @lf = $rx =~ /\bload_file\s*\([^,]*,\s*(s->xmedium\[[^\]]*\]\[[^\]]*\]\.bytes)/g;
    push @x, "refexport.c: the XD view's load_file( into s->xmedium[i][0].bytes is not there exactly once" if @lf != 1 || $lf[0] ne 's->xmedium[i][0].bytes';
    if (!@x) {
        emit('PASS', $n, "R0571 (ADR-0092 D5.1, D7, D11): in the AM_EXT_DRIVES view am_disk_io_t is today's members plus `unit` [machine], am_disk_io_init is unit 0 of am_disk_io_init_unit, the driver's load and insert sites are DF0's plus ks_xd_poweron's (after DF0's path), the per-drive persist is ks_xd_persist_unit, g_swap_unit and g_xd_ident are [driver] words with their named writers, g_df0_drive keeps the default view's writers, guest.c's composition and refexport_xd's power-on loads are the two new machine-facing sites");
    } else {
        emit('FAIL', $n, join("; ", @x));
    }
}

# ---------------------------------------------------------------- (20) R0572: the XD view of the menu unit and its driver
# [R0572, ADR-0086 Amendment A3.6, A3.8, RATIFIED by Francesco 2026-11-25; spec 13.1] In the AM_EXT_DRIVES view: the menu unit's new [host] member `tab` (written only
# by dm_open and dm_key, read across the groups only by am_disk_menu_drv_poll); no [driver] member of the unit (view, view_seq, taken, out) is written by a function that
# is not an am_disk_menu_drv_ function; the new [driver] words g_xd_drive and g_xd_idx carry the tag and are written at the places of ADR-0086 A3.7 only
# (ks_xd_poweron, ks_dm_apply_unit, ks_swap_boundary); the light entry is called ONCE in main.c, in ks_dm_fill_units, which ks_menu_step calls once (the closed
# path reads nothing: the call is inside the open branch); ks_field itself makes no call of it.
{
    my $n = 20;
    local $XD_ON = 1;
    my @x;
    my $hraw = load_raw_xd("src/hal/rpi4/am_disk_menu.h") // '';
    push @x, "am_disk_menu_t has no `uint8_t tab; /* [host]` member in the XD view" if $hraw !~ /\buint8_t\s+tab\s*;\s*\/\*\s*\[host\]/;
    my $c = load("src/hal/rpi4/am_disk_menu.c");
    my %cf = map { $_->{name} => $_ } funcs($c);
    my $tw = join(", ", sort grep { ($cf{$_}{body} =~ /\bm->tab\s*=(?!=)/) } keys %cf);
    push @x, "m->tab is written in '$tw' (want 'dm_key, dm_open')" if $tw ne 'dm_key, dm_open';
    my @bad = sort grep { $_ !~ /^am_disk_menu_drv_/ && $cf{$_}{body} =~ /\bm->(?:view|view_seq|taken|out)\s*=(?!=)/ } keys %cf;
    push @x, "a [driver] member of the menu unit is written by " . join(", ", @bad) if @bad;
    push @x, "am_disk_menu_drv_poll does not read m->tab in the XD view" if !$cf{am_disk_menu_drv_poll} || $cf{am_disk_menu_drv_poll}{body} !~ /\bm->tab\b/;
    my $m = load("src/hal/rpi4/main.c");
    my %fn = map { $_->{name} => $_ } funcs($m);
    my $raw = load_raw_xd("src/hal/rpi4/main.c") // '';
    for my $w (qw(g_xd_drive g_xd_idx)) {
        push @x, "the word $w is not defined with a [driver] tag in the XD view" if $raw !~ /^static\s+uint(?:8|16)_t\s+$w\b[^;]*;\s*\/\*\s*\[driver\]/m;
    }
    my $wr = sub { my ($w) = @_; my %s; for my $f (funcs($m)) { my $k = () = $f->{body} =~ /\b$w(?:\[[^\]]*\])?\s*=(?!=)/g; $s{$f->{name}} = $k if $k; } return join(", ", map { "$_ $s{$_}" } sort keys %s); };
    my $dwr = $wr->('g_xd_drive'); push @x, "g_xd_drive is written in '$dwr' (want 'ks_dm_apply_unit 2, ks_swap_boundary 2, ks_xd_poweron 2')" if $dwr ne 'ks_dm_apply_unit 2, ks_swap_boundary 2, ks_xd_poweron 2';
    my $iwr = $wr->('g_xd_idx'); push @x, "g_xd_idx is written in '$iwr' (want 'ks_dm_apply_unit 1, ks_xd_poweron 1')" if $iwr ne 'ks_dm_apply_unit 1, ks_xd_poweron 1';
    my $sites = sub { my ($re) = @_; my %s; for my $f (funcs($m)) { my $k = () = $f->{body} =~ /$re/g; $s{$f->{name}} = $k if $k; } return join(", ", map { "$_ $s{$_}" } sort keys %s); };
    my $ls = $sites->(qr/\bam_machine_drive_light_unit\s*\(/);
    push @x, "am_machine_drive_light_unit( sites are '$ls' (want 'ks_dm_fill_units 1')" if $ls ne 'ks_dm_fill_units 1';
    my $fs = $sites->(qr/\bks_dm_fill_units\s*\(/);
    push @x, "ks_dm_fill_units( sites are '$fs' (want 'ks_menu_step 1')" if $fs ne 'ks_menu_step 1';
    if ($fn{ks_menu_step}) {
        my $b = $fn{ks_menu_step}{body};
        my $o = index($b, 'if (hv.state != AM_DM_CLOSED || g_panel.want)'); my $f = index($b, 'ks_dm_fill_units(');
        my $v = index($b, 'am_disk_menu_drv_view(');
        push @x, "ks_dm_fill_units( is not inside the open branch, before the view is written" if $o < 0 || $f < $o || $v < $f;
    }
    push @x, "ks_field makes a call of the light entry" if $fn{ks_field} && $fn{ks_field}{body} =~ /am_machine_drive_light_unit/;
    if (!@x) {
        emit('PASS', $n, "R0572 (ADR-0086 A3.6, A3.8; ADR-0091 A1.1): in the AM_EXT_DRIVES view the menu unit's `tab` is a [host] member written only by dm_open and dm_key and read across the groups by drv_poll; no [driver] member is written outside the am_disk_menu_drv_ functions; g_xd_drive and g_xd_idx carry the [driver] tag and are written at A3.7's places only; the light entry is called once, in ks_dm_fill_units, called once by ks_menu_step inside the open branch, never by ks_field");
    } else {
        emit('FAIL', $n, join("; ", @x));
    }
}

# ---------------------------------------------------------------- (21) R0578: the TWO-PLAYERS view of the menu unit
# [R0578, ADR-0086 Amendment A7.1, RATIFIED by Francesco 2026-12-03 ("a: ratifico (Recommended)"); specs/usb_two_players.txt revision 4, TP-3.8 (d)] In the AM_CORES_USB_PAD2 view
# (resolved ON for this row only; every other row keeps its pins): row (18)'s R4a member set plus ONE [host] member, sw2_wire; R4b's groups unchanged, with sw2_wire written only
# by the host group's filter (two writes: the class-2 detach's clear and the bit-6 SW's store) and read by dm_open and dm_close (the open's release, the close's replay); no
# [driver] function names it.
{
    my $n = 21;
    local $TP_ON = 1;
    my @x;
    my $h = load("src/hal/rpi4/am_disk_menu.h");
    my $c = load("src/hal/rpi4/am_disk_menu.c");
    my ($body) = defined $h->{raw} ? $h->{raw} =~ /typedef\s+struct\s+am_disk_menu\s*\{(.*?)\}\s*am_disk_menu_t\s*;/s : ();
    if (!defined $body) { push @x, "no struct am_disk_menu / am_disk_menu_t in the two-players view of the header"; }
    else {
        my %tag;
        for my $line (split /\n/, $body) {
            my ($code, $cm) = ($line, '');
            if ($line =~ m{^(.*?)/\*(.*?)\*/\s*$}) { ($code, $cm) = ($1, $2); }
            next unless $code =~ /\S/;
            my @t = $cm =~ /\[(host|driver|pure|wiring)\]/g;
            my $q = $code; $q =~ s/\[[^\]]*\]//g;
            my ($nm) = $q =~ /(\w+)\s*;\s*$/;
            next unless defined $nm;
            push @x, "R4a: $nm has " . scalar(@t) . " tags (want exactly one)" if @t != 1;
            $tag{$nm} = $t[0] // '';
        }
        my @want = ((map { "$_:host" } (@DM_HOST, 'sw2_wire')), (map { "$_:driver" } @DM_DRV));
        my @got = map { "$_:$tag{$_}" } keys %tag;
        push @x, "R4a: the members and tags are [" . join(" ", sort @got) . "], not row (18)'s plus sw2_wire:host [" . join(" ", sort @want) . "]" if join(",", sort @got) ne join(",", sort @want);
    }
    my %cf = map { $_->{name} => $_ } funcs($c);
    my @nog = sort grep { !exists $DM_GROUP{$_} } keys %cf;
    push @x, "R4b: functions in no group in the two-players view: " . join(", ", @nog) if @nog;
    my %w; for my $f (keys %cf) { my $k = () = $cf{$f}{body} =~ /\bm->sw2_wire\s*=(?!=)/g; $w{$f} = $k if $k; }
    my $ws = join(", ", map { "$_ $w{$_}" } sort keys %w);
    push @x, "m->sw2_wire is written in '$ws' (want 'am_disk_menu_filter_pointing 2')" if $ws ne 'am_disk_menu_filter_pointing 2';
    my $rs = join(", ", sort grep { $cf{$_}{body} =~ /\bm->sw2_wire\b/ } keys %cf);
    push @x, "m->sw2_wire is named in '$rs' (want 'am_disk_menu_filter_pointing, dm_close, dm_open')" if $rs ne 'am_disk_menu_filter_pointing, dm_close, dm_open';
    my @drv = sort grep { ($DM_GROUP{$_} // '') eq 'driver' && $cf{$_}{body} =~ /\bsw2_wire\b/ } keys %cf;
    push @x, "a [driver] function names sw2_wire: " . join(", ", @drv) if @drv;
    if (!@x) {
        emit('PASS', $n, "R0578 (ADR-0086 A7.1): in the AM_CORES_USB_PAD2 view the menu unit's members are row (18)'s plus sw2_wire [host]; every function is in row (18)'s groups; sw2_wire is written only by the host group's filter (2 writes) and read by dm_open and dm_close; no [driver] function names it");
    } else {
        emit('FAIL', $n, join("; ", @x));
    }
}

# an informational line (not a check): what G is
print "INFO\t0\tG, the non-const extern objects declared in the headers of include/, src/, tools/: " . join(", ", sort keys %G) . "; macros that expand to them: " . join(", ", sort keys %GMAC) . "\n";
PERL_EOF
) || { echo "  [FAIL] the analysis did not run to completion (perl exit status $?)"; exit 1; }

while IFS=$'\t' read -r st n msg; do
    case "$st" in
        PASS) pass "($n) $msg";;
        FAIL) fail "($n) $msg";;
        INFO) echo "  [INFO] $msg";;
    esac
done <<<"${out}"
# every one of the eighteen checks must have reported (a check that fell silent is a failure)
for n in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21; do   # 18: R0564 (ADR-0086 D3.4), the disk menu unit; 19: R0571 (ADR-0092 D11), the XD view; 20: R0572 (ADR-0086 A3), the XD view of the menu; 21: R0578 (ADR-0086 A7.1), the two-players view of the menu
    if ! printf '%s\n' "${out}" | grep -qE "^(PASS|FAIL)	${n}	"; then
        fail "($n) the check produced no result"
    fi
done

if [ "${FAIL}" -eq 0 ]; then
    pass "the port's two halves, the bridge, the driver, the exporter's host half, Denise and Paula's output, and the disk unit's two halves observe nothing outside their own halves (L1, within the stated limits), and the board reaches the port and the disk unit, and the exporter loads a diskette, only at the listed places"
fi
exit "${FAIL}"
