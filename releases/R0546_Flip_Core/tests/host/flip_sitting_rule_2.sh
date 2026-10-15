#!/usr/bin/env bash
#
# flip_sitting_rule_2.sh - R0546 (ADR-0084 D12.5, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"; specs/flip_core.md
# 11.3): THE SECOND READER of the sitting (b) rule. A Perl program (Math::BigRat, a core module) that shares no code with flip_sitting_rule.py: not the
# capture reading, not the F-rules, not the rows. Its tier arithmetic and its capture reader are R0543's SECOND reader's (default_flip_rule_2.sh, Perl),
# carried here verbatim in their logic (marked below), never the Python's; the H boots are read by R0544's second reader (board_oracle_rule_2.sh, Perl).
# It prints ONE line, `canonical: row=.. outcome=.. exit=.. tier=.. undetermined=.. instrument=.. hage_und=.. hard=.. invalid=.. oracle=..`, which the first
# reader's --selftest compares with its own on every case; at the sitting both readers are run side by side on the real captures.
# Usage: bash flip_sitting_rule_2.sh [--no-grammar] [--statement F] [--oracle C1 M1 G1 C2 M2 G2 --h-id ID] [--g CAP] [--repeated ROLE:TITLE]... CAP x6
# Exit codes as the first reader's (0 PASS, 5 PASS Q5 reopened, 3 STOP, 4 PARTIAL, 6 NOT READ, 7 NOT A PASS, 1 INVALID, 2 usage).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
command -v perl >/dev/null || { echo "perl not found"; exit 2; }
perl -MMath::BigRat -e1 2>/dev/null || { echo "Math::BigRat not found"; exit 2; }
export FSR2_HERE="${HERE}"
exec perl -x "$0" "$@"
exit 2
#!perl
use strict;
use warnings;
use Math::BigRat;

my $HERE = $ENV{FSR2_HERE};
my $ROOT = "$HERE/../../../..";
my @G_OLD = ("$ROOT/tests/check_cores_log_grammar.sh", "$ROOT/releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh");
my $G_FLIP = "$ROOT/tests/check_flip_log_grammar.sh";
my $BO2 = "$ROOT/releases/R0544_Cores_Acceptance/tests/host/board_oracle_rule_2.sh";
my %TSTOP = (sota => 180, capricorn => 205, wb13 => 200);       # the tier windows' stop and the S captures' stop
my %FSTOP = (sota => 260, capricorn => 205, wb13 => 200);       # the F captures' stop (D12.2)
my %DKEY = (sota => 'state of the art', capricorn => 'capricorn one', wb13 => 'wb13');
my @V7 = qw(frame pc dmacon bplcon0 color00 dsk chng gen);
my @V8 = qw(dsk_overflows dsk_underruns fifo_empty_drains tx_stalls uart_rx_overruns wt_failures);
my @RESEARCH = qw(smp-fault-test=on smp-bar=on board-hash=on cores-k=on cores-fw=on line-profile=on flip-cal=on);
my @FK = qw(fl fp cdrop fdrop frep fskip fmis fsync fancbad fstall late early mix hage_ms);
my @TEAR = qw(gone less as-before worse);
my @KEYS = qw(sota_tearing capricorn_tearing wb13_tearing picture_sound_usual_apart_from_tearing stutter_or_flashing_seen lag_noticed firmware_same);
my %EXIT = ('PASS' => 0, 'PASS_Q5_REOPENED' => 5, 'STOP' => 3, 'PARTIAL' => 4, 'NOT_READ' => 6, 'NOT_A_PASS' => 7, 'INVALID' => 1);
my $WARM = 30; my $STEP = 1000; my $EFFMIN = 99;
sub R { Math::BigRat->new(shift) }
sub usage { print "usage error: $_[0]\n"; exit 2; }

