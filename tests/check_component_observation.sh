#!/usr/bin/env bash
#
# check_component_observation.sh
#
# R0524 (ADR-0068 Amendment A1 D4, ratified 2026-10-04; register R-IC-OBS) -
# A COMPONENT'S HOST HALF OBSERVES NOTHING OUTSIDE ITS OWN HALF: a structural
# check, not a test (Roadmap v2.1 Sec 9B), made so that the rule R0523's
# audit found missing (finding F16) is read from the source on every verify.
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
#   (7) Denise (prior art): am_denise.c - R1, R2, R3, R5, R6, R7, with the two
#       named exceptions F4 and E-PROF
#   (8) Paula's output (prior art): am_paula.c - R1, R2, R3, R6, R7
#   (9) the board's access to the port: every use of kbd_input_port() in
#       src/hal and tools/ - R8, R5, with the named exception E-REFUSED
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
#
# NAMED EXCEPTIONS (R5): F4 - Denise's lazy lookup table g_clx_hits_lut and
# g_clx_hits_ready (R0523 finding F4, owner R0526); E-PROF - Denise's profile
# instrument, the global counter am_engine_prof_quiet_clocks and the macros
# AM_ENGINE_PROF_BEGIN/END, at the listed functions (Manifest Sec 16.3 lists
# "global mutable state" under No Hidden Coupling; register R-IC-OBS-X, owner
# R0526); E-REFUSED - the board's status line reading the host-owned "refused"
# (main.c, owner R0528, register A-0068-AUDIT).
#
# WHAT IT DOES NOT ENFORCE (register R-IC-OBS-X, owner Independent Components,
# trigger each later release's Gate 0): (a) state reached through a call into
# another unit - R1 sees identifiers of the listed prefixes only, R6 objects
# named in headers only; (b) L2, what a driver's schedule hands a component;
# (c) the consumer writing into the record (R0523 F3) and the bus reading its
# consumers back (F5); (d) R3 accepts a file-scope "static const T *p"; (e) R4d
# does not see a libc call on the whole port (memset(port, ...)) from a
# machine-group function; (f) the exporter's script loader, inline in rx_run;
# (g) the board's reads at the LED, the drain and the status line other than
# "refused" (A-0068-AUDIT); (h) the test suites, which are outside every row;
# (i) a second instance of am_input_port_t. The claim is L1 within this list.
#
# COMMENT-BLIND (R0387's rule), and a stripper that produces nothing FAILS the
# check that reads that file, with its number. Source-level: preprocessor lines
# are dropped and both branches of any #if are read. Mutation-tested at R0524's
# Gate 3 (releases/R0524_Input_Host_Halves/tests/host/
# mutate_component_observation.sh, M01-M59 and Q1-Q17, log in logs/).
set -u
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }

