#!/usr/bin/env bash
#
# R0544 (ADR-0083 D1, A5: the second readers included) - THE SECOND READER of speedup_reading.py. Perl, Math::BigRat; it SHARES NO CODE with the first reader
# (it imports nothing of R0540's or R0543's scripts and has its own parser, windows, classes and arithmetic). It does not check validity (the first reader does, with the
# frozen grammar checkers); it prints the figures of the reading in one canonical form, which the first reader's --selftest compares line by line:
#   T <title> common=.. rexact=.. cexact=.. both=.. floor=..
#   ROWS <title> <t>:<q|f>:<value>...         (q = both exact, the quotient C/R; f = R exact, C paced, the floor)
#   HEAVY capricorn mR=.. mC=.. floor=.. median=..   |   HEAVY capricorn none
#   CTL <title> n=.. med=.. min=.. max=.. holds=0|1      (not with --control-not-rerun)
#   READING AMBIGUOUS | UNAMBIGUOUS | CONTROL-NOT-RERUN
# Usage: bash speedup_reading_2.sh [--c-name NAME] [--s-name NAME] [--control-not-rerun] CAPTURE...
# Roles come from the banner name: r0540-bench-r = R, r0540-bench-f = P, --s-name (default r0543-bench-s) = S, --c-name (default r0543-bench-f) = C; the title from disk=.
exec perl -e '
use strict; use warnings; use Math::BigRat;
my ($cn, $sn, $ctl) = ("r0543-bench-f", "r0543-bench-s", 1); my @files;
while (@ARGV) { my $a = shift @ARGV;
  if ($a eq "--c-name") { $cn = shift @ARGV } elsif ($a eq "--s-name") { $sn = shift @ARGV } elsif ($a eq "--control-not-rerun") { $ctl = 0 } else { push @files, $a } }
my %role = ("r0540-bench-r" => "R", "r0540-bench-f" => "P"); $role{$sn} = "S"; $role{$cn} = "C";
my %stop = (sota => 180, capricorn => 205, wb13 => 200); my @titles = qw(sota capricorn wb13);
my %w;
for my $f (@files) {
  open(my $h, "<", $f) or die "$f: $!"; my ($r, $t, $got);
  while (my $l = <$h>) {
    $l =~ s/\r$//;
    if (!$got && $l =~ /^=== Aminds IMAGE: (\S+) \[([^\]]*)\]/) {
      $got = 1; my ($nm, $cfg) = ($1, $2); $r = $role{$nm}; my ($d) = $cfg =~ /(?:^| )disk=(.*)$/; $d = "" unless defined $d;
      $t = $d =~ /State of the Art/ ? "sota" : $d =~ /Capricorn One/ ? "capricorn" : $d =~ /Wb13_1/ ? "wb13" : undef; next; }
    next unless defined $r && defined $t;
    next unless $l =~ /^\[R0449 KS\] t=(\d+)s /; my $s = $1;
    next if $s < 30 || $s > $stop{$t};
    my ($ratio) = $l =~ / ratio=(\d+)/; my ($ms) = $l =~ / max_step_cck=(\d+)/; my ($tm) = $l =~ / temp_mC=(\d+)/;
    my ($fl, $late) = $l =~ / aw: fields=(\d+) fill_min=(?:\d+|none) rs_step=(?:\d+\.\.\d+|none) lead_min_us=(?:-?\d+|none) late=(\d+)/;
    my ($thr) = $l =~ / throttled=0x([0-9A-Fa-f]{8})/;
    next unless defined $ratio && defined $ms && defined $tm && defined $fl && defined $late && defined $thr;
    next unless hex($thr) == 0 && $fl > 0;
    $w{$t}{$r}{$s} = [$ratio, $fl, $late];
  }
  close $h;
}
sub dec { my ($x, $nd) = @_;
  my $q = $x * Math::BigRat->new(10) ** $nd + Math::BigRat->new("1/2"); my $v = $q->copy->bfloor; my $neg = ($v < 0) ? 1 : 0;
  my $s = $v->copy->babs->bstr; $s = ("0" x ($nd + 1 - length $s)) . $s if length($s) < $nd + 1;
  return ($neg ? "-" : "") . ($nd ? substr($s, 0, length($s) - $nd) . "." . substr($s, -$nd) : $s); }
