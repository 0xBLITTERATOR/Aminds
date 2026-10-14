#!/usr/bin/env bash
#
# default_flip_rule_2.sh - R0543 (ADR-0082 D6, A-Q1 (xvi), RATIFIED by Francesco 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco.";
# specs/cores_default_flip.md 8.6): THE SECOND READER of the sitting's pass rule. A Perl program (Math::BigRat, a core module) that shares no code with
# default_flip_rule.py - not the parsing, not the picocom and cut-tail rules, not the statistics, not the tiers - but the two capture-grammar checkers
# it calls (tests/check_cores_log_grammar.sh and releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh, both unmodified). It implements the same rule
# and must give the same verdict, exit code and outcome tier on every --selftest case (default_flip_rule.py feeds each synthetic set through both) and on
# the real captures. The run sheet's host command runs both side by side; at Gate 4 a blind re-run in a fresh clone repeats it (R0539's form).
#
#   bash default_flip_rule_2.sh benchmark CAP x6 [BENCH_IMAGES.TXT]
#   bash default_flip_rule_2.sh w CAP7 CAP8 WALK1 WALK2 [SHA1 [SHA2]]
#   bash default_flip_rule_2.sh o CAP9 [CAP10]
#   bash default_flip_rule_2.sh --selftest        (runs the first reader's self-test, which requires and cross-checks this one on every case)
# Exit codes as the first reader's. DFR_NO_GRAMMAR=1 skips the two grammar checkers (the self-test's synthetic cases, except the ones that test them).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
if [ "${1:-}" = "--selftest" ]; then exec python3 -I -B "${HERE}/default_flip_rule.py" --selftest; fi
command -v perl >/dev/null || { echo "perl not found"; exit 2; }
perl -MMath::BigRat -e1 2>/dev/null || { echo "Math::BigRat not found"; exit 2; }
export DFR2_HERE="${HERE}"
exec perl -x "$0" "$@"
exit 2
#!perl
use strict;
use warnings;
use Math::BigRat;

my $HERE = $ENV{DFR2_HERE};
my $ROOT = "$HERE/../../../..";
my @G = ("$ROOT/tests/check_cores_log_grammar.sh", "$ROOT/releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh");
my %STOPT = (sota => 180, capricorn => 205, wb13 => 200);
my %DKEY = (sota => 'state of the art', capricorn => 'capricorn one', wb13 => 'wb13');
my @V7 = qw(frame pc dmacon bplcon0 color00 dsk chng gen);
my @V8 = qw(dsk_overflows dsk_underruns fifo_empty_drains tx_stalls uart_rx_overruns wt_failures);
my @RESEARCH = qw(smp-fault-test=on smp-bar=on board-hash=on cores-k=on cores-fw=on line-profile=on);
my $WARM = 30; my $STEP = 1000; my $EFFMIN = 99;
my $grammar_on = $ENV{DFR_NO_GRAMMAR} ? 0 : 1;
sub R { Math::BigRat->new(shift) }

# ----------------------------------------------------------------------------------------------- reading a capture
my @PCH = ("picocom v3.1", "", "", "flowcontrol    : none", "baudrate is    : 115200", "parity is      : none", "databits are   : 8", "stopbits are   : 1",
  "escape is      : C-a", "local echo is  : no", "noinit is      : no", "noreset is     : no", "hangup is      : no", "nolock is      : no",
  "send_cmd is    : sz -vv", "receive_cmd is : rz -vv -E", "imap is        : ", "omap is        : ", "emap is        : crcrlf,delbs,",
  "logfile is     : none", "initstring     : none", "exit_after is  : not set", "exit is        : no", "", "Type [C-a] [C-h] to see available commands", "Terminal ready");
