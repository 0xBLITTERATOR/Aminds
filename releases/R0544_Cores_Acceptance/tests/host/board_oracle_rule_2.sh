#!/usr/bin/env bash
#
# R0544 (ADR-0083 D2, A5: the second readers included) - THE SECOND READER of board_oracle_rule.py. Perl; it shares no code with the first reader. It applies the same
# rule (SPEC 4) to the same six files and prints ONE line, `canonical: 1=<class> 2=<class> <VERDICT>`, which the first reader's --selftest compares with its own.
# Usage: bash board_oracle_rule_2.sh --id COMMIT [--image-name NAME] CAP1 CMP1 GRAM1 CAP2 CMP2 GRAM2
exec perl -e '
use strict; use warnings;
my ($id, $img, @f) = (undef, "r0544-bench-h");
while (@ARGV) { my $a = shift @ARGV; if ($a eq "--id") { $id = shift @ARGV } elsif ($a eq "--image-name") { $img = shift @ARGV } elsif ($a eq "--firmware-note") { shift @ARGV } else { push @f, $a } }
sub slurp { my ($p) = @_; open(my $h, "<", $p) or return ""; local $/; my $t = <$h>; close $h; $t =~ s/\r//g; $t =~ s/\0//g; return $t; }
my %rank = (PASS => 0, DAMAGED => 1, FAIL => 2, STOP => 3); my @want = ("Capricorn One", "Wb13_1"); my @cls; my $worst = "PASS";
for my $i (0, 1) {
  my ($cap, $cmp, $gram) = @f[3 * $i .. 3 * $i + 2]; my $t = slurp($cap); my @L = split(/\n/, $t, -1);
  my ($stop, $fail, $dmg) = (0, 0, 0);
  my @ban = grep { /^=== Aminds IMAGE: / } @L; my $bh = scalar(grep { /^\[BH\] / } @L); my $tmax = 0;
  for my $l (@L) { $tmax = $1 if $l =~ /^\[R0449 KS\] t=(\d+)s / && $1 > $tmax }
  if ($t !~ /\S/ || !@ban) { $stop = 1 }
  else {
    my ($nm, $cfg) = $ban[0] =~ /^=== Aminds IMAGE: (\S+) \[([^\]]*)\]/; $cfg = "" unless defined $cfg; $nm = "" unless defined $nm;
    $stop = 1 if @ban != 1; $dmg = 1 if $nm ne $img; my @tk = split(/ /, $cfg);
    $dmg = 1 unless grep { $_ eq "smp-cores=on" } @tk;
    if ($cfg =~ /(?:^| )board-hash=on id=(\S+)/) { $dmg = 1 if $1 ne $id } else { $dmg = 1 }
    for my $x (@tk) { $dmg = 1 if $x =~ /^(cores-k=on|cores-fw=on|smp-bar=on|smp-fault-test=on|line-profile=on)$/ || $x =~ /^cores-depth=/ }
    my ($disk) = $cfg =~ /(?:^| )disk=(.*?)(?= board-hash=| smp-| cores-|$)/;
    $dmg = 1 unless defined $disk && index($disk, $want[$i]) >= 0;
    $stop = 1 unless grep { /^\[BOOT\] 4 / } @L;
  }
  $stop = 1 if grep { /FATAL|WARNING|\[FAIL\]/ } @L;
  $dmg = 1 if $bh < 3100 && $tmax < 205 && !$stop;
  my $o = slurp($cmp); my ($ex) = $o =~ /^EXIT ([0-9]+)\s*$/m; my ($n) = $o =~ /^PASS over ([0-9]+) fields/m; my ($k, $u) = $o =~ /^BF: ([0-9]+) lines equal, ([0-9]+) not compared$/m;
  if (!defined $ex) { $fail = 1 } elsif ($ex == 1 || $ex == 2) { $stop = 1 } elsif ($ex == 3) { $dmg = 1 } elsif ($ex != 0) { $fail = 1 }
  if (defined $ex && $ex == 0) { $fail = 1 if !defined $n || $n < 3000; if (!defined $k) { $fail = 1 } else { $fail = 1 if $k < 1 || $u > 2 } }
  if (!defined $ex || $ex == 0) {
    my @fl = grep { /\[FAIL\]/ } split(/\n/, slurp($gram)); my ($nt) = $o =~ /^cut tail \(power-off\), not compared: [0-9]+ bytes, first characters \x27(.*)\x27$/m;
    if (@fl) { my $ok = 0; if (@fl == 1 && $fl[0] =~ /a \[BF\] line not in the grammar: \x27(.*)\x27$/ && defined $nt && length $nt) { $ok = (index($1, $nt) == 0) } $fail = 1 unless $ok; } }
  my $c = $stop ? "STOP" : $fail ? "FAIL" : $dmg ? "DAMAGED" : "PASS"; push @cls, $c; $worst = $c if $rank{$c} > $rank{$worst};
}
print "canonical: 1=$cls[0] 2=$cls[1] $worst\n";
' -- "$@"
