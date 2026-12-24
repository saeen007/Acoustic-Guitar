# Acoustic Guitar for the M-VAVE FM-1

![The start screen](docs/card.png)

Turns the FM-1 pocket synth into an acoustic guitar, and into a band to practise your own guitar with. Six strings and a
wooden body, modelled in code; nothing is sampled. By Junaid Syed.

**[Play it in your browser](https://saeen007.github.io/Acoustic-Guitar/play/)** ·
**[Watch the video](https://saeen007.github.io/Acoustic-Guitar/)** ·
**[Get the firmware](https://github.com/saeen007/Acoustic-Guitar/releases/latest)** ·
**[Cheat sheet](https://saeen007.github.io/Acoustic-Guitar/cheatsheet.html)**

## Install

Back up what you have, samples included. Download the `.fwsc` file from the latest release and install it with the FM-1
updater, like any other firmware, at your own risk. It doesn't read other firmwares' projects or samples.

## At power-on

![The camp fire](docs/img/campfire.png)

A camp fire burns for about five seconds while the guitar plays a short phrase. Press any key, button or knob to skip it;
a key you press plays at once.

## Chords (after the camp fire)

| Keys | What they do |
| --- | --- |
| F3 to E4, the lower 12 | Pick the chord: F key = F, G key = G and so on. The key strums it too, harder when you hit it harder |
| F4 G4 A4 B4 C5 D5 | The six strings, low E to high e. Lit: the ones this chord uses. Dark: silent in this chord |
| E5 / F5 / G5 | Strum down / strum up / muted chuck |
| Black keys above F4 | The chord's kind: F# m, G# 7, A# maj7, C# m7, D# sus4, F# (top) sus2. Press it again for major. Diminished chords come from the key circle (LFO) |

Each root remembers its kind. They start as the ones used most: Em, Am, Bm, F#m, C#m and Abm are minor, the rest major.

| Control | What it does |
| --- | --- |
| PLAY | Runs the strumming pattern; change chords over it |
| PRESET / SELECT | Pattern / tempo |
| ARP | Whether a chord key strums (lit) or only changes the chord |
| OCT- / OCT+ | Capo, 0 to 7 |

Patterns: Folk, Ballad, Rock, Country, Waltz, Chuck, Travis, Arpeggio, Bass+Arp. The bottom row of the screen shows the
pattern: arrow down or up for a strum, x for a chuck, dot for a picked string; amber marks are the accents.

## Chord list: a backing guitar to practise with (press SEQ)

![Playing a list](docs/img/list-play.png)

Make a list of chords, say how long each lasts, press PLAY, and play your own guitar over it. It counts in one bar, then
loops until you stop it. The screen shows the chord now, its beats, and what comes next.

| Control | What it does in the list |
| --- | --- |
| F3 to E4 | Add a chord after the selected one |
| Black keys above F4 | Change the selected chord's kind |
| K1 / K2 | Select a chord / how long it lasts: half a bar, or 1 to 8 bars |
| REC | Remove the selected chord. Hold for a second: clear the list |
| K3 | Click (metronome) volume, off at 0. The count-in always clicks |
| K4 | Which of the eight lists |
| PRESET / SELECT / OCT | The list's own pattern, tempo and capo |
| PLAY / HOME | Play or stop / stop and damp |
| SAVE | Keeps all eight lists |

Up to 32 chords a list. Stop it to change its chords; tempo, pattern, click and tone can change while it plays. With the
WALTZ pattern a bar is three beats. List 1 starts as Am, F, G. SEQ again goes back to chords.

## Notes (press SEL)

All 27 keys play single notes, each on the string a guitarist would likely use, six at once. Press harder into a held
key (F3 to C5) for vibrato. OCT- / OCT+ change the octave. ARP lets notes ring after you let go.

## Keys and scales (press LFO, in any mode)

![The circle](docs/img/circle.png) ![A scale on the neck](docs/img/solo.png)

Pick a key note and a scale. The circle shows the chords that go with it, numbered from the key note, with their types:
majors outside, minors inside, the diminished one in the middle. The chord in hand is white. Their keys light up on the
keyboard and each gives the right type by itself, so any lit key sounds right, in the chord list too. In NOTES the
scale's own notes light up instead.

| Knob | What it does |
| --- | --- |
| K1 KEY | The key note, moving round the circle: C, G, D, A and so on |
| K2 SCALE | Major, Minor, Minor pentatonic, Blues, Major pentatonic, Dorian, Mixolydian, Harmonic minor, Lydian, Phrygian |
| K3 SHOW | Left the circle, right the scale on a guitar neck |

On the neck the key note is orange, the other notes of the chord in hand are white, and the rest of the scale is brown.
While a chord list plays, the neck follows it: the chord now, its beats, what comes next, and which notes to land on. If
the list has a capo, put one on your guitar at the same fret.

The pentatonics and the blues scale go with the chords of the minor or major scale they come from. Harmonic minor lights
six chords: its third is augmented, which this guitar does not play. A black key above F4 still changes the chord in hand.
LFO again brings your own chord types back.

## Drums (press ENV, in any mode)

They play with PLAY, along with the strumming or the chord list.

| Knob | What it does |
| --- | --- |
| K1 DRUMS | Off, Soft, Pop, Rock, Shuffle, Country, Funk |
| K2 VOLUME | The drums' own volume |
| K3 SWING | Straight to a full shuffle, for the guitar and the drums. The Shuffle groove always swings |
| K4 FILLS | A fill at the end of every fourth bar |

For drums alone, press EDIT and turn the chords' volume (K1) down. With the WALTZ pattern they play in three.

## Effects (press FX, in any mode)

The four knobs become effects; press FX again for the usual ones. All start off, and one that is off uses no processor time.

| Knob | Effect |
| --- | --- |
| K1 CHORUS | Wider and shimmering |
| K2 ECHO | Repeats a dotted eighth apart, in time with the tempo |
| K3 REVERB | A large hall |
| K4 EQ | Left warm, right bright and thin; the middle is flat. Bright leaves room for another guitar over a chord list |

They can be turned while a chord list plays.

## Always

| Control | What it does |
| --- | --- |
| ALGO | Guitar: Jumbo, Parlor (both steel) or Nylon |
| K1 PLUCK | Where you pluck: by the bridge (thin) to by the neck (round) |
| K2 TONE | Soft thumb to hard pick |
| K3 SUSTAIN | Palm-muted at 0, natural at 70 |
| K4 ROOM | The small room round the guitar |
| EDIT | Turns K1 and K2 into two volumes: K1 chords (strums and patterns), K2 notes (single strings, notes, MIDI). Press again for pluck and tone |
| HOME | Stops everything and damps the strings |
| SAVE | Keeps your settings (lit when something changed) |
| GLO | Shows the processor load |

MIDI: USB in and out, TRS in. Notes in play the guitar, with pitch bend and the sustain pedal. No Bluetooth.

## Build

    ./build.sh          # a test build into builds/; BASE=/path/to/fm1-base if it is not in ~/fm1-base

The browser version: `python3 tools/build.py acoustic-guitar --web` in fm1-base, then `python3 app/tools/make_site.py` here.

## Test

`test/sim.sh $PWD/test/basic.txt /tmp/out` runs the app in fm1-base's simulator. `test/measure.py` checks tuning.

MPL-2.0. Built on fm1-base (Charles Vestal) and felucca-bsp (Leo Kuroshita).
