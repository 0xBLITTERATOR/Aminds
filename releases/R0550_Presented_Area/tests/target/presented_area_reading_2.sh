#!/usr/bin/env bash
#
# presented_area_reading_2.sh - R0550 (ADR-0058 A3; specs/presented_area.md section 8): THE SECOND READER of the presented-area sitting's rule. A Perl program
# that shares no code with presented_area_reading.py: not R0543's capture reader (it strips picocom's text and the cut tail itself, in the plainest way),
# not the checks, not the rows. It prints ONE line, `canonical: row=.. outcome=.. exit=.. kbd=.. invalid=.. hard=..`, which the first reader's --selftest
# compares with its own on every case; at the sitting both are run side by side on the real captures. It does not run the grammar checkers (they are shared
# scripts, not logic: the first reader runs them); --no-grammar is accepted and ignored.
# Usage: bash presented_area_reading_2.sh [--statement F] [--repeated P1,P4] [--p-name NAME] [--no-grammar] --p1 CAP --p2 CAP --p3 CAP --p4 CAP --p5 CAP
# Exit codes as the first reader's (0 PASS, 5 PASS REOPENED, 3 STOP, 4 PARTIAL, 6 NOT WIDENED, 7 NOT A PASS, 1 INVALID, 2 usage).
set -u
command -v perl >/dev/null || { echo "perl not found"; exit 2; }
exec perl -x "$0" "$@"
exit 2
#!perl
use strict;
use warnings;

my %BOOT = (1 => ['state of the art', 260, 'P'], 2 => ['capricorn one', 250, 'P'], 3 => ['wb13', 200, 'P'], 4 => ['state of the art', 180, 'P'], 5 => ['state of the art', 180, 'C']);
my @LOSS = qw(uart_rx_overruns kbd_seq_gaps kbd_bad_sync kbd_bad_frame in_refused);
my @TEAR = qw(gone less as-before worse);
my %ENUM = (capricorn_p_whole => [qw(yes no)], sota_more_border => [qw(yes no indistinct)], wb13_centred => [qw(yes no)], right_strip => [qw(none thin obvious)],
            sota_tearing => [@TEAR], capricorn_tearing => [@TEAR], wb13_tearing => [@TEAR], picture_sound_usual => [qw(yes no)],
            stutter_or_flashing_seen => [qw(yes no)], lag_noticed => [qw(yes no)], firmware_same => [qw(yes no)]);
my @RESEARCH = qw(smp-fault-test=on smp-bar=on board-hash=on cores-k=on cores-fw=on line-profile=on);
my %EXIT = ('PASS' => 0, 'PASS, REOPENED' => 5, 'STOP' => 3, 'PARTIAL' => 4, 'NOT WIDENED' => 6, 'NOT A PASS' => 7, 'INVALID' => 1);

sub usage { print "usage error: $_[0]\n"; exit 2; }