sub half { my @s = sort { $a <=> $b } @_; return undef unless @s; my $n = @s;
  return $s[($n - 1) / 2] if $n % 2; return Math::BigRat->new($s[$n / 2 - 1] + $s[$n / 2]) / 2; }
sub numtxt { my ($m) = @_; return "-" unless defined $m; my $x = Math::BigRat->new($m); return $x->is_int ? $x->bstr : dec($x, 1); }
my $amb = 0;
for my $t (@titles) {
  my @ts = sort { $a <=> $b } grep { exists $w{$t}{C}{$_} } keys %{$w{$t}{R} || {}};
  my ($rex, $cex, $both, $flo) = (0, 0, 0, 0); my @rows;
  for my $s (@ts) { my ($rr, $rf, $rl) = @{$w{$t}{R}{$s}}; my ($cr, $cf, $cl) = @{$w{$t}{C}{$s}};
    my $re = ($rl == $rf), my $ce = ($cl == $cf);
    $cex++ if $ce; $rex++ if $re;
    if ($re) { if ($ce) { $both++; push @rows, [$s, "q", Math::BigRat->new($cr) / Math::BigRat->new($rr)]; } else { $flo++; push @rows, [$s, "f", Math::BigRat->new($cr) / Math::BigRat->new($rr)]; } } }
  $amb = 1 if $cex;
  printf "T %s common=%d rexact=%d cexact=%d both=%d floor=%d\n", $t, scalar(@ts), $rex, $cex, $both, $flo;
  print "ROWS $t ", (@rows ? join(" ", map { "$_->[0]:$_->[1]:" . dec($_->[2], 3) } @rows) : "-"), "\n";
  if ($t eq "capricorn") {
    my ($ok, $sr, $sc, @per) = (1, 0, 0);
    for my $s (185, 190, 195, 200) {
      if (!(exists $w{$t}{R}{$s} && exists $w{$t}{C}{$s})) { $ok = 0; last }
      my ($rr, $rf, $rl) = @{$w{$t}{R}{$s}}; my ($cr, $cf, $cl) = @{$w{$t}{C}{$s}};
      if (!($rl == $rf && $cl != $cf)) { $ok = 0; last }
      $sr += $rr; $sc += $cr; push @per, Math::BigRat->new($cr) / Math::BigRat->new($rr); }
    if ($ok) { my $mr = Math::BigRat->new($sr) / 4; my $mc = Math::BigRat->new($sc) / 4;
      printf "HEAVY capricorn mR=%s mC=%s floor=%s median=%s\n", dec($mr, 2), dec($mc, 2), dec($mc / $mr, 3), dec(half(@per), 3); }
    else { print "HEAVY capricorn none\n"; }
  }
  if ($ctl) {
    my @d; for my $s (sort { $a <=> $b } keys %{$w{$t}{P} || {}}) { next unless exists $w{$t}{S}{$s};
      next unless $w{$t}{P}{$s}[2] == $w{$t}{P}{$s}[1] && $w{$t}{S}{$s}[2] == $w{$t}{S}{$s}[1]; push @d, $w{$t}{S}{$s}[0] - $w{$t}{P}{$s}[0]; }
    my $n = scalar @d; my $med = half(@d); my ($mn, $mx) = (undef, undef);
    for my $x (@d) { $mn = $x if !defined $mn || $x < $mn; $mx = $x if !defined $mx || $x > $mx; }
    my $holds = 0;
    if ($n >= 5) { my $am = Math::BigRat->new($med)->copy->babs; my $big = 0; for my $x (@d) { $big = 1 if abs($x) > 2 }
      $holds = ($am <= 1 && !$big) ? 1 : 0; }
    $amb = 1 unless $holds;
    printf "CTL %s n=%d med=%s min=%s max=%s holds=%d\n", $t, $n, numtxt($med), defined $mn ? $mn : "-", defined $mx ? $mx : "-", $holds;
  }
}
print "READING ", ($amb ? "AMBIGUOUS" : ($ctl ? "UNAMBIGUOUS" : "CONTROL-NOT-RERUN")), "\n";
' -- "$@"
