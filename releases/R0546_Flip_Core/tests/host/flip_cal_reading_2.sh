#!/usr/bin/env bash
#
# flip_cal_reading_2.sh - R0546 Gate 3 part A (ADR-0084 D9-D11; specs/flip_core.md 9.3): THE SECOND READER of sitting (a), in Perl (core modules
# only), written from the rules of flip_cal_reading.py's docstring and ADR-0084 D10-D11, not translated from its code line by line. It prints the same
# result lines; the two must agree to the digit on every committed synthetic case (flip_cal_reading.py --selftest runs both and compares).
# Usage: bash flip_cal_reading_2.sh cal <capture> <photos.csv> [--second-sitting] [--firmware-same yes|no] [--step0-seen N]
#        bash flip_cal_reading_2.sh measure <capture>                 exit codes as flip_cal_reading.py: 0, 3 a stop, 4 invalid/unclassified, 2 usage
set -u
exec perl -e '
use strict; use warnings; use POSIX qw(floor ceil);
my ($RHO, $ROWS, $P, $STEPS) = (16, 512, 20000, 20);
sub phi1 { return -10000 + 1000 * ($_[0] - 1); }
sub slurp { my $f = shift; open(my $h, "<", $f) or die "cannot read $f\n"; local $/; my $t = <$h>; close $h; $t =~ s/\r//g; return $t; }
my $mode = shift @ARGV // "";
if ($mode eq "measure") { exit(measure(slurp($ARGV[0]))); }
if ($mode ne "cal" || @ARGV < 2) { print "usage: flip_cal_reading_2.sh cal <capture> <csv> [opts] | measure <capture>\n"; exit 2; }
my ($capf, $csvf, @opt) = @ARGV;
my ($second, $fw, $seen) = (0, undef, undef);
for (my $i = 0; $i < @opt; $i++) {
    if ($opt[$i] eq "--second-sitting") { $second = 1; }
    elsif ($opt[$i] eq "--firmware-same") { $fw = $opt[++$i]; }
    elsif ($opt[$i] eq "--step0-seen") { $seen = $opt[++$i]; }
}
# ---- the capture
my (%cap, @steps, %rounds, %tsteps); my ($grant, $anchor, $tend) = (undef, undef, 0);
for my $l (split /\n/, slurp($capf)) {
    if ($l =~ /^\[R0546 CAL\] grant virt_h=(\d+) buffers=(\d+) height=(\d+)/) { $grant = [$1, $2, $3]; }
    if ($l =~ /^\[R0546 CAL\] anchored period_us=(\d+)/) { $anchor = ["anchored", $1]; }
    if ($l =~ /^\[R0546 CAL\] anchor refused period_us=(\d+)/) { $anchor = ["refused", $1]; }
    if ($l =~ /^\[R0546 CAL\] step 0 round (\d+)\/2((?: y=\d+:(?:\d+|failed))+)\s*$/) {
        my ($r, $rest) = ($1, $2); my @e;
        while ($rest =~ /y=(\d+):(\d+|failed)/g) { push @e, [$1, $2 eq "failed" ? undef : $2]; }
        $rounds{$r} = \@e;
    }
    if ($l =~ /^\[R0546 CAL\] (step|table step) (\d+)\/20 phi=(-?\d+) fl=(\d+) fskew=(-?\d+)\/(-?\d+)\/(-?\d+)\/(-?\d+) frt=(\d+)\/(\d+)\/(\d+)\/(\d+) hrt=(\d+)\/(\d+) fL=(\d+) fanc=(\d+) fsync=(\d+) fsp=(\d+)\/(\d+) fmis=(\d+) hfail=(\d+) hage_ms=(\d+) throttled=0x([0-9a-fA-F]{8}) temp_mC=(\d+)\s*$/) {
        my %s = (step => $2, skmin => $5, skmax => $8, rtmax => $12, hrtmax => $14, fanc => $16, spmed => $18, spmax => $19, thr => hex($23));
        if ($1 eq "step") { push @steps, \%s; } else { $tsteps{$2} = 1; }
    }
    $tend = 1 if $l =~ /^\[R0546 CAL\] table end/;
}
# ---- the photographs
my %photos; my $n = 0;
for my $l (split /\n/, slurp($csvf)) {
    $n++; $l =~ s/^\s+|\s+$//g;
    next if $l eq "" || $l =~ /^#/ || ($n == 1 && lc($l) =~ /^photo,/);
    my @f = split /,/, $l, -1;
    my ($step, $kind, $rows) = ($f[1], $f[2], defined $f[3] ? $f[3] : "");
    $kind =~ s/^\s+|\s+$//g; $rows =~ s/^\s+|\s+$//g;
    my @ed;
    if ($kind eq "band") { for my $e (split /;/, $rows) { $e =~ s/^\s+|\s+$//g; next if $e eq ""; $e =~ /^([ab])(\d+)$/ or die "edge $e\n"; push @ed, [$1, $2]; } }
    @ed = sort { $a->[1] <=> $b->[1] or $a->[0] cmp $b->[0] } @ed;
    push @{$photos{$step}}, [$kind, \@ed];
}
sub step_class {
    my @ph = @{$_[0] // []}; my @rd = grep { $_->[0] ne "unreadable" } @ph;
    return ["unreadable"] if @rd < 2;
    for my $c ("A", "B") { return [$c] if (grep { $_->[0] eq $c } @rd) >= 2; }
    my @bd = grep { $_->[0] eq "band" } @rd;
    for my $i (0 .. $#bd) { for my $j ($i + 1 .. $#bd) {
        my ($ei, $ej) = ($bd[$i][1], $bd[$j][1]);
        next unless @$ei == @$ej && @$ei;
        my $ok = 1; for my $k (0 .. $#$ei) { $ok = 0 unless $ei->[$k][0] eq $ej->[$k][0] && abs($ei->[$k][1] - $ej->[$k][1]) <= 2 * $RHO; }
        return ["band", [ map { [$ei->[$_][0], $ei->[$_][1] + $ej->[$_][1]] } 0 .. $#$ei ]] if $ok;
    } }
    return ["mixed"];
}
my @out; my (@stops, @invalid);
my %by; for my $s (@steps) { $by{$s->{step}} //= $s; }
my $va1 = 1; for my $k (1 .. $STEPS) { $va1 = 0 unless exists $by{$k}; } $va1 = 0 unless $tend && scalar(keys %tsteps) == $STEPS;
my %fwtxt = ("yes" => "his word: the same", "no" => "his word: NOT the same");
push @out, sprintf("VA1 complete capture (20 step lines and the final table): %s; firmware: %s", $va1 ? "yes" : "NO", defined $fw ? $fwtxt{$fw} : "PENDING his word");
push @invalid, "VA1" if !$va1 || (defined $fw && $fw eq "no");
my @thr = grep { $_ } map { $_->{thr} } @steps; my %ut = map { (sprintf("0x%08x", $_) => 1) } @thr;
my $va2 = @steps && !@thr;
push @out, "VA2 throttled=0x00000000 on every step line: " . ($va2 ? "yes" : "NO ([" . join(", ", map { "\x27$_\x27" } sort keys %ut) . "])");
push @invalid, "VA2" unless $va2;
my %cls; for my $k (1 .. $STEPS) { $cls{$k} = step_class($photos{$k}); }
my $nrd = grep { $cls{$_}[0] ne "unreadable" } 1 .. $STEPS;
push @out, sprintf("VA3 readable steps: %d of 20 (at least 16): %s", $nrd, $nrd >= 16 ? "yes" : "NO");
push @invalid, "VA3" if $nrd < 16;
push @out, "classes: " . join(" ", map { "$_:$cls{$_}[0]" } 1 .. $STEPS);
# S1
my $granted = $grant ? $grant->[1] : 0; my $hon = 0;
if (%rounds) { for my $nb (1 .. 6) { my $all = 1; for my $r (keys %rounds) { for my $i (0 .. $nb - 1) { my $y = 512 * $i; my $h = 0; for my $e (@{$rounds{$r}}) { $h = 1 if $e->[0] == $y && defined $e->[1] && $e->[1] == $e->[0]; } $all = 0 unless $h; } } $hon = $nb if $all; } }
my $nmax = $granted < $hon ? $granted : $hon; $nmax = $seen if defined $seen && $seen < $nmax;
push @out, sprintf("step 0: granted %d buffer(s) (virt_h %s), honoured by the echoes %d%s; N_max = %d", $granted, $grant ? $grant->[0] : "-", $hon, defined $seen ? ", seen $seen (his word)" : "", $nmax);
push @stops, "S1" if $nmax < 5;
# S2
my $hrtmax = 0; for my $s (@steps) { $hrtmax = $s->{hrtmax} if $s->{hrtmax} > $hrtmax; }
my $s2 = !$anchor || $anchor->[0] ne "anchored" || $anchor->[1] < 19500 || $anchor->[1] > 20500 || $hrtmax == 0 || 2 * $hrtmax > 12000;
push @out, sprintf("anchor: %s; hrt max %d us (2 x hrt max %d us; H_guard limit 12,000 us)", $anchor ? "$anchor->[0] period_us=$anchor->[1]" : "no line", $hrtmax, 2 * $hrtmax);
push @stops, "S2" if $s2;
# J
my %sp; for my $k (1 .. $STEPS) { $sp{$k} = exists $by{$k} ? $by{$k}{spmed} : 2000; }
my ($smax, $skmin, $skmax, $rtmax) = (0, undef, undef, 0);
for my $s (@steps) { $smax = $s->{spmax} if $s->{spmax} > $smax; $skmin = $s->{skmin} if !defined $skmin || $s->{skmin} < $skmin; $skmax = $s->{skmax} if !defined $skmax || $s->{skmax} > $skmax; $rtmax = $s->{rtmax} if $s->{rtmax} > $rtmax; }
$skmin //= 0; $skmax //= 0;
my $J = ($skmax - $skmin) + $rtmax;
push @out, sprintf("J = %d us (fskew %d..%d, frt max %d); s_max = %d us", $J, $skmin, $skmax, $rtmax, $smax);
# O1
my @E;
for my $k (1 .. $STEPS) { next unless $cls{$k}[0] eq "band"; for my $e (@{$cls{$k}[1]}) { my ($kind, $r2) = @$e; push @E, [phi1($k) + ($kind eq "b" ? $sp{$k} : 0), $r2] if $r2 >= 2 * $RHO && $r2 <= 2 * ($ROWS - 1 - $RHO); } }
sub md { my ($a, $b) = @_; my $r = $a % $b; $r += $b if $r < 0; return $r; }
sub expl { my ($s20, $u, $r2) = @_; return $s20 * $u < 512 * 20000 && abs(2 * $s20 * $u - 20000 * $r2) <= 40000 * $RHO; }
my %fit;
if (@E) {
    my ($bc, @cands) = (0);
    for my $s20 (512 .. 1200) {
        my @cnt = (0) x ($P / 10);
        for my $e (@E) {
            my ($pe, $r2) = @$e;
            my $a1 = 20000 * ($r2 - 2 * $RHO); my $ulo = int(($a1 + 2 * $s20 - 1) / (2 * $s20));
            my $uh1 = int(20000 * ($r2 + 2 * $RHO) / (2 * $s20)); my $uh2 = int((512 * 20000 - 1) / $s20); my $uhi = $uh1 < $uh2 ? $uh1 : $uh2;
            for (my $u = $ulo + md($pe - $ulo, 10); $u <= $uhi; $u += 10) { $cnt[int(md($pe - $u, $P) / 10)]++; }
        }
        for my $i (0 .. $P / 10 - 1) { next unless $cnt[$i]; if ($cnt[$i] > $bc) { $bc = $cnt[$i]; @cands = ([$s20, 10 * $i]); } elsif ($cnt[$i] == $bc) { push @cands, [$s20, 10 * $i]; } }
    }
    if (@cands) {
        my $top;
        for my $c (@cands) { my ($s20, $w) = @$c; my ($mr, $sse) = (0, 0);
            for my $e (@E) { my $u = md($e->[0] - $w, $P); next unless expl($s20, $u, $e->[1]); my $d = abs(2 * $s20 * $u - 20000 * $e->[1]); $mr = $d if $d > $mr; $sse += $d * $d; }
            my $k = [$mr, $sse, $s20, $w];
            if (!$top || $k->[0] < $top->[0] || ($k->[0] == $top->[0] && ($k->[1] < $top->[1] || ($k->[1] == $top->[1] && ($k->[2] < $top->[2] || ($k->[2] == $top->[2] && $k->[3] < $top->[3])))))) { $top = $k; } }
        my ($s20, $w) = ($top->[2], $top->[3]);
        my $V = 0; for my $k (1 .. $STEPS) { next if $cls{$k}[0] eq "unreadable"; for my $t (phi1($k), phi1($k) + $sp{$k}) { my $u = md($t - $w, $P); $V++ if 20000 * $RHO <= $s20 * $u && $s20 * $u <= 20000 * ($ROWS - 1 - $RHO); } }
        my @ex = map { [$_->[0], $_->[1], md($_->[0] - $w, $P)] } grep { expl($s20, md($_->[0] - $w, $P), $_->[1]) } @E;
        %fit = (best => [$s20, $w], ex => scalar(@ex), nread => scalar(@E), V => $V, explained => \@ex);
    } else { %fit = (best => undef, ex => 0, nread => scalar(@E), V => 0, explained => []); }
}
my $o1 = %fit && $fit{best} && $fit{nread} > 0 && 10 * $fit{ex} >= 9 * $fit{nread} && 10 * $fit{nread} >= 9 * $fit{V};
sub fitline { return "no O1 fit (no edge read)" unless %fit && $fit{best}; my ($s20, $w) = @{$fit{best}};
    return sprintf("best O1 fit sigma=%.2f rows/ms phi_w=%d us explained/read=%d/%d read/V=%d/%d U=%.1f us J=%d us", $s20 / 20.0, $w, $fit{ex}, $fit{nread}, $fit{nread}, $fit{V}, 20000 - 512000.0 * 20 / $s20, $J); }
my $hguard = $hrtmax ? ceil(2 * $hrtmax / 1000.0) : undef; $hguard = 1 if defined $hguard && $hguard < 1;
my ($dmax, $seen0) = (0.0, 0);
for my $s (@steps) { my $nk = ($seen0 ? 6000000 : 24000000) / ($anchor && $anchor->[1] ? $anchor->[1] : $P); $seen0 = 1; my $d = $s->{fanc} / $nk; $dmax = $d if $d > $dmax; }
sub rphi { my $x = shift; return md($x + 10000, 20000) - 10000; }
my ($outcome, $prop) = ("", undef);
my $hg = defined $hguard ? $hguard : "None";
if ($o1) {
    my ($s20, $w) = @{$fit{best}}; my $sigma = $s20 / 20.0; my $U = 20000 - 512000.0 / $sigma;
    my ($e, $b);
    my @pts = map { [ $w + $_->[2] + 0.0, $_->[1] / 2.0 ] } @{$fit{explained}}; my $np = scalar @pts;
    if ($np >= 3) {
        my ($sx, $sy) = (0, 0); $sx += $_->[0] for @pts; $sy += $_->[1] for @pts; my ($mx, $my) = ($sx / $np, $sy / $np);
        my ($sxx, $sxy) = (0, 0); $sxx += ($_->[0] - $mx) ** 2 for @pts; $sxy += ($_->[0] - $mx) * ($_->[1] - $my) for @pts;
        if ($sxx != 0 && $sxy != 0) { my $bb = $sxy / $sxx; my $aa = $my - $bb * $mx; my $x0 = -$aa / $bb; my $rr = 0; $rr += ($_->[1] - $aa - $bb * $_->[0]) ** 2 for @pts;
            my $sres = sqrt($rr / ($np - 2)); $e = 2.0 * ($sres / abs($bb)) * sqrt(1.0 / $np + ($x0 - $mx) ** 2 / $sxx); }
    }
    $b = defined $e ? ($U - $J) / 2.0 - $e : undef;
    my $phi = rphi(floor($w + 512000.0 / $sigma + $U / 2.0 + 0.5));
    $outcome = "O1"; push @out, "OUTCOME O1: " . fitline();
    push @out, sprintf("O1: U=%.1f us e_fit=%s us b=%s us phi=%d us", $U, defined $e ? sprintf("%.1f", $e) : "-", defined $b ? sprintf("%.1f", $b) : "-", $phi);
    push @stops, "S3" if !defined $b || $b <= 0;
    my $n1 = (!defined $b || $dmax == 0) ? 100 : do { my $q = floor($b / (24 * $dmax)); $q = 1 if $q < 1; $q = 100 if $q > 100; $q };
    $prop = sprintf("N_max=%d phi=%d us b=%s us n_1=%d (cost 1/%d) H_guard=%s ms L_late=%s us F3 fanc bound=%s us", $nmax, $phi, defined $b ? sprintf("%.1f", $b) : "-", $n1, 12 * $n1, $hg,
                    defined $b ? sprintf("%.1f", $b / 2) : "-", defined $b ? sprintf("%.1f", $b / 2) : "-");
} else {
    my @X = grep { $cls{$_}[0] eq "A" || $cls{$_}[0] eq "band" || $cls{$_}[0] eq "mixed" } 1 .. $STEPS;
    my $lmax = ceil(($smax + $J) / 1000.0); my ($o2, $first, $bs) = (0, undef, undef);
    if (@X) { for my $st (@X) { my $span = 0; for my $i (@X) { my $d = md($i - $st, $STEPS) + 1; $span = $d if $d > $span; } if (!defined $bs || $span < $bs) { $bs = $span; $first = $st; } } $o2 = $bs <= $lmax; }
    my $xs = "[" . join(", ", @X) . "]";
    if ($o2) {
        my $phi = rphi(phi1($first) - $J); $outcome = "O2";
        push @out, sprintf("OUTCOME O2: X = %s, span %d <= L_max %d, first step %d (phi_1 %d)", $xs, $bs, $lmax, $first, phi1($first));
        push @out, sprintf("O2: phi = phi_1,first - J = %d us", $phi);
        $prop = sprintf("N_max=%d phi=%d us n_1=100 (cost 1/1200) H_guard=%s ms L_late=10000 us F3 fanc: printed, not bounded", $nmax, $phi, $hg);
    } else { $outcome = "unclassified"; push @out, sprintf("OUTCOME unclassified: X = %s, L_max %d; %s", $xs, $lmax, fitline()); push @stops, "S4" if $second; }
}
push @stops, "S4" if @invalid && $second;
my %su = map { $_ => 1 } @stops; @stops = sort keys %su;
push @out, "stops: " . (@stops ? join(", ", @stops) : "none");
push @out, "validity: " . (@invalid ? "INVALID (" . join(", ", @invalid) . ")" . ($second ? " - the second time: S4" : "") : "valid");
my $rc;
if (@stops) { push @out, "PROPOSED ANNOTATION A-1: none - a stop holds; no number is set (ADR-0084 D10)"; $rc = 3; }
elsif (@invalid || $outcome eq "unclassified") { push @out, "PROPOSED ANNOTATION A-1: none - " . (@invalid ? "invalid" : "unclassified") . " (the one extra sitting)"; $rc = 4; }
else { push @out, "PROPOSED ANNOTATION A-1 (for the session to review; nothing is written): $prop"; $rc = 0; }
print join("\n", @out), "\n"; exit $rc;

sub measure {
    my @st;
    for my $l (split /\n/, shift) {
        next unless $l =~ /^\[R0449 KS\] t=(\d+)s /; my $t = $1;
        next unless $l =~ / flip: on .*? fp=(\d+) cdrop=(\d+) fdrop=(\d+) frep=(\d+) fskip=(\d+) fmis=\d+ fage=(\d+)\/(\d+) fph=(\d+)\/(\d+)\/(\d+) /;
        my @v = ($1, $2, $3, $4, $5, $6, $7, $8, $9, $10);
        my $th = $l =~ / throttled=0x([0-9a-fA-F]{8})/ ? hex($1) : undef;
        push @st, [$t, \@v, $th];
    }
    unless (@st) { print "no status line with a flip: on block\n"; return 4; }
    my @o = ("window  t  cuts cdrop fdrop frep fskip  fph p5/p50/p95  fage mean/max"); my $pv;
    for my $x (@st) { my ($t, $v) = @$x; if ($pv) { my @d = map { $v->[$_] - $pv->[$_] } 0 .. 4;
        push @o, sprintf("w t=%3d %5d %5d %5d %4d %5d  %d/%d/%d  %d/%d", $t, $d[0] + $d[1], $d[1], $d[2], $d[3], $d[4], $v->[7], $v->[8], $v->[9], $v->[5], $v->[6]); } $pv = $v; }
    for my $w (["the finale t=220-255 s", 220, 255], ["the whole run", 0, 10 ** 9]) {
        my ($name, $t0, $t1) = @$w;
        my @a = $t0 == 0 ? ([0, [(0) x 10]]) : grep { $_->[0] <= $t0 } @st; my @b = grep { $_->[0] <= $t1 } @st;
        if (!@a || !@b || $b[-1][0] <= $a[-1][0]) { push @o, "$name: not covered by the capture"; next; }
        my ($va, $vb) = ($a[-1][1], $b[-1][1]); my $cuts = ($vb->[0] + $vb->[1]) - ($va->[0] + $va->[1]); my $ev = ($vb->[1] - $va->[1]) + ($vb->[2] - $va->[2]) + ($vb->[3] - $va->[3]);
        if ($cuts <= 0) { push @o, "$name: not covered by the capture"; next; }
        push @o, sprintf("%s (t=%d..%d s): cdrop + fdrop + frep = %d of %d cuts = %.2f %%", $name, $a[-1][0], $b[-1][0], $ev, $cuts, 100.0 * $ev / $cuts);
    }
    my %th = map { ($_->[2] => 1) } grep { $_->[2] } @st;
    push @o, "throttled: " . (%th ? "ABOVE 0 (" . join(", ", map { sprintf("0x%08x", $_) } sort { $a <=> $b } keys %th) . ") - R-FLIP-POWER\x27s trigger, reported" : "0 on every status line");
    print join("\n", @o), "\n"; return 0;
}
' "$@"
