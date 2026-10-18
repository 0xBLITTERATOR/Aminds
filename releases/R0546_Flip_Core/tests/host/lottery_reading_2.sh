#!/usr/bin/env bash
#
# lottery_reading_2.sh - R0546 Gate 4 finding B1-HANG, THE LAYOUT LOTTERY's SECOND READER (Francesco, 2026-10-18, verbatim: "ok test con più
# disposizioni"; releases/R0546_Flip_Core/docs/gate4_lottery.md). A Perl program (Math::BigInt and Math::BigRat, core modules) that shares no code with
# lottery_reading.py: its own capture reader, its own banner and status patterns, its own exact arithmetic. It prints the same lines as the first
# reader, byte for byte (the first reader's --selftest compares them on every case); at the sitting both are run side by side on the real captures.
# The rule (declared before any capture, gate4_lottery.md section 6): FIX SHOWN iff U >= 2 stops and X = 0; FIX NOT SHOWN iff X >= 1; INCONCLUSIVE iff
# U = 0, or U = 1 with X = 0; PENDING until all 32 captures are present and valid.
# Usage: bash lottery_reading_2.sh [--dir DIR] | --table        Exit: 0 FIX SHOWN, 3 FIX NOT SHOWN, 4 INCONCLUSIVE, 6 PENDING, 2 usage.
set -u
command -v perl >/dev/null || { echo "perl not found"; exit 2; }
perl -MMath::BigRat -MMath::BigInt -e1 2>/dev/null || { echo "Math::BigRat or Math::BigInt not found"; exit 2; }
exec perl -x "$0" "$@"
exit 2
#!perl
use strict;
use warnings;
use Math::BigInt;
use Math::BigRat;

my $CFG = 'layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk=State of the Art (Spaceballs).adf';
my $NPL = 16;            # placements per arm
my $TREACH = 100;        # a capture whose largest t is at least this REACHED
my @ARM_U = map { sprintf('u%02d', $_) } 0 .. $NPL - 1;
my @ARM_X = map { sprintf('x%02d', $_) } 0 .. $NPL - 1;

sub expected_name { my ($v) = @_; return $v eq 'u00' ? 'r0546-bench-f' : "r0546-lot-$v"; }
sub choose { my ($n, $k) = @_; return Math::BigInt->new(0) if $k < 0 || $k > $n; return Math::BigInt->new($n)->bnok($k); }
sub as_frac { my ($r) = @_; return $r->numerator()->bstr() . '/' . $r->denominator()->bstr(); }
sub as_dec {     # 0.dddddd, half up, integers only
    my ($r) = @_;
    my $num = $r->numerator()->copy(); my $den = $r->denominator()->copy();
    my $q = ($num * 2000000 + $den)->bdiv($den * 2);
    my ($ip, $fp) = ($q->copy()->bdiv(1000000), $q->copy()->bmod(1000000));
    return $ip->bstr() . '.' . sprintf('%06d', $fp->numify());
}
sub rpow { my ($r, $e) = @_; my $p = Math::BigRat->new(1); $p = $p * $r for 1 .. $e; return $p; }

sub read_capture {
    my ($file, $v) = @_;
    my %res = (ok => 0, fat => 0, wrn => 0, stop => 0, ban => 'MISSING', out => '-');
    return \%res unless -e $file;
    open(my $fh, '<:raw', $file) or return \%res;
    local $/; my $data = <$fh>; close($fh);
    $data =~ tr/\x00\r//d;
    my ($nb, $name, $conf, $tmax, $nst) = (0, '', '', -1, 0);
    for my $line (split /\n/, $data, -1) {
        if ($line =~ /=== Aminds IMAGE: (\S+) \[(.*)\] ===/) { $nb++; ($name, $conf) = ($1, $2); }
        if ($line =~ /\[R0449 KS\] t=(\d+)s frame=\d+/) { $nst++; $tmax = $1 if $1 > $tmax; }
        $res{fat}++ if index($line, 'FATAL') >= 0;
        $res{wrn}++ if index($line, 'WARNING') >= 0;
    }
    if ($nb != 1) { $res{ban} = "INVALID($nb banners)"; return \%res; }
    if ($name ne expected_name($v)) { $res{ban} = 'INVALID(name ' . $name . ', want ' . expected_name($v) . ')'; return \%res; }
    if ($conf ne $CFG) { $res{ban} = "INVALID(configuration not F's)"; return \%res; }
    $res{ok} = 1; $res{ban} = "ok($name)";
    if ($nst > 0 && $tmax >= $TREACH) { $res{out} = "REACHED t=$tmax"; }
    elsif ($nst > 0) { $res{out} = "STOPPED after t=$tmax"; $res{stop} = 1; }
    else { $res{out} = 'STOPPED before t=5 (no status line)'; $res{stop} = 1; }
    return \%res;
}

sub arith_lines {
    my ($u, $x) = @_;
    my @l;
    my $ref = rpow(Math::BigRat->new('4/5'), $NPL);
    push @l, "  the plan's reference: p = 1/5; P(no X stop in $NPL placements | the change does nothing) = (4/5)^$NPL = " . as_frac($ref) . ' = ' . as_dec($ref);
    my $pl = rpow(Math::BigRat->new($NPL - $u, $NPL), $NPL);
    push @l, "  plug-in from U: p = $u/$NPL; (1 - p)^$NPL = " . as_frac($pl) . ' = ' . as_dec($pl);
    my $s = $u + $x;
    my $tot = choose(2 * $NPL, $s);
    my $acc = Math::BigInt->new(0);
    for my $j (0 .. $x) { next if $s - $j > $NPL; $acc += choose($NPL, $s - $j) * choose($NPL, $j); }
    my $fi = Math::BigRat->new($acc, $tot);
    push @l, "  Fisher, one-sided, conditional on the $s stop(s) among " . (2 * $NPL) . " placements: P(X stops <= $x | the change does nothing) = " . as_frac($fi) . ' = ' . as_dec($fi);
    return @l;
}