my @PTR = ("Terminating...", "Skipping tty reset...", "Thanks for using picocom");
sub slurp { my $f = shift; open(my $h, '<:raw', $f) or return undef; local $/; my $d = <$h>; close $h; return $d; }
sub read_cap {
    my $path = shift;
    my $raw = slurp($path); $raw = '' unless defined $raw;
    $raw =~ s/\r//g; $raw =~ s/\0//g;
    my @ls = split(/\n/, $raw, -1);
    @ls = ('') unless @ls;
    # picocom's header: its 26 lines, exact text (the port line's device the one variable word)
    if (@ls > 26) {
        my $ok = 1;
        for my $i (0 .. 25) {
            if ($i == 2) { $ok = 0 unless $ls[$i] =~ m{^port is        : /dev/[A-Za-z0-9_./-]+$}; }
            else { $ok = 0 unless $ls[$i] eq $PCH[$i]; }
        }
        splice(@ls, 0, 26) if $ok;
    }
    # picocom's closing block: the line before it, its three lines, and nothing after
    if (@ls >= 5) {
        my $t0 = @ls - 5;
        if ($ls[$t0+1] eq $PTR[0] && $ls[$t0+2] eq $PTR[1] && $ls[$t0+3] eq $PTR[2] && $ls[$t0+4] eq '') {
            splice(@ls, $t0 + 1);
        }
    }
    my $body = join("\n", @ls);
    my $tail = '';
    if ($body ne '' && substr($body, -1) ne "\n") {          # an unterminated final line is the cut of the power-off
        my $k = rindex($body, "\n") + 1;
        $tail = substr($body, $k); $body = substr($body, 0, $k);
    }
    my %c = (path => $path, body => $body, name => undef, toks => [], disk => undef, banners => 0, status => [], g6 => 0, smpl => 0, warn => 0, fatal => 0,
             m3 => 0, m4 => 0, m5 => 0, dups => 0, cores => 0);
    my %seen;
    for my $l (split(/\n/, $body)) {
        if ($l =~ /^=== Aminds IMAGE: (\S+) \[([^\]]*)\]/) {
            $c{banners}++;
            if (!defined $c{name}) {
                $c{name} = $1; my $cfg = $2;
                if ($cfg =~ /(?:^| )disk=(.*)$/) { $c{disk} = $1; $cfg = substr($cfg, 0, $-[0]); }
                $c{toks} = [split(' ', $cfg)];
            }
            next;
        }
        next unless defined $c{name};
        $c{m3} = 1 if index($l, '[BOOT] 3 ') == 0;
        $c{m4} = 1 if index($l, '[BOOT] 4 ') == 0;
        $c{m5} = 1 if index($l, '[BOOT] 5 ') == 0;
        if (index($l, '[SMP] ') == 0) {
            $c{smpl}++;
            $c{g6}++ if $l =~ /^\[SMP\] cores 1-3 arrived 3\/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+\/[0-9]+\/[0-9]+$/;
        }
        $c{warn}++ if index($l, 'WARNING') >= 0;
        $c{fatal}++ if index($l, 'FATAL') >= 0 || index($l, '[FAIL]') >= 0;
        $c{cores} = 1 if index($l, ' cores: kind=') >= 0;
        if ($l =~ /^\[R0449 KS\] t=(\d+)s /) {
            my $t = $1;
            $c{dups}++ if $seen{$t}++;
            push @{$c{status}}, [$t, $l];
        }
    }
    return \%c;
}
sub fld { my ($l, $k) = @_; return $l =~ /(?:^| )\Q$k\E=(\S+)/ ? $1 : undef; }
sub num { my ($l, $k) = @_; my $v = fld($l, $k); return (defined $v && $v =~ /^-?\d+$/) ? $v + 0 : undef; }
sub title_of { my $d = lc(shift // ''); for my $k (qw(sota capricorn wb13)) { return $k if index($d, $DKEY{$k}) >= 0; } return undef; }
sub win {
    my $l = shift; my %w;
    $w{ratio} = num($l, 'ratio');
    $w{fields} = $l =~ /aw: fields=(\d+)/ ? $1 + 0 : undef;
    $w{thr} = $l =~ /throttled=0x([0-9a-fA-F]+)/ ? hex($1) : undef;
    if ($l =~ /pmu: inst=(\d+) cyc=(\d+) brmis=(\d+) brpred=(\d+) l1d=(\d+)/) { $w{pmu} = 1; @w{qw(inst cyc brmis brpred l1d)} = ($1, $2, $3, $4, $5); } else { $w{pmu} = 0; }
    $w{wk} = $l =~ /(?:^| )wk=(\d+)\/(\d+)\/(\d+)(?: |$)/ ? [$1 + 0, $2 + 0, $3 + 0] : undef;
    $w{s33} = index($l . ' ', ' smp=3/3 ') >= 0 ? 1 : 0;
    $w{ms} = num($l, 'max_step_cck');
    return \%w;
}
sub status_ok {
    my $l = shift;
    return 0 unless $l =~ /pmu: inst=\d+ cyc=\d+ brmis=\d+ brpred=\d+ l1d=\d+/ || index($l, ' pmu=void') >= 0;
    return 0 unless $l =~ /aw: fields=\d+/ && $l =~ /throttled=0x[0-9a-fA-F]+/ && $l =~ /(?:^| )wk=\d+\/\d+\/\d+(?: |$)/;
    for my $k (@V7, @V8, qw(ratio max_step_cck max_drain_gap_us lead_min_us late temp_mC)) { return 0 unless defined fld($l, $k); }
    return 1;
}
sub windows { my ($c, $stop) = @_; my %o;
    for my $s (@{$c->{status}}) { my ($t, $l) = @$s; my $w = win($l);
        next unless $t >= $WARM && $t <= $stop;
        next unless defined $w->{ratio} && $w->{pmu} && $w->{fields} && defined $w->{thr} && $w->{thr} == 0;
        $o{$t} = $w; }
    return \%o; }
sub has_tok { my ($c, $t) = @_; return scalar(grep { $_ eq $t } @{$c->{toks}}); }
sub lastt { my $c = shift; my $m; for my $s (@{$c->{status}}) { $m = $s->[0] if !defined $m || $s->[0] > $m; } return $m; }

# ----------------------------------------------------------------------------------------------- validity
sub grammar_msgs {
    my $c = shift; return () unless $grammar_on;
    my $f = "/tmp/dfr2_$$.cap"; open(my $h, '>', $f) or die; print $h $c->{body}; close $h;
    my @m; for my $g (@G) { my $o = `bash $g $f 2>&1`; push @m, "grammar" if $? != 0; }
    unlink $f; return @m;
}
sub v1 { my ($c, $stop, $role, $st, $inv) = @_;
    my $ok = 1;
    my @gm = grammar_msgs($c);
    if (@gm) { push @{ ($role eq 'F' && ($c->{fatal} || $c->{warn})) ? $st : $inv }, "V1 grammar"; $ok = 0; }
    my @bad = grep { !status_ok($_->[1]) } @{$c->{status}};
    if (@bad) { push @$inv, "V1 lost byte"; $ok = 0; }
    if ($c->{dups}) { push @$inv, "V1 dup t"; $ok = 0; }
    my $lt = lastt($c);
    if (!defined $lt || $lt < $stop) {
        if ($role eq 'F' || $c->{banners} == 0 || ($c->{m3} && !$c->{m4})) { push @$st, "V1 incomplete (stop)"; } else { push @$inv, "V1 incomplete S"; }
        $ok = 0;
    }
    return $ok; }
sub wk_bad { my $c = shift; my %by; my @ts;
    for my $s (@{$c->{status}}) { $by{$s->[0]} = win($s->[1])->{wk}; push @ts, $s->[0]; }
    for my $t (@ts) { my $w = $by{$t}; return 1 if !defined $w || $w->[1] != 2 || $w->[2] != 1; }
    my $pairs = 0;
    for my $t (@ts) { next unless exists $by{$t - 5} && $t - 5 >= $WARM; $pairs++; return 1 if $by{$t}[0] - $by{$t-5}[0] < $STEP; }
    return 1 unless $pairs;
    return 0; }
sub v2 { my $c = shift; my $bad = 0;
    $bad++ unless has_tok($c, 'smp=on'); $bad++ unless has_tok($c, 'smp-cores=on');
    for my $t (@{$c->{toks}}) { $bad++ if (grep { $_ eq $t } @RESEARCH) || index($t, 'cores-depth=') == 0; }
    $bad++ if $c->{g6} != 1; $bad++ if $c->{smpl} != $c->{g6}; $bad++ if $c->{cores}; $bad++ if $c->{warn} || $c->{fatal};
    for my $s (@{$c->{status}}) { if (!win($s->[1])->{s33}) { $bad++; last; } }
    $bad++ if wk_bad($c);
    return $bad; }
sub v3 { my $c = shift; my ($inv, $stp) = (0, 0);
    $inv++ if has_tok($c, 'smp-cores=on'); $inv++ if $c->{cores}; $inv++ unless has_tok($c, 'smp=on');
    $stp++ if $c->{g6} != 1; $stp++ if $c->{warn} || $c->{fatal};
    for my $s (@{$c->{status}}) { my $w = win($s->[1])->{wk}; if (!defined $w || $w->[0] != 3 || $w->[1] != 2 || $w->[2] != 1) { $stp++; last; } }
    return ($inv, $stp); }
sub thr_nz { my $c = shift; for my $s (@{$c->{status}}) { my $w = win($s->[1]); return 1 if ($w->{thr} // 0) != 0; } return 0; }

# ----------------------------------------------------------------------------------------------- statistics
sub median { my @x = sort { $a <=> $b } @_; my $n = @x; return undef unless $n; return $n % 2 ? $x[int($n/2)] : ($x[$n/2 - 1] + $x[$n/2]) / 2; }
sub cpf { my ($w, $k) = @_; return R($w->{$k}) / R($w->{fields}); }
sub stats { my ($S, $F, $ts) = @_; my %s;
    $s{dR} = median(map { R($F->{$_}{ratio}) - R($S->{$_}{ratio}) } @$ts);
    $s{eff} = median(map { R($F->{$_}{ratio}) } @$ts);
    my @hc = grep { $F->{$_}{ratio} < 100 } @$ts; $s{nhc} = scalar @hc;
    if (@hc) {
        for my $p (['dC','cyc'], ['dI','inst'], ['dL','l1d']) { my ($n, $k) = @$p; $s{$n} = median(map { 100 * (cpf($F->{$_}, $k) / cpf($S->{$_}, $k) - 1) } @hc); }
        $s{dcyc} = median(map { cpf($F->{$_}, 'cyc') - cpf($S->{$_}, 'cyc') } @hc);
        $s{dm} = median(map { cpf($F->{$_}, 'brmis') - cpf($S->{$_}, 'brmis') } @hc);
        $s{tau} = R(5) / R(1000) * median(map { cpf($S->{$_}, 'cyc') } @hc);
    }
    return \%s; }
sub absr { my $x = shift; return $x < 0 ? -$x : $x; }
sub utier { my $s = shift;
    my $adv = ($s->{dR} < -1) || ($s->{nhc} > 0 && $s->{dC} > 2);
    my $cov = 0;
    if ($s->{nhc} > 0) {
        my ($dm, $dc, $tau) = @$s{qw(dm dcyc tau)};
        my $band = $dm >= 0 ? (10 * $dm - $tau <= $dc && $dc <= 20 * $dm + $tau) : (20 * $dm - $tau <= $dc && $dc <= 10 * $dm + $tau);
        $cov = (absr($s->{dI}) <= R(1)/R(2) && absr($s->{dL}) <= 1 && $band) ? 1 : 0;
    }
    return 3 if $adv && !$cov;
    return 2 if $adv || $s->{eff} < $EFFMIN;
    return 1; }
sub runs { my @h = @_; my (@r, @cur);
    for my $t (@h) { if (@cur && $t - $cur[-1] != 5) { push @r, [@cur]; @cur = (); } push @cur, $t; }
    push @r, [@cur] if @cur; return @r; }
sub blocks { my @h = @_; my @o;
    for my $r (runs(@h)) { my $n = @$r; next if $n < 3; if ($n <= 5) { push @o, $r; } else { for my $i (0 .. $n - 5) { push @o, [@{$r}[$i .. $i + 4]]; } } }
    return @o; }
sub judge { my ($S, $F) = @_;
    my @common = sort { $a <=> $b } grep { exists $F->{$_} } keys %$S;
    my @H = grep { $S->{$_}{ratio} < 100 } @common;
    my %r = (n => scalar(@H), tier => 0, und => (@H < 5 ? 1 : 0));
    return \%r unless @H;
    my @units = ([@H], blocks(@H));
    my $worst = 0;
    for my $u (@units) { my $t = utier(stats($S, $F, $u)); $worst = $t if $t > $worst; }
    $r{tier} = $worst; return \%r; }

# ----------------------------------------------------------------------------------------------- the modes
sub bench {
    my @paths = @_; my (@st, @inv); my @caps = map { read_cap($_) } @paths;
    for my $c (@caps) {
        if (!defined $c->{name}) { push @st, "empty"; next; }
        $c->{role} = $c->{name} eq 'r0543-bench-s' ? 'S' : $c->{name} eq 'r0543-bench-f' ? 'F' : undef;
        push @inv, "name" unless $c->{name} eq 'r0543-bench-s' || $c->{name} eq 'r0543-bench-f';
        push @inv, "banners" if $c->{banners} != 1;
        $c->{title} = title_of($c->{disk});
        push @inv, "disk" unless defined $c->{title};
    }
    my %by;
    for my $c (@caps) { push @{$by{$c->{title}}{$c->{role}}}, $c if $c->{role} && $c->{title}; }
    for my $t (qw(sota capricorn wb13)) { for my $r (qw(S F)) { push @inv, "count" if scalar(@{ $by{$t}{$r} // [] }) != 1; } }
    for my $c (@caps) { next unless $c->{role} && $c->{title}; v1($c, $STOPT{$c->{title}}, $c->{role}, \@st, \@inv); }
    for my $c (@caps) { if (($c->{role} // '') eq 'F') { push @st, "V2" if v2($c); } }
    for my $c (@caps) { if (($c->{role} // '') eq 'S') { my ($i, $s) = v3($c); push @inv, "V3" if $i; push @st, "V3" if $s; } }
    for my $c (@caps) { push @inv, "V4" if thr_nz($c); }
    my $v8 = 0;
    for my $t (qw(sota capricorn wb13)) {
        my ($S, $F) = ($by{$t}{S}, $by{$t}{F});
        next unless $S && $F && @$S == 1 && @$F == 1;
        push @inv, "V6" if ($S->[0]{disk} // '') ne ($F->[0]{disk} // '');
        my %sl = map { $_->[0] => $_->[1] } @{$S->[0]{status}}; my %fl = map { $_->[0] => $_->[1] } @{$F->[0]{status}};
        for my $tt (sort { $a <=> $b } grep { exists $fl{$_} } keys %sl) {
            next if $tt > $STOPT{$t};
            for my $k (@V7) { my ($a, $b) = (fld($sl{$tt}, $k), fld($fl{$tt}, $k)); push @st, "V7" if (defined $a ? $a : "\0") ne (defined $b ? $b : "\0"); }
            for my $k (@V8) { my ($a, $b) = (num($sl{$tt}, $k), num($fl{$tt}, $k)); $v8 = 1 if defined $a && defined $b && $b > $a; }
        }
    }
    if (@st) { print "VERDICT: STOP\n"; return 20; }
    if (@inv) { print "VERDICT: INVALID\n"; return 21; }
    my ($worst, $und) = (0, 0);
    for my $t (qw(sota capricorn wb13)) {
        my $S = windows($by{$t}{S}[0], $STOPT{$t}); my $F = windows($by{$t}{F}[0], $STOPT{$t});
        my $j = judge($S, $F); $und = 1 if $j->{und}; $worst = $j->{tier} if $j->{tier} > $worst;
    }
    if ($und) { print "VERDICT: UNDETERMINED\n"; return 12; }
    $worst = 2 if $v8 && $worst == 1;
    print "OUTCOME = the worst tier of the three titles = tier $worst\n";
    if ($worst == 1) { print "VERDICT: TIER 1\n"; return 0; }
    if ($worst == 2) { print "VERDICT: TIER 2\n"; return 10; }
    print "VERDICT: TIER 3\n"; return 11;
}
sub fcommon { my ($c, $stop, $st, $inv) = @_;
    push @$inv, "name" if defined $c->{name} && $c->{name} ne 'r0543-bench-f';
    push @$inv, "banners" if defined $c->{name} && $c->{banners} != 1;
    if (!defined $c->{name}) { push @$st, "empty"; return; }
    push @$inv, "banner" unless has_tok($c, 'smp=on') && has_tok($c, 'smp-cores=on');
    v1($c, $stop, 'F', $st, $inv);
    push @$st, "V2" if v2($c);
    push @$inv, "V4" if thr_nz($c); }
sub wmode { my @a = @_; return 2 if @a < 4;
    my ($c7, $c8) = (read_cap($a[0]), read_cap($a[1])); my (@st, @inv, @fail);
    fcommon($c7, 255, \@st, \@inv); fcommon($c8, 60, \@st, \@inv);
    for my $c ($c7, $c8) { push @inv, "disk" if defined $c->{name} && ($c->{disk} // '') ne 'wbtest.adf'; }
    if (@{$c7->{status}}) { my $l = $c7->{status}[-1][1];
        for my $p (['gen',26],['wt_commits',26],['wt_sectors',26],['wt_failures',0],['wt_long_stops',0]) { my $v = num($l, $p->[0]); push @fail, $p->[0] if !defined $v || $v != $p->[1]; } }
    else { push @fail, "no status"; }
    for my $s (@{$c8->{status}}) { my ($g, $w) = (num($s->[1], 'gen'), num($s->[1], 'wt_commits')); if (!defined $g || $g != 0 || !defined $w || $w != 0) { push @fail, "boot8"; last; } }
    for my $f (@a[2, 3]) { my $t = slurp($f) // ''; push @fail, "walk" unless $t =~ /dirs=33 errors=0 unref=0 bmx=0/; }
    return 1 if @st || @fail; return 21 if @inv; return 0; }
sub omode { my @a = @_; my (@st, @inv);
    for my $p (@a) { fcommon(read_cap($p), 60, \@st, \@inv); }
    return (@st || @inv) ? 1 : 0; }

my $mode = shift @ARGV // '';
my $rc;
if ($mode eq 'benchmark' && (@ARGV == 6 || @ARGV == 7)) { $rc = bench(@ARGV[0 .. 5]); }
elsif ($mode eq 'w' && @ARGV >= 4 && @ARGV <= 6) { $rc = wmode(@ARGV); }
elsif ($mode eq 'o' && (@ARGV == 1 || @ARGV == 2)) { $rc = omode(@ARGV); }
else { print "usage: default_flip_rule_2.sh benchmark CAP x6 | w CAP7 CAP8 WALK1 WALK2 [SHA1 [SHA2]] | o CAP9 [CAP10] | --selftest\n"; $rc = 2; }
exit $rc;
