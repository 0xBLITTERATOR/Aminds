#!/usr/bin/env python3
"""R0459 - generate tests/execution/valkyries_score.h, the event table the
music guest (tests/execution/valkyries.c) plays.

The piece: Richard Wagner, "Walkurenritt" (Die Walkure, Act 3 prelude,
fully orchestrated by March 1856) - public domain. What is below is this
project's own four-voice REDUCTION of its opening 30 seconds for Paula:

  AUD0 (LEFT)   the Valkyrie theme           16-sample sawtooth
  AUD3 (LEFT)   the strings' whirl           16-sample triangle, 16ths on chord tones
  AUD1 (RIGHT)  the theme, an octave lower   16-sample pulse
  AUD2 (RIGHT)  the bass, on the three beats 32-sample triangle

(Paula: channels 0 and 3 feed the left jack, 1 and 2 the right - AHRM
node00D9; the model's fixed sides, ADR-0046.)

TIME: 9/8, one eighth = 10 PAL frames (0.2 s; a dotted-quarter beat of 100
per minute). The guest counts frames by the beam, so 1500 frames = 30.0 s
of Amiga time exactly. The last half second fades out.

PITCH: period = round(3,546,895 / (samples_per_cycle * f)), f from
A4 = 440 Hz equal temperament; every period is checked against Paula's
floor of 124 colour clocks (AHRM, the audio chapter).

Usage: tools/valkyries_score.py > tests/execution/valkyries_score.h
"""
import sys

CCK_HZ = 3546895
FRAMES_PER_EIGHTH = 10
END_FRAME = 1500            # 30.0 s
FADE_FRAMES = 25            # the last 0.5 s
MIN_PERIOD = 124

NAMES = {'C': 0, 'C#': 1, 'D': 2, 'D#': 3, 'E': 4, 'F': 5, 'F#': 6,
         'G': 7, 'G#': 8, 'A': 9, 'A#': 10, 'B': 11}

def midi(name):
    n, octv = name[:-1], int(name[-1])
    return 12 * (octv + 1) + NAMES[n]

def period(note, samples):
    f = 440.0 * 2.0 ** ((note - 69) / 12.0)
    p = int(round(CCK_HZ / (samples * f)))
    assert MIN_PERIOD <= p <= 65535, (note, samples, p)
    return p

# The theme (Wagner's melody, B minor, 9/8): (onset in eighths, note,
# duration in eighths). Onset 8 is the pickup to bar 1.
THEME = [
    (8, 'F#4', .5), (9, 'B4', 1.5), (10.5, 'F#4', .25), (11, 'B4', .5), (12, 'D5', 3), (15, 'B4', 3),
    (18, 'D5', 1.5), (19.5, 'B4', .25), (20, 'D5', .5), (21, 'F#5', 3), (24, 'D5', 3),
    (27, 'F#5', 1.5), (28.5, 'D5', .25), (29, 'F#5', .5), (30, 'A5', 3), (33, 'A4', 3),
    (36, 'D5', 1.5), (37.5, 'A4', .25), (38, 'D5', .5), (39, 'F#5', 12),
    (71, 'A4', 1), (72, 'D5', 1.5), (73.5, 'A4', .25), (74, 'D5', .5), (75, 'F#5', 3), (78, 'D5', 3),
    (81, 'F#5', 1.5), (82.5, 'D5', .25), (83, 'F#5', .5), (84, 'A5', 3), (87, 'F#5', 3),
    (90, 'A5', 1.5), (91.5, 'F#5', .25), (92, 'A5', .5), (93, 'C#6', 3), (96, 'C#5', 3),
    (99, 'F#5', 1.5), (100.5, 'C#5', .25), (101, 'F#5', .5), (102, 'A#5', 25),
    (134, 'F#4', .5), (135, 'G4', 1.5), (136.5, 'E4', .25), (137, 'G4', .5), (138, 'B4', 4),
    (143, 'F#5', 1), (144, 'G5', 1.5), (145.5, 'E5', .25), (146, 'G5', .5), (147, 'B5', 4),
]