if (@ARGV == 1 && $ARGV[0] eq '--table') {
    print "R0546 layout lottery - the declared arithmetic for X = 0 stops (N = $NPL placements per arm)\n";
    print "U plug-in(1-U/16)^16 Fisher(all U stops in U) verdict\n";
    for my $u (0 .. $NPL) {
        my $pl = rpow(Math::BigRat->new($NPL - $u, $NPL), $NPL);
        my $fi = Math::BigRat->new(choose($NPL, $u), choose(2 * $NPL, $u));
        my $vd = $u >= 2 ? 'FIX_SHOWN' : ($u == 0 ? 'INCONCLUSIVE(U=0)' : 'INCONCLUSIVE(U=1)');
        print "$u " . as_dec($pl) . ' ' . as_dec($fi) . " $vd\n";
    }
    exit 0;
}
my $dir = '/home/francesco/projects/Aminds/logs';
if (@ARGV == 2 && $ARGV[0] eq '--dir') { $dir = $ARGV[1]; }
elsif (@ARGV != 0) { print "usage: lottery_reading_2.sh [--dir DIR] | --table\n"; exit 2; }

my %R;
$R{$_} = read_capture("$dir/r0546_l${_}_sota.log", $_) for (@ARM_U, @ARM_X);
print "R0546 layout lottery reading - captures in $dir (the rule declared before capture: docs/gate4_lottery.md section 6)\n";
print "variant capture banner outcome FATAL WARNING\n";
for my $v (@ARM_U, @ARM_X) {
    my $r = $R{$v};
    print "$v r0546_l${v}_sota.log $r->{ban} $r->{out} FATAL=$r->{fat} WARNING=$r->{wrn}\n";
}
my @okU = grep { $R{$_}{ok} } @ARM_U; my @okX = grep { $R{$_}{ok} } @ARM_X;
my @stU = grep { $R{$_}{stop} } @okU; my @stX = grep { $R{$_}{stop} } @okX;
my ($nu, $nx) = (scalar @stU, scalar @stX);
print 'counts: U valid=' . scalar(@okU) . " stops=$nu (" . (@stU ? join(' ', @stU) : 'none') . '); X valid=' . scalar(@okX) . " stops=$nx (" . (@stX ? join(' ', @stX) : 'none') . ")\n";
my $f = $R{u00};
print 'variant 0 (u00 = F, the known-stopping build): ' . ($f->{ok} ? $f->{out} : "not read ($f->{ban})") . "\n";
print "arithmetic (declared before capture):\n";
print "$_\n" for arith_lines($nu, $nx);
my ($verdict, $rc);
my $nvalid = scalar(@okU) + scalar(@okX);
if ($nvalid < 2 * $NPL) {
    my @bad = grep { !$R{$_}{ok} } (@ARM_U, @ARM_X);
    $verdict = 'PENDING'; $rc = 6;
    print "verdict: PENDING - $nvalid of " . (2 * $NPL) . ' captures valid; missing or invalid: ' . join(' ', @bad) . ($nx >= 1 ? '; already determined: FIX NOT SHOWN (an X stop)' : '') . "\n";
} else {
    if ($nx >= 1) { ($verdict, $rc) = ('FIX NOT SHOWN', 3); }
    elsif ($nu >= 2) { ($verdict, $rc) = ('FIX SHOWN', 0); }
    elsif ($nu == 0) { ($verdict, $rc) = ('INCONCLUSIVE (U = 0)', 4); }
    else { ($verdict, $rc) = ('INCONCLUSIVE (U = 1)', 4); }
    print "verdict: $verdict\n";
    my @m;
    if ($verdict eq 'FIX SHOWN') {
        @m = ("the unfixed kernel stopped in $nu of $NPL placements (" . join(' ', @stU) . "), the candidate in none of $NPL. Read the strength in the arithmetic above: at U = $nu the",
              'plug-in and Fisher figures are the chance that a change doing nothing would look like this. It shows the change hides the stop in every',
              "placement tried; it does not name the defect, and the product fix still needs an ADR-0056 annotation and Francesco's decision.");
    } elsif ($verdict eq 'FIX NOT SHOWN') {
        @m = ("the candidate stopped in $nx placement(s): D9's change does not remove the stop, it moves where it appears (as D4, D9, D10 and D10r",
              'moved it). It is not a fix; the defect is still to be found.');
    } elsif ($verdict eq 'INCONCLUSIVE (U = 0)') {
        @m = ('the unfixed kernel stopped in no placement, variant 0 (F, which stopped in every earlier boot) included: the stop did not reproduce',
              'at this sitting, so the test says nothing about the fix. What changed (card, firmware, power, the kernels copied) is the question.');
    } else {
        @m = ('the stop reproduced in one placement only (' . join(' ', @stU) . ')' . ($f->{stop} ? '' : ', not in variant 0') . '. With p near 1/16, sixteen clean X placements are expected by chance',
              '((15/16)^16 = 0.356): no evidence for or against the fix.');
    }
    print "  $_\n" for @m;
}
(my $vc = $verdict) =~ s/ /_/g;
print "canonical: u=$nu x=$nx valid=$nvalid verdict=$vc\n";
exit $rc;
