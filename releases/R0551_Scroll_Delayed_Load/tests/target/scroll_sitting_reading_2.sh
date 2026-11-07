#!/usr/bin/env bash
#
# scroll_sitting_reading_2.sh - R0551 (ADR-0037 A1; specs/scroll_delayed_load.md section 8.2): THE SECOND READER of the scroll sitting's rule. A Perl program that
# shares no code with scroll_sitting_reading.py: not R0543's capture reader (it strips picocom's text and the cut tail itself, in the plainest way), not the checks,
# not the rows. It prints ONE canonical line, `canonical: row=.. outcome=.. exit=.. oracle=.. invalid=.. hard=..`, which the first reader's --selftest compares with
# its own on every case; at the sitting both are run side by side on the real captures. It does not run the grammar checkers (they are shared scripts, not logic: the
# first reader runs them); --no-grammar is accepted and ignored.
# Usage: bash scroll_sitting_reading_2.sh [--statement F] [--repeated R1,R4] [--id COMMIT] [--no-grammar] --r1 CAP --r2 CAP --r3 CAP
#            --r4 CAP --r4-cmp CMP --r4-gram GRAM --r5 CAP --r5-cmp CMP --r5-gram GRAM
# Exit codes as the first reader's (0 PASS, 5 PASS REOPENED, 3 STOP, 4 PARTIAL, 8 FAIL, 6 NOT READ, 7 NOT A PASS, 1 INVALID, 2 usage).
set -u
command -v perl >/dev/null || { echo "perl not found"; exit 2; }
exec perl -x "$0" "$@"
exit 2
#!perl
use strict;
use warnings;

my %BOOT = (1 => ['state of the art', 260, 'F'], 2 => ['capricorn one', 250, 'F'], 3 => ['wb13', 200, 'F'], 4 => ['capricorn one', 205, 'H'], 5 => ['wb13', 205, 'H']);
my @ZERO = qw(fmis fskip late early mix fancbad fstall);
my @TEAR = qw(gone less as-before worse);
my %ENUM = (capricorn_dash => [qw(gone there changed)], capricorn_otherwise_as_usual => [qw(yes no)], sota_as_usual => [qw(yes no)], wb13_as_usual => [qw(yes no)],
            sota_tearing => [@TEAR], capricorn_tearing => [@TEAR], wb13_tearing => [@TEAR], picture_sound_usual => [qw(yes no)],
            stutter_or_flashing_seen => [qw(yes no)], lag_noticed => [qw(yes no)], firmware_same => [qw(yes no)]);
my %OPT = (capricorn_dash_p2 => [qw(gone there)]);
my @RESEARCH = qw(cores-k=on cores-fw=on smp-bar=on smp-fault-test=on line-profile=on);
my %EXIT = ('PASS' => 0, 'PASS, REOPENED' => 5, 'STOP' => 3, 'PARTIAL' => 4, 'FAIL' => 8, 'NOT READ' => 6, 'NOT A PASS' => 7, 'INVALID' => 1);

sub usage { print "usage error: $_[0]\n"; exit 2; }