echo "=== Checking each component observes nothing outside its own half (R0524, ADR-0068 A1 D4) ==="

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
sub load {
    my ($rel) = @_;
    return $FILE{$rel} if $FILE{$rel};
    my $raw = slurp("$ROOT/$rel");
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
    $FILE{$rel} = \%f;
    return \%f;
}
sub funcs { my ($f) = @_; return grep { $_->{kind} eq 'func' } @{$f->{st}}; }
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
    port_take => 'host', port_closed => 'host', port_refuse => 'host', port_enqueue => 'host',
    bit_get => 'host', bit_set => 'host', bit_clr => 'host',
    am_input_port_boundary => 'machine', port_key => 'machine', port_reset => 'machine', port_pointing => 'machine', port_record => 'machine',
    am_input_port_init => 'wiring',
);
my %GROUP_DRV = (
    sink_event => 'host', sink_reset => 'host', sink_pointing => 'host', kbd_input_poll => 'host',
    observe_key => 'machine', record_sink => 'machine',
    kbd_input_init => 'wiring', kbd_input_bind_pointing => 'wiring', kbd_input_bind_record => 'wiring',
    kbd_input_port => 'wiring', kbd_input_bridge => 'wiring', kbd_input_disk_select => 'wiring',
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
        my $want = join(",", sort qw(g_bridge g_port g_disk_select));
        push @x, "R3: the non-const file-scope objects are [" . join(" ", @objs) . "], want [g_bridge g_disk_select g_port]" if join(",", @objs) ne $want;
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

# ---------------------------------------------------------------- (7) Denise (prior art)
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
        # R3 + R5: the named exception F4
        my %found = map { $_ => 1 } map { @{$_->{names}} } grep { $_->{kind} eq 'obj' && !$_->{const} && !$_->{extern} } @{$f->{st}};
        my @f4 = qw(g_clx_hits_lut g_clx_hits_ready);
        my @unlisted = sort grep { my $o = $_; !grep { $_ eq $o } @f4 } keys %found;
        my @stale = sort grep { !$found{$_} } @f4;
        push @x, "R3: non-const file-scope objects not on the list: " . join(", ", @unlisted) if @unlisted;
        push @x, "R5: exception F4 (owner R0526, R0523 finding F4) is STALE - the listed object(s) " . join(", ", @stale) . " no longer exist; remove the exception" if @stale;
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
        push @x, "R5: exception E-PROF (owner R0526, R-IC-OBS-X) is STALE or changed at " . join(", ", map { "$_ (listed $want{$_}, found " . ($got{$_} // 0) . ")" } @st6) . "; update or remove the exception" if @st6;
        my @ext = extern_obj_decls($f->{code});
        push @x, "R6: declares extern objects itself: " . join(", ", @ext) if @ext;
        my @r7;
        for my $s (@fns) { push @r7, map { "$s->{name}: $_" } r7_bad($s->{body}); }
        push @x, "R7: function-local state: " . join("; ", @r7) if @r7;
        if (!@x) {
            emit('PASS', $n, "am_denise.c (prior art): names no identifier of another process but its own am_denise_* (R1); receivers within [den rec row e out] (R2); the only file-scope state is the named exception F4, the lazy table g_clx_hits_lut/g_clx_hits_ready (R3, R5, owner R0526); the only bare globals are the named exception E-PROF, the profile instrument am_engine_prof_quiet_clocks (1) and AM_ENGINE_PROF_BEGIN/END (4 + 4) at the listed sites (R6, R5, owner R0526); no function-local mutable state (R7)");
        } else {
            emit('FAIL', $n, join("; ", @x));
        }
    }
}

# ---------------------------------------------------------------- (8) Paula's output (prior art)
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
        if (!@x) {
            emit('PASS', $n, "am_paula.c (prior art): names no identifier of another process but its own am_paula_* and the one allowance am_chipset_audio_output_t, the published output-stage record (R1); receivers within [p rec e a b s out] (R2); the file-scope objects are const tables only (R3); no bare global (R6), no function-local mutable state (R7)");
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
            emit('PASS', $n, "every use of kbd_input_port() in src/hal and tools/ is a listed one: the wiring of the two machine-owned callbacks in main.c (on_machine_reset, reset_ctx), the two boundary calls in main.c, and the one named exception E-REFUSED, the status line's read of the host-owned `refused` (owner R0528, A-0068-AUDIT); no alias, no other member, no other file (R8, R5)");
        } else {
            emit('FAIL', $n, join("; ", @bad));
        }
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
# every one of the nine checks must have reported (a check that fell silent is a failure)
for n in 1 2 3 4 5 6 7 8 9; do
    if ! printf '%s\n' "${out}" | grep -qE "^(PASS|FAIL)	${n}	"; then
        fail "($n) the check produced no result"
    fi
done

if [ "${FAIL}" -eq 0 ]; then
    pass "the port's two halves, the bridge, the driver, the exporter's host half, Denise and Paula's output observe nothing outside their own halves (L1, within the stated limits), and the board reaches the port only at the listed places"
fi
exit "${FAIL}"
