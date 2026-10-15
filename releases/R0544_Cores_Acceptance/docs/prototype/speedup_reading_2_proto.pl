#!/usr/bin/perl
# R0544 Gate 1 PROTOTYPE of the second reader (non-normative): Perl, Math::BigRat, shares no code with speedup_reading_proto.py.
# Reads the 12 captures, roles from the banner name, titles from disk=; prints the same figures as the HEADLINE and control lines.
use strict; use warnings; use Math::BigRat;
my %role = ('r0540-bench-r'=>'R','r0540-bench-f'=>'P','r0543-bench-s'=>'S','r0543-bench-f'=>'C');
my %stop = (sota=>180, capricorn=>205, wb13=>200);
my (%w);
for my $f (@ARGV) {
  open(my $h, '<', $f) or die "$f: $!"; my ($r,$t);
  while (my $l = <$h>) {
    if ($l =~ /^=== Aminds IMAGE: (\S+) \[[^\]]*disk=([^\]]*)\]/ && !defined $r) {
      $r = $role{$1}; my $d = $2; $t = $d =~ /State of the Art/ ? 'sota' : $d =~ /Capricorn One/ ? 'capricorn' : $d =~ /Wb13_1/ ? 'wb13' : undef; next; }
    next unless defined $r && defined $t;
    next unless $l =~ /^\[R0449 KS\] t=(\d+)s /; my $s = $1;
    next if $s < 30 || $s > $stop{$t};
    my ($ratio) = $l =~ / ratio=(\d+)/; my ($fl,$late) = $l =~ / aw: fields=(\d+) fill_min=\S+ rs_step=\S+ lead_min_us=\S+ late=(\d+)/;
    my ($thr) = $l =~ / throttled=0x([0-9A-Fa-f]{8})/;
    next unless defined $ratio && defined $fl && defined $thr && hex($thr)==0 && $fl>0;
    $w{$t}{$r}{$s} = [$ratio, $fl, $late];
  }
}
for my $t (qw(sota capricorn wb13)) {
  my @fl; my ($npaced,$nc,$ncommon) = (0,0,0);
  for my $s (sort {$a<=>$b} keys %{$w{$t}{R}}) {
    next unless exists $w{$t}{C}{$s}; $ncommon++;
    my ($rr,$rf,$rl) = @{$w{$t}{R}{$s}}; my ($cr,$cf,$cl) = @{$w{$t}{C}{$s}};
    $nc++ if $cl == $cf;
    if ($rl == $rf) { push @fl, [$s, Math::BigRat->new($cr)/Math::BigRat->new($rr)] if $cl != $cf; } else { $npaced++; }
  }
  printf "%s: common %d, R paced %d, C exact %d, floors %s\n", $t, $ncommon, $npaced, $nc, join(", ", map { sprintf("t=%d %s", $_->[0], sprintf("%.3f", $_->[1]->numerator->bstr / $_->[1]->denominator->bstr)) } @fl);
  if ($t eq 'capricorn') {
    my ($sr, $sc, $n) = (Math::BigRat->new(0), Math::BigRat->new(0), 0);
    for my $s (185,190,195,200) { $sr += $w{$t}{R}{$s}[0]; $sc += $w{$t}{C}{$s}[0]; $n++; }
    my $q = $sc / $sr; printf "capricorn heavy phase: mean R %s, mean C %s, floor %.3f (%s)\n", $sr/$n, $sc/$n, $q->numerator->bstr/$q->denominator->bstr, $q->bstr;
  }
  my @d; for my $s (sort {$a<=>$b} keys %{$w{$t}{P}}) { next unless exists $w{$t}{S}{$s};
    next unless $w{$t}{P}{$s}[2]==$w{$t}{P}{$s}[1] && $w{$t}{S}{$s}[2]==$w{$t}{S}{$s}[1]; push @d, $w{$t}{S}{$s}[0]-$w{$t}{P}{$s}[0]; }
  @d = sort {$a<=>$b} @d; my $med = @d%2 ? $d[$#d/2] : ($d[@d/2-1]+$d[@d/2])/2;
  printf "%s control: %d both-exact windows, median(S-P) %s, min %d max %d\n", $t, scalar(@d), $med, $d[0], $d[-1];
}
