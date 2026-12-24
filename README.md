# Acoustic Guitar for the M-VAVE FM-1

Six modelled strings on a modelled guitar body. Nothing is sampled. Version 0.1: tested in the simulator only, not yet
on an FM-1.

## Build and install

    ./build.sh          # or: BASE=/path/to/fm1-base ./build.sh

The package lands in `builds/`. Install it as you install your other firmwares, and keep your stock V15 backup.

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
| Black keys above F4 | The chord's kind: F# m, G# 7, A# maj7, C# m7, D# sus4, F# (top) sus2. Press it again for major |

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
| FX | Remove the selected chord. Hold for a second: clear the list |
| K3 | Click (metronome) volume, off at 0. The count-in always clicks |
| K4 | Which of the eight lists |
| PRESET / SELECT / OCT | The list's own pattern, tempo and capo |
| PLAY / HOME | Play or stop / stop and damp |
| SAVE | Keeps all eight lists |

Up to 32 chords a list. Stop it to change its chords; tempo, pattern, click and tone can change while it plays. With the
WALTZ pattern a bar is three beats. List 1 starts as Am, F, G. SEQ again goes back to chords.

## Notes (press SEL)

All 27 keys play single notes, each on the string a guitarist would likely use, six at once. Press harder into a held
key (F3 to C5) for vibrato. OCT- / OCT+ change the octave. ENV lets notes ring after you let go.

## Effects (press FX, in chords or notes)

The four knobs become effects; press FX again for the sound. All start off, and one that is off uses no processor time.

| Knob | Effect |
| --- | --- |
| K1 CHORUS | Wider and shimmering |
| K2 ECHO | Repeats a dotted eighth apart, in time with the tempo |
| K3 REVERB | A large hall |
| K4 EQ | Left warm, right bright and thin; the middle is flat. Bright leaves room for another guitar over a chord list |

They stay on in the chord list, where FX removes a chord instead: set them before you press SEQ.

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

MIDI: USB in and out, TRS in. Notes in play the guitar, with pitch bend and the sustain pedal. No Bluetooth in 0.1.

## Test

`test/sim.sh $PWD/test/basic.txt /tmp/out` runs the app in fm1-base's simulator. `test/measure.py` checks tuning.

MPL-2.0. Built on fm1-base (Charles Vestal) and felucca-bsp (Leo Kuroshita).