# The harmony, one chord per 9/8 bar (bar k starts at eighth 9k; bar 0 is
# the introduction): (root name for the bass, chord tones for the whirl).
CHORD = {
    'Bm': ('B2', ['B4', 'D5', 'F#5']),
    'D':  ('D3', ['D5', 'F#5', 'A5']),
    'F#m': ('F#3', ['F#4', 'A4', 'C#5']),
    'F#': ('F#3', ['F#4', 'A#4', 'C#5']),
    'Em': ('E3', ['E5', 'G5', 'B5']),
}
BARS = ['Bm', 'Bm', 'Bm', 'D', 'D', 'D', 'D', 'D', 'D', 'D', 'F#m', 'F#', 'F#', 'F#', 'F#', 'Em', 'Em']

# Paula channel -> (samples per cycle, volume)
AUD0, AUD1, AUD2, AUD3 = 0, 1, 2, 3
SAMPLES = {AUD0: 16, AUD1: 16, AUD2: 32, AUD3: 16}
VOLUME = {AUD0: 56, AUD1: 36, AUD2: 44, AUD3: 18}

events = []   # (frame, channel, note or None, volume)

def note_on(frame, ch, note, vol=None):
    if frame < END_FRAME:
        events.append((frame, ch, note, VOLUME[ch] if vol is None else vol))

def note_off(frame, ch):
    if frame < END_FRAME:
        events.append((frame, ch, None, 0))

def voice(ch, notes, transpose=0):
    """notes: (onset_eighth, name, dur_eighth) - a note sounds from its
    onset for its duration, and always releases one frame before the next
    onset on the same channel, so repeated notes are re-articulated."""
    for i, (on, name, dur) in enumerate(notes):
        f0 = int(round(on * FRAMES_PER_EIGHTH))
        f1 = f0 + max(2, int(dur * FRAMES_PER_EIGHTH))
        if i + 1 < len(notes):
            f1 = min(f1, int(round(notes[i + 1][0] * FRAMES_PER_EIGHTH)) - 1)
        note_on(f0, ch, midi(name) + transpose)
        note_off(f1, ch)

voice(AUD0, THEME)
voice(AUD1, THEME, transpose=-12)

# The bass: root, fifth, root on the three dotted-quarter beats of each bar.
bass = []
for k, c in enumerate(BARS):
    root = CHORD[c][0]
    for b, iv in enumerate((0, 7, 0)):
        bass.append((9 * k + 3 * b, root, 3, iv))
for i, (on, root, dur, iv) in enumerate(bass):
    f0 = on * FRAMES_PER_EIGHTH
    note_on(f0, AUD2, midi(root) + iv)
    note_off(f0 + dur * FRAMES_PER_EIGHTH - 2, AUD2)

# The whirl: six sixteenths per beat, up and down the chord.
for k, c in enumerate(BARS):
    t = CHORD[c][1]
    pattern = [t[0], t[1], t[2], None, t[2], t[1]]
    for b in range(3):
        for s, name in enumerate(pattern):
            f0 = (9 * k + 3 * b) * FRAMES_PER_EIGHTH + s * 5
            n = midi(t[0]) + 12 if name is None else midi(name)
            note_on(f0, AUD3, n)
            note_off(f0 + 4, AUD3)

events.sort(key=lambda e: (e[0], e[2] is not None, e[1]))

out = sys.stdout
out.write('''/*
 * valkyries_score.h -- GENERATED by tools/valkyries_score.py. Do not edit.
 *
 * R0459: Wagner, "Walkurenritt" (1856, public domain) - the project's own
 * four-voice reduction of the opening 30 s. One event per word triple:
 *   frame (1/50 s from the start), channel << 8 | volume, period (0 = off).
 */
#ifndef VALKYRIES_SCORE_H
#define VALKYRIES_SCORE_H

#define VALK_END_FRAME   %du
#define VALK_FADE_FRAMES %du
#define VALK_EVENTS      %du

static const unsigned short k_valk_events[VALK_EVENTS * 3u] = {
''' % (END_FRAME, FADE_FRAMES, len(events)))
for fr, ch, note, vol in events:
    p = 0 if note is None else period(note, SAMPLES[ch])
    out.write('    %u, 0x%04X, %u,\n' % (fr, (ch << 8) | vol, p))
out.write('};\n\n#endif\n')
print('valkyries_score: %d events, %d frames' % (len(events), END_FRAME), file=sys.stderr)