my (%path, %cmpf, %gramf, $stmt, %rep, $id);
my @a = @ARGV;
while (@a) {
    my $x = shift @a;
    if ($x =~ /^--r([1-5])$/) { $path{$1} = shift @a; }
    elsif ($x =~ /^--r([1-5])-cmp$/) { $cmpf{$1} = shift @a; }
    elsif ($x =~ /^--r([1-5])-gram$/) { $gramf{$1} = shift @a; }
    elsif ($x eq '--statement') { $stmt = shift @a; }
    elsif ($x eq '--repeated') { my $v = shift @a; for my $r (split /,/, $v) { $r =~ s/^\s+|\s+$//g; next if $r eq ''; usage("--repeated") unless $r =~ /^R[1-5]$/; $rep{$r} = 1; } }
    elsif ($x eq '--id') { $id = shift @a; }
    elsif ($x eq '--no-grammar') { }
    else { usage("unknown argument $x"); }
}
usage("--id is required with an H capture") if (exists $path{4} || exists $path{5}) && !defined $id;

sub slurp { my $p = shift; open(my $fh, '<:raw', $p) or return undef; local $/; my $t = <$fh>; close $fh; $t =~ s/\r//g; $t =~ s/\0//g; return $t; }
sub field { my ($l, $k) = @_; return ($l =~ /(?:^| )\Q$k\E=(\S+)/) ? $1 : undef; }
sub numf { my ($l, $k) = @_; my $v = field($l, $k); return (defined $v && $v =~ /^-?\d+$/) ? $v + 0 : undef; }
sub blk { my $l = shift; return ($l =~ / flip: on (.*?)(?: aw: |$)/) ? $1 : undef; }
sub bint { my ($b, $k) = @_; return undef unless defined $b; return ($b =~ /(?:^| )\Q$k\E=(\d+)(?: |$)/) ? $1 + 0 : undef; }

# ---- the statement
my (%st, @missing, $have_st);
if (defined $stmt) {
    my $t = slurp($stmt);
    usage("statement unreadable") unless defined $t;
    $have_st = 1;
    for my $l (split /\n/, $t) {
        next if $l !~ /\S/ || $l =~ /^\s*#/;
        usage("statement line is not key: value") unless $l =~ /^\s*([a-z_0-9]+)\s*:\s*(.*?)\s*$/;
        $st{$1} = $2;
    }
    for my $k (sort(keys %ENUM, keys %OPT)) {
        next unless exists $st{$k};
        my $w = exists $ENUM{$k} ? $ENUM{$k} : $OPT{$k};
        usage("statement $k has a value outside its words") unless grep { $_ eq $st{$k} } @$w;
    }
    @missing = grep { !exists $st{$_} } keys %ENUM;
}

# ---- one capture
sub inspect_cap {
    my $n = shift;
    my ($title, $stop, $arm) = @{$BOOT{$n}};
    my $tag = "R$n";
    my (@inv, @hard);
    my $p = $path{$n};
    return (undef, ["$tag:missing"], []) unless defined $p && -e $p;
    my $t = slurp($p);
    return (undef, ["$tag:missing"], []) unless defined $t;
    my @lines = split /\n/, $t, -1;
    pop @lines;                                   # the text after the last newline: empty, or the cut tail (not read)
    my ($name, $cfg, $disk, @toks, $cores, $warn, $fatal, $nban, $bh);
    my (@status, %seen, $dups);
    $dups = 0; $warn = 0; $fatal = 0; $cores = 0; $nban = 0; $bh = 0;
    my ($hid, $hsmp, $hresearch) = (undef, 0, 0);
    for my $l (@lines) {
        if ($l =~ /^=== Aminds IMAGE: (\S+) \[([^\]]*)\]/) {
            $nban++;
            if (!defined $name) {
                $name = $1; $cfg = $2;
                my $c = $cfg;
                $hid = $1 if $c =~ /(?:^| )board-hash=on id=(\S+)/;
                if ($c =~ s/(?:^| )disk=(.*)$//) { $disk = $1; }
                @toks = split ' ', $c;
                if ($arm eq 'H') {
                    my $c2 = $cfg; $c2 =~ s/(?:^| )disk=.*?(?= board-hash=|$)//;
                    my @t2 = split ' ', $c2;
                    $hsmp = (grep { $_ eq 'smp-cores=on' } @t2) ? 1 : 0;
                    for my $x (@t2) { $hresearch = 1 if (grep { $_ eq $x } @RESEARCH) || $x =~ /^cores-depth=/; }
                }
            }
            next;
        }
        next unless defined $name;
        $warn++ if index($l, 'WARNING') >= 0;
        $fatal++ if index($l, 'FATAL') >= 0 || index($l, '[FAIL]') >= 0;
        $cores = 1 if index($l, ' cores: kind=') >= 0;
        $bh++ if substr($l, 0, 5) eq '[BH] ';
        if ($l =~ /^\[R0449 KS\] t=(\d+)s /) {
            $dups++ if $seen{$1}++;
            push @status, [$1 + 0, $l];
        }
    }
    if (!defined $name) { return ({ name => undef, tmax => -1 }, ["$tag:name", "$tag:disk", "$tag:early"], []); }
    push @hard, "$tag:warning" if $warn;
    push @hard, "$tag:fatal" if $fatal;
    my $want = $arm eq 'F' ? 'r0551-bench-f' : 'r0551-bench-h';
    push @inv, "$tag:name" if $name ne $want;
    my $d = lc(defined $disk ? $disk : '');
    push @inv, "$tag:disk" if index($d, $title) < 0;
    push @inv, "$tag:dup" if $dups;
    my $maxt = -1; for my $s (@status) { $maxt = $s->[0] if $s->[0] > $maxt; }
    if ($arm eq 'F') {
        my %tk = map { $_ => 1 } @toks;
        my $res = 0; for my $x (@toks) { $res = 1 if (grep { $_ eq $x } @RESEARCH) || $x =~ /^cores-depth=/; }
        push @inv, "$tag:research" if $cores || $res;
        push @inv, "$tag:flags" unless $tk{'flip-core=on'} && $tk{'flip-cut=on'};
        push @inv, "$tag:early" if !@status || $maxt < $stop;
        for my $s (@status) {
            my $l = $s->[1]; my $bad = 0;
            for my $k ('throttled', 'ratio') { $bad = 1 unless defined field($l, $k); }
            if (!defined blk($l) && index($l, ' flip: refused') < 0 && index($l, ' flip: torn') < 0) { $bad = 1; }
            if ($bad) { push @inv, "$tag:fields"; last; }
        }
        for my $s (@status) { if ($s->[1] =~ /throttled=0x([0-9a-fA-F]+)/ && hex($1) != 0) { push @hard, "$tag:throttled"; last; } }
        push @hard, "$tag:refused" if grep { index($_->[1], ' flip: refused') >= 0 } @status;
        push @hard, "$tag:torn" if grep { index($_->[1], ' flip: torn') >= 0 } @status;
        push @hard, "$tag:ratio" if grep { my $r = numf($_->[1], 'ratio'); $_->[0] > 30 && defined field($_->[1], 'ratio') && (defined $r ? $r : 0) < 100 } @status;
        if (@status) {
            my $b = blk($status[-1][1]);
            if (defined $b) {
                for my $k (@ZERO) {
                    my $v = bint($b, $k);
                    if (!defined $v) { push @inv, "$tag:fields"; } elsif ($v != 0) { push @hard, "$tag:$k"; }
                }
            }
        }
    } else {
        push @inv, "$tag:banners" if $nban != 1;
        push @inv, "$tag:smpcores" unless $hsmp;
        push @inv, "$tag:id" if !defined $hid || $hid ne $id;
        push @inv, "$tag:research" if $hresearch;
        my $done = ($n == 4) ? ($maxt >= 205) : ($bh >= 3100 || $maxt >= 205);
        push @inv, "$tag:early" unless $done;
        push @inv, "$tag:nocmp" unless defined $cmpf{$n} && -e $cmpf{$n};
        push @inv, "$tag:nogram" unless defined $gramf{$n} && -e $gramf{$n};
    }
    my %u; my @iu = grep { !$u{$_}++ } @inv; my %u2; my @hu = grep { !$u2{$_}++ } @hard;
    return ({ name => $name, tmax => $maxt }, \@iu, \@hu);
}

# ---- the board Oracle of one H boot: -> (class, reason)
sub oracle_of {
    my $n = shift;
    my $o = slurp($cmpf{$n});
    return ('FAIL', 'no EXIT line') unless $o =~ /^EXIT ([0-9]+)\s*$/m;
    my $ex = $1;
    return ('FAIL', "EXIT $ex") if $ex != 0;
    my $f = ($o =~ /^PASS over ([0-9]+) fields/m) ? $1 + 0 : undef;
    return ('FAIL', 'fields') if !defined $f || $f < 3000;
    return ('FAIL', 'no BF line') unless $o =~ /^BF: ([0-9]+) lines equal, ([0-9]+) not compared$/m;
    my ($k, $u) = ($1 + 0, $2 + 0);
    return ('FAIL', 'BF') if $k < 1 || $u > 2;
    my $g = slurp($gramf{$n});
    my @fl = grep { index($_, '[FAIL]') >= 0 } split /\n/, $g;
    if (@fl) {
        my $okset = 0;
        if (@fl == 1 && $fl[0] =~ /a \[BF\] line not in the grammar: '(.*)'$/) {
            my $q = $1;
            if ($o =~ /^cut tail \(power-off\), not compared: [0-9]+ bytes, first characters '(.*)'$/m) { my $c = $1; $okset = 1 if length($c) && index($q, $c) == 0; }
        }
        return ('FAIL', 'grammar') unless $okset;
    }
    return ('NOT READ', 'range') if $n == 4 && $f < 4690;
    return ('PASS', "$f fields");
}

my (%f, @inv, @hard);
for my $n (1 .. 5) {
    my ($f, $i, $h) = inspect_cap($n);
    $f{$n} = $f;
    if (@$i && $rep{"R$n"}) { push @hard, "R$n:invalid-again"; } else { push @inv, @$i; }
    push @hard, @$h;
}
my %u; @inv = sort grep { !$u{$_}++ } @inv; my %u2; @hard = sort grep { !$u2{$_}++ } @hard;

my $worst = 'gone';
if ($have_st && !@missing) {
    my $cur = 0;
    for my $k (qw(sota_tearing capricorn_tearing wb13_tearing)) { for my $i (0 .. $#TEAR) { if ($TEAR[$i] eq $st{$k} && $i > $cur) { $cur = $i; } } }
    $worst = $TEAR[$cur];
}

my %orc;
for my $n (4, 5) {
    next unless defined $f{$n};
    next if grep { /^R$n:/ } (@inv, @hard);
    ($orc{$n}) = oracle_of($n);
}
my $anyfail = grep { $orc{$_} eq 'FAIL' } keys %orc;
my $anynr = grep { $orc{$_} eq 'NOT READ' } keys %orc;

my ($row, $outcome);
if (@hard) { ($row, $outcome) = (1, 'STOP'); }
elsif (@inv) { ($row, $outcome) = (0, 'INVALID'); }
elsif (!$have_st || @missing) { ($row, $outcome) = (2, 'NOT A PASS'); }
elsif ($anyfail) { ($row, $outcome) = (3, 'FAIL'); }
elsif ($anynr) { ($row, $outcome) = (3, 'NOT READ'); }
elsif ($st{capricorn_dash} eq 'there') { ($row, $outcome) = (4, 'FAIL'); }
elsif ($st{capricorn_dash} eq 'changed') { ($row, $outcome) = (4, 'PARTIAL'); }
elsif ($worst ne 'gone') { ($row, $outcome) = (5, 'STOP'); }
elsif ($st{picture_sound_usual} eq 'no' || $st{capricorn_otherwise_as_usual} eq 'no' || $st{sota_as_usual} eq 'no' || $st{wb13_as_usual} eq 'no'
       || $st{stutter_or_flashing_seen} eq 'yes' || $st{firmware_same} eq 'no') { ($row, $outcome) = (6, 'STOP'); }
else { ($row, $outcome) = (7, $st{lag_noticed} eq 'yes' ? 'PASS, REOPENED' : 'PASS'); }

(my $oc = $outcome) =~ s/ /_/g; $oc =~ s/,//g;
my $os = join(',', map { my $c = $orc{$_}; $c =~ s/ /_/g; "R$_:$c" } sort keys %orc);
print "OUTCOME = $outcome (row $row)\n";
printf "canonical: row=%d outcome=%s exit=%d oracle=%s invalid=%s hard=%s\n", $row, $oc, $EXIT{$outcome}, ($os ne '' ? $os : '-'), (@inv ? join(',', @inv) : '-'), (@hard ? join(',', @hard) : '-');
exit $EXIT{$outcome};