my (%path, $stmt, %rep, $pname);
$pname = 'r0550-bench-p';
my @a = @ARGV;
while (@a) {
    my $x = shift @a;
    if ($x =~ /^--p([1-5])$/) { $path{$1} = shift @a; }
    elsif ($x eq '--statement') { $stmt = shift @a; }
    elsif ($x eq '--repeated') { my $v = shift @a; for my $r (split /,/, $v) { $r =~ s/^\s+|\s+$//g; next if $r eq ''; usage("--repeated") unless $r =~ /^P[1-5]$/; $rep{$r} = 1; } }
    elsif ($x eq '--p-name') { $pname = shift @a; }
    elsif ($x eq '--no-grammar') { }
    else { usage("unknown argument $x"); }
}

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
    for my $k (sort keys %ENUM) {
        next unless exists $st{$k};
        usage("statement $k has a value outside its words") unless grep { $_ eq $st{$k} } @{$ENUM{$k}};
    }
    # Amendment B1 (spec 8.B1), written independently: the one optional key
    usage("statement wb13_border_bands has a value outside its words") if exists $st{wb13_border_bands} && $st{wb13_border_bands} !~ /^(?:yes|no)$/;
    @missing = grep { !exists $st{$_} } keys %ENUM;
}

# ---- one capture
sub inspect_cap {
    my $n = shift;
    my ($title, $stop, $role) = @{$BOOT{$n}};
    my $tag = "P$n";
    my (@inv, @hard);
    my $p = $path{$n};
    return (undef, ["$tag:missing"], []) unless defined $p && -e $p;
    my $t = slurp($p);
    return (undef, ["$tag:missing"], []) unless defined $t;
    my @lines = split /\n/, $t, -1;
    pop @lines;                                   # the text after the last newline: empty, or the cut tail (not read)
    my ($name, $cfg, $disk, @toks, $cores, $warn, $fatal);
    my (@status, %seen, $dups, $boot);
    $dups = 0; $warn = 0; $fatal = 0; $cores = 0;
    for my $l (@lines) {
        if (!defined $name) {
            if ($l =~ /^=== Aminds IMAGE: (\S+) \[([^\]]*)\]/) {
                $name = $1; $cfg = $2;
                my $c = $cfg;
                if ($c =~ s/(?:^| )disk=(.*)$//) { $disk = $1; }
                @toks = split ' ', $c;
            }
            next;
        }
        $warn++ if index($l, 'WARNING') >= 0;
        $fatal++ if index($l, 'FATAL') >= 0 || index($l, '[FAIL]') >= 0;
        $cores = 1 if index($l, ' cores: kind=') >= 0;
        if ($l =~ /^\[R0449 KS\] t=(\d+)s /) {
            $dups++ if $seen{$1}++;
            push @status, [$1 + 0, $l];
        }
        if (!defined $boot && $l =~ /^\[R0550\] presented area: (\d+) x (\d+)(.*)$/) {
            $boot = [$1 + 0, $2 + 0, (index($3, 'standard window only') >= 0 ? 1 : 0)];
        }
    }
    if (!defined $name) { return ({ name => undef }, ["$tag:name", "$tag:disk", "$tag:early", ($role eq 'P' ? ("$tag:flags", "$tag:noboot") : ()), ($n >= 4 ? "$tag:kbdvalid" : ())], []); }
    push @hard, "$tag:warning" if $warn;
    push @hard, "$tag:fatal" if $fatal;
    my $want = $role eq 'P' ? $pname : 'r0549-bench-f';
    push @inv, "$tag:name" if $name ne $want;
    my $d = lc(defined $disk ? $disk : '');
    push @inv, "$tag:disk" if index($d, $title) < 0;
    push @inv, "$tag:dup" if $dups;
    my %tk = map { $_ => 1 } @toks;
    my $res = 0; for my $x (@toks) { $res = 1 if (grep { $_ eq $x } @RESEARCH) || $x =~ /^cores-depth=/; }
    push @inv, "$tag:research" if $cores || $res;
    push @inv, "$tag:flags" if $role eq 'P' && !($tk{'flip-core=on'} && $tk{'flip-cut=on'});
    my $maxt = -1; for my $s (@status) { $maxt = $s->[0] if $s->[0] > $maxt; }
    push @inv, "$tag:early" if !@status || $maxt < $stop;
    for my $s (@status) {
        my $l = $s->[1]; my $bad = 0;
        for my $k ('throttled', 'ratio', 'kbd_present', 'kbd_packets', @LOSS) { $bad = 1 unless defined field($l, $k); }
        if ($n <= 3 && !defined blk($l) && index($l, ' flip: refused') < 0 && index($l, ' flip: torn') < 0) { $bad = 1; }
        if ($bad) { push @inv, "$tag:fields"; last; }
    }
    if ($role eq 'P' && !defined $boot) { push @inv, "$tag:noboot"; }
    if ($n <= 3) {
        for my $s (@status) { if ($s->[1] =~ /throttled=0x([0-9a-fA-F]+)/ && hex($1) != 0) { push @hard, "$tag:throttled"; last; } }
        push @hard, "$tag:refused" if grep { index($_->[1], ' flip: refused') >= 0 } @status;
        push @hard, "$tag:torn" if grep { index($_->[1], ' flip: torn') >= 0 } @status;
        push @hard, "$tag:ratio" if grep { my $r = numf($_->[1], 'ratio'); $_->[0] > 30 && defined field($_->[1], 'ratio') && (defined $r ? $r : 0) < 100 } @status;
        if (@status) {
            my $b = blk($status[-1][1]);
            if (defined $b) {
                for my $k (qw(fstall fmis mix)) {
                    my $v = bint($b, $k);
                    if (!defined $v) { push @inv, "$tag:fields"; } elsif ($v != 0) { push @hard, "$tag:$k"; }
                }
            }
        }
    }
    my $nn;
    if (@status && defined blk($status[0][1])) { $nn = bint(blk($status[0][1]), 'n'); }
    my %loss;
    if ($n >= 4) {
        # Amendment K1 (spec 8.K1), written independently: kbd_present not read; rest = the 5 s windows ending at 10, 15, 20; a movement window
        # (ending 25..170) is one whose rise times 10 exceeds the highest rest rise times 11; the loss is the rise from t=20 to the last line at or before t=170
        my %pk; my %ln; for my $s (@status) { $pk{$s->[0]} = numf($s->[1], 'kbd_packets'); $ln{$s->[0]} = $s->[1]; }
        my @rest; for my $e (10, 15, 20) { push @rest, $pk{$e} - $pk{$e - 5} if defined $pk{$e} && defined $pk{$e - 5}; }
        my $w = 0;
        if (@rest == 3) {
            my $top = $rest[0]; for my $r (@rest) { $top = $r if $r > $top; }
            for my $tt (keys %pk) { $w++ if $tt - 5 >= 20 && $tt <= 170 && defined $pk{$tt - 5} && defined $pk{$tt} && 10 * ($pk{$tt} - $pk{$tt - 5}) > 11 * $top; }
        }
        my $endt; for my $tt (keys %ln) { $endt = $tt if $tt <= 170 && (!defined $endt || $tt > $endt); }
        push @inv, "$tag:kbdvalid" if @rest != 3 || $w < 8 || !defined $ln{20} || !defined $endt || $endt < 170;
        my $l0 = defined $ln{20} ? $ln{20} : ''; my $l1 = defined $endt ? $ln{$endt} : '';
        for my $k (@LOSS) { my $a = numf($l1, $k); my $b = numf($l0, $k); $loss{$k} = (defined $a ? $a : 0) - (defined $b ? $b : 0); }
    }
    my %u; my @iu = grep { !$u{$_}++ } @inv; my %u2; my @hu = grep { !$u2{$_}++ } @hard;
    return ({ name => $name, boot => $boot, n => $nn, loss => \%loss }, \@iu, \@hu);
}

my (%f, @inv, @hard);
for my $n (1 .. 5) {
    my ($f, $i, $h) = inspect_cap($n);
    $f{$n} = $f;
    if (@$i && $rep{"P$n"}) { push @hard, "P$n:invalid-again"; } else { push @inv, @$i; }
    push @hard, @$h;
}
my %u; @inv = sort grep { !$u{$_}++ } @inv; my %u2; @hard = sort grep { !$u2{$_}++ } @hard;

my $worst = 'gone';
if ($have_st && !@missing) { for my $k (qw(sota_tearing capricorn_tearing wb13_tearing)) { for my $i (0 .. $#TEAR) { if ($TEAR[$i] eq $st{$k}) { my $cur = 0; for my $j (0 .. $#TEAR) { $cur = $j if $TEAR[$j] eq $worst; } $worst = $TEAR[$i] if $i > $cur; } } } }

my $notwide = 0;
for my $n (1 .. 4) {
    my $x = $f{$n}; next unless defined $x && defined $x->{boot};
    my $b = $x->{boot};
    $notwide = 1 if $b->[0] != 672 || $b->[1] != 512 || $b->[2] || !defined $x->{n} || $x->{n} != 5;
}

my $kbd = 'not-read';
if (defined $f{4} && defined $f{5} && defined $f{4}{name} && defined $f{5}{name} && !grep { /^P[45]:/ } @inv) {
    my ($a4, $b5) = ($f{4}{loss}, $f{5}{loss});
    my $z5 = !grep { $b5->{$_} > 0 } @LOSS;
    if ($z5) { $kbd = (grep { $a4->{$_} > 0 } @LOSS) ? ($f{4}{name} eq 'r0550-bench-p' ? 'stop-r0550' : 'stop-image') : 'none-seen'; }
    elsif (grep { $a4->{$_} > $b5->{$_} } @LOSS) { $kbd = 'partial'; }
    else { $kbd = 'pre-exists'; }
}

my ($row, $outcome);
if (@hard) { ($row, $outcome) = (1, 'STOP'); }
elsif (@inv) { ($row, $outcome) = (0, 'INVALID'); }
elsif ($notwide) { ($row, $outcome) = (2, 'NOT WIDENED'); }
elsif (!$have_st || @missing) { ($row, $outcome) = (3, 'NOT A PASS'); }
elsif ($worst ne 'gone') { ($row, $outcome) = (4, 'STOP'); }
elsif ($st{picture_sound_usual} eq 'no' || $st{stutter_or_flashing_seen} eq 'yes' || $st{firmware_same} eq 'no') { ($row, $outcome) = (5, 'STOP'); }
elsif ($kbd =~ /^stop/) { ($row, $outcome) = (6, 'STOP'); }
elsif ($kbd eq 'partial') { ($row, $outcome) = (6, 'PARTIAL'); }
elsif ($st{capricorn_p_whole} eq 'no' || $st{wb13_centred} eq 'no' || $st{sota_more_border} eq 'no' || $st{right_strip} eq 'obvious'
       || ($st{sota_more_border} eq 'indistinct' && (!exists $st{wb13_border_bands} || $st{wb13_border_bands} ne 'yes'))) { ($row, $outcome) = (7, 'PARTIAL'); }
else { ($row, $outcome) = (8, $st{lag_noticed} eq 'yes' ? 'PASS, REOPENED' : 'PASS'); }

(my $oc = $outcome) =~ s/ /_/g; $oc =~ s/,//g;
print "OUTCOME = $outcome (row $row)\n";
printf "canonical: row=%d outcome=%s exit=%d kbd=%s invalid=%s hard=%s\n", $row, $oc, $EXIT{$outcome}, $kbd, (@inv ? join(',', @inv) : '-'), (@hard ? join(',', @hard) : '-');
exit $EXIT{$outcome};