my ($grammar_on, $stp, $hid, $gcap, @orc, @rep, @caps) = (1, undef, undef, undef);
while (@ARGV) {
    my $a = shift @ARGV;
    if ($a eq '--no-grammar') { $grammar_on = 0 }
    elsif ($a eq '--statement') { $stp = shift @ARGV }
    elsif ($a eq '--h-id') { $hid = shift @ARGV }
    elsif ($a eq '--g') { $gcap = shift @ARGV }
    elsif ($a eq '--repeated') { push @rep, shift @ARGV }
    elsif ($a eq '--oracle') { @orc = splice(@ARGV, 0, 6); usage("--oracle takes six files") unless @orc == 6 }
    elsif ($a =~ /^--(commit|images|firmware-note)$/) { shift @ARGV }
    elsif ($a eq '--speedup') { }
    else { push @caps, $a }
}
usage("six benchmark captures are required") unless @caps == 6 && !grep { !-f $_ } @caps;
usage("--oracle needs --h-id") if @orc && !defined $hid;

# ----------------------------------------------------------------------------------------------- the statement
my $st;
if (defined $stp) {
    open(my $h, '<', $stp) or usage("cannot read $stp"); my %d;
    while (my $l = <$h>) { $l =~ s/\r?\n$//; next if $l !~ /\S/ || $l =~ /^\s*#/; usage("statement line") unless $l =~ /^\s*([a-z_0-9]+)\s*:\s*(.*?)\s*$/; $d{$1} = $2; }
    close $h;
    for my $k (@KEYS) { usage("statement key $k missing") unless exists $d{$k}; }
    for my $k (qw(sota_tearing capricorn_tearing wb13_tearing), (exists $d{g_sota_tearing} ? ('g_sota_tearing') : ())) { usage("$k") unless grep { $_ eq $d{$k} } @TEAR; }
    for my $k (@KEYS[3 .. 6]) { usage("$k") unless $d{$k} eq 'yes' || $d{$k} eq 'no'; }
    $st = \%d;
}
sub tidx { my $w = shift; for my $i (0 .. $#TEAR) { return $i if $TEAR[$i] eq $w; } return -1; }
my $worst;
if ($st) { my $wi = 0; for my $k (qw(sota_tearing capricorn_tearing wb13_tearing)) { my $i = tidx($st->{$k}); $wi = $i if $i > $wi; } $worst = $TEAR[$wi]; }

# ----------------------------------------------------------------------------------------------- reading a capture (R0543's second reader's reader)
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
    my @ls = split(/\n/, $raw, -1); @ls = ('') unless @ls;
    if (@ls > 26) { my $ok = 1; for my $i (0 .. 25) { if ($i == 2) { $ok = 0 unless $ls[$i] =~ m{^port is        : /dev/[A-Za-z0-9_./-]+$}; } else { $ok = 0 unless $ls[$i] eq $PCH[$i]; } } splice(@ls, 0, 26) if $ok; }
    if (@ls >= 5) { my $t0 = @ls - 5; if ($ls[$t0+1] eq $PTR[0] && $ls[$t0+2] eq $PTR[1] && $ls[$t0+3] eq $PTR[2] && $ls[$t0+4] eq '') { splice(@ls, $t0 + 1); } }
    my $body = join("\n", @ls);
    if ($body ne '' && substr($body, -1) ne "\n") { my $k = rindex($body, "\n") + 1; $body = substr($body, 0, $k); }
    my %c = (path => $path, body => $body, name => undef, toks => [], disk => undef, banners => 0, status => [], g6 => 0, smpl => 0, warn => 0, fatal => 0,
             m3 => 0, m4 => 0, dups => 0, cores => 0, started => 0);
    my %seen;
    for my $l (split(/\n/, $body)) {
        if ($l =~ /^=== Aminds IMAGE: (\S+) \[([^\]]*)\]/) {
            $c{banners}++;
            if (!defined $c{name}) { $c{name} = $1; my $cfg = $2; if ($cfg =~ /(?:^| )disk=(.*)$/) { $c{disk} = $1; $cfg = substr($cfg, 0, $-[0]); } $c{toks} = [split(' ', $cfg)]; }
            next;
        }
        next unless defined $c{name};
        $c{m3} = 1 if index($l, '[BOOT] 3 ') == 0;
        $c{m4} = 1 if index($l, '[BOOT] 4 ') == 0;
        if (index($l, '[SMP] ') == 0) { $c{smpl}++; $c{g6}++ if $l =~ /^\[SMP\] cores 1-3 arrived 3\/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+\/[0-9]+\/[0-9]+$/; }
        $c{warn}++ if index($l, 'WARNING') >= 0;
        $c{fatal}++ if index($l, 'FATAL') >= 0 || index($l, '[FAIL]') >= 0;
        $c{cores} = 1 if index($l, ' cores: kind=') >= 0;
        $c{started} = 1 if index($l, '[R0546] flip core: started (') == 0;
        if ($l =~ /^\[R0449 KS\] t=(\d+)s /) { my $t = $1; $c{dups}++ if $seen{$t}++; push @{$c{status}}, [$t, $l]; }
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
sub run_grammar { my ($c, @g) = @_; return 0 unless $grammar_on;
    my $f = "/tmp/fsr2_$$.cap"; open(my $h, '>', $f) or die; print $h $c->{body}; close $h;
    my $bad = 0; for my $g (@g) { my $o = `bash '$g' '$f' 2>&1`; $bad = 1 if $? != 0; } unlink $f; return $bad; }

# ----------------------------------------------------------------------------------------------- the tier (R0543's second reader's arithmetic)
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
    my $worst = 0;
    for my $u ([@H], blocks(@H)) { my $t = utier(stats($S, $F, $u)); $worst = $t if $t > $worst; }
    $r{tier} = $worst; return \%r; }

# ----------------------------------------------------------------------------------------------- the F-rules (this reader's own)
sub block_of { my $l = shift;
    return 'refused' if index($l, ' flip: refused') >= 0;
    return 'torn' if index($l, ' flip: torn') >= 0;
    return undef unless $l =~ / flip: on (.*?)(?: aw: |$)/;
    my $b = $1; my %v; for my $k (@FK) { $v{$k} = $1 + 0 if $b =~ /(?:^| )\Q$k\E=(\d+)(?: |$)/; } return \%v; }
my (@hard, @ins, @hage, %inv);
sub inval { my ($k) = @_; $inv{$k} = 1; }
sub frules { my $c = shift;
    my @rows = map { [$_->[0], block_of($_->[1])] } @{$c->{status}};
    push @ins, 'refused' if grep { defined $_->[1] && !ref($_->[1]) && $_->[1] eq 'refused' } @rows;
    push @ins, 'torn' if grep { defined $_->[1] && !ref($_->[1]) && $_->[1] eq 'torn' && $_->[0] >= $WARM } @rows;
    my %g; for my $r (@rows) { next unless ref($r->[1]); my $ok = 1; for my $k (@FK) { $ok = 0 unless exists $r->[1]{$k}; } $g{$r->[0]} = $r->[1] if $ok; }
    my @ts = sort { $a <=> $b } keys %g;
    push @hard, 'fmis' if grep { $g{$_}{fmis} > 0 } @ts;
    push @ins, 'fstall' if grep { $_ >= $WARM && $g{$_}{fstall} != 0 } @ts;
    for my $t (@ts) { next unless $t - 5 >= $WARM && exists $g{$t - 5};
        push @ins, 'fl' if $g{$t}{fl} - $g{$t - 5}{fl} < 1;
        push @ins, 'late' if $g{$t}{late} != $g{$t - 5}{late} || $g{$t}{early} != $g{$t - 5}{early}; }
    push @ins, 'fsync' unless grep { $_ <= 60 && $g{$_}{fsync} >= 1 } @ts;
    push @ins, 'mix' if grep { $g{$_}{mix} != 0 } @ts;
    push @hage, 'hage' if grep { $_ >= $WARM && $g{$_}{hage_ms} > 2000 } @ts;
}
sub v2f { my $c = shift; my $bad = 0;
    for my $t (qw(smp=on smp-cores=on flip-core=on flip-cut=on)) { $bad++ unless has_tok($c, $t); }
    for my $t (@{$c->{toks}}) { $bad++ if (grep { $_ eq $t } @RESEARCH) || index($t, 'cores-depth=') == 0; }
    $bad++ if $c->{g6} != 1; $bad++ if $c->{smpl} != $c->{g6}; $bad++ if $c->{cores}; $bad++ unless $c->{started};
    for my $s (@{$c->{status}}) { if (!win($s->[1])->{s33}) { $bad++; last; } }
    my (%by, %rest, @ts); my $none = 0;
    for my $s (@{$c->{status}}) { my $w = win($s->[1])->{wk}; if (!defined $w) { $none = 1; next; } $by{$s->[0]} = $w; $rest{"$w->[1]/$w->[2]"} = 1; push @ts, $s->[0]; }
    return $bad + 1 if $none;
    $bad++ if keys(%rest) > 1;
    my $pairs = 0; for my $t (@ts) { next unless exists $by{$t - 5} && $t - 5 >= $WARM; $pairs++; if ($by{$t}[0] - $by{$t - 5}[0] < $STEP) { $bad++; last; } }
    $bad++ unless $pairs;
    return $bad; }

# ----------------------------------------------------------------------------------------------- the evaluation
my (%byt);
for my $p (@caps) {
    my $c = read_cap($p);
    if (!defined $c->{name}) { push @hard, 'empty'; next; }
    my $ti = title_of($c->{disk});
    my $ro = $c->{name} eq 'r0546-bench-s' ? 'S' : $c->{name} eq 'r0546-bench-f' ? 'F' : undef;
    my $key = ($ro // '?') . ':' . ($ti // '?');
    inval($key) unless defined $ro; inval($key) unless defined $ti; inval($key) if $c->{banners} != 1;
    $c->{role} = $ro; $c->{title} = $ti;
    push @{$byt{$ti}{$ro}}, $c if defined $ro && defined $ti;
}
for my $t (qw(sota capricorn wb13)) { for my $r (qw(F S)) { my $n = scalar @{ $byt{$t}{$r} // [] }; inval("$r:$t") if $n != 1; } }
for my $t (keys %byt) { for my $r (keys %{$byt{$t}}) { for my $c (@{$byt{$t}{$r}}) {
    my $key = "$r:$t"; my $stop = $r eq 'F' ? $FSTOP{$t} : $TSTOP{$t};
    # V1 (R0543's reading)
    if (run_grammar($c, @G_OLD)) { if ($r eq 'F' && ($c->{fatal} || $c->{warn})) { push @hard, 'grammar' } else { inval($key) } }
    inval($key) if grep { !status_ok($_->[1]) } @{$c->{status}};
    inval($key) if $c->{dups};
    my $lt = lastt($c);
    if (!defined $lt || $lt < $stop) { if ($r eq 'F' || $c->{banners} == 0 || ($c->{m3} && !$c->{m4})) { push @hard, 'incomplete' } else { inval($key) } }
    if ($r eq 'F') {
        if (run_grammar($c, $G_FLIP)) { if ($c->{fatal} || $c->{warn}) { push @hard, 'flipgrammar' } else { inval($key) } }
        push @hard, 'v2f' if v2f($c);
        push @hard, 'warn' if $c->{warn} || $c->{fatal};
        push @hard, 'thrF' if grep { (win($_->[1])->{thr} // 0) != 0 } @{$c->{status}};
        frules($c);
    } else {
        inval($key) if has_tok($c, 'smp-cores=on') || $c->{cores} || !has_tok($c, 'smp=on');
        push @hard, 'v3' if $c->{g6} != 1 || $c->{warn} || $c->{fatal};
        for my $s (@{$c->{status}}) { my $w = win($s->[1])->{wk}; if (!defined $w || $w->[0] != 3 || $w->[1] != 2 || $w->[2] != 1) { push @hard, 'v3wk'; last; } }
        inval($key) if grep { (win($_->[1])->{thr} // 0) != 0 } @{$c->{status}};
    }
} } }
my $v8 = 0;
for my $t (keys %byt) {
    next unless @{ $byt{$t}{S} // [] } == 1 && @{ $byt{$t}{F} // [] } == 1;
    my ($S, $F) = ($byt{$t}{S}[0], $byt{$t}{F}[0]);
    inval("F:$t") if ($S->{disk} // '') ne ($F->{disk} // '');
    my %sl = map { $_->[0] => $_->[1] } @{$S->{status}}; my %fl = map { $_->[0] => $_->[1] } @{$F->{status}};
    for my $tt (sort { $a <=> $b } grep { exists $fl{$_} } keys %sl) {
        next if $tt > $TSTOP{$t};
        for my $k (@V7) { my ($a, $b) = (fld($sl{$tt}, $k), fld($fl{$tt}, $k)); if ((defined $a ? $a : "\0") ne (defined $b ? $b : "\0")) { push @hard, 'v7'; last; } }
        for my $k (@V8) { my ($a, $b) = (num($sl{$tt}, $k), num($fl{$tt}, $k)); $v8 = 1 if defined $a && defined $b && $b > $a; }
    }
}
my $oracle = 'none';
if (@orc) {
    my $o = `bash '$BO2' --id '$hid' --image-name r0544-bench-h '$orc[0]' '$orc[1]' '$orc[2]' '$orc[3]' '$orc[4]' '$orc[5]'`;
    my ($c1, $c2, $v) = $o =~ /^canonical: 1=(\w+) 2=(\w+) (\w+)$/m;
    usage("the H second reader printed no canonical line") unless defined $v;
    $oracle = $v;
    for my $p ([1, $c1, 'capricorn'], [2, $c2, 'wb13']) {
        push @hard, 'oracle' if $p->[1] eq 'STOP';
        push @ins, 'oracle' if $p->[1] eq 'FAIL';
        inval("H:$p->[2]") if $p->[1] eq 'DAMAGED';
    }
}
inval('H:capricorn'), inval('H:wb13') unless @orc;
for my $k (keys %inv) { push @hard, 'repeat' if grep { $_ eq $k } @rep; }
my ($tier, $und) = ('-', 0);
if (!@hard && !%inv) {
    my $w = 0;
    for my $t (qw(sota capricorn wb13)) { my $j = judge(windows($byt{$t}{S}[0], $TSTOP{$t}), windows($byt{$t}{F}[0], $TSTOP{$t})); $und = 1 if $j->{und}; $w = $j->{tier} if $j->{tier} > $w; }
    $w = 2 if $v8 && $w == 1;
    $tier = $w;
    push @hard, 'tier3' if $w == 3;
}
my ($row, $outcome);
if (!@hard && %inv) { ($row, $outcome) = ('-', 'INVALID'); }
else {
    if (@hard) { ($row, $outcome) = (1, 'STOP') }
    elsif ($st && $st->{firmware_same} eq 'no') { ($row, $outcome) = (2, 'NOT_READ') }
    elsif (!$st) { ($row, $outcome) = (3, 'NOT_A_PASS') }
    elsif ($worst eq 'as-before' || $worst eq 'worse') { ($row, $outcome) = (4, 'STOP') }
    elsif ($st->{picture_sound_usual_apart_from_tearing} eq 'no') { ($row, $outcome) = (5, 'STOP') }
    elsif (@ins && $worst ne 'gone') { ($row, $outcome) = (6, 'STOP') }
    elsif ($worst eq 'less') { ($row, $outcome) = (7, 'PARTIAL') }
    elsif (($tier ne '-' && $tier == 2) || $und || @hage || (@ins && $worst eq 'gone')) { ($row, $outcome) = (8, 'PARTIAL') }
    elsif ($st->{stutter_or_flashing_seen} eq 'yes') { ($row, $outcome) = (9, 'PARTIAL') }
    else { ($row, $outcome) = (10, $st->{lag_noticed} eq 'yes' ? 'PASS_Q5_REOPENED' : 'PASS') }
}
printf "canonical: row=%s outcome=%s exit=%d tier=%s undetermined=%d instrument=%d hage_und=%d hard=%d invalid=%d oracle=%s\n",
    $row, $outcome, $EXIT{$outcome}, $tier, $und, (@ins ? 1 : 0), (@hage ? 1 : 0), (@hard ? 1 : 0), ((%inv && !@hard) ? 1 : 0), $oracle;
exit $EXIT{$outcome};
