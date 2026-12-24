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

## Notes (press SEL)

All 27 keys play single notes, each on the string a guitarist would likely use, six at once. Press harder into a held
key (F3 to C5) for vibrato. OCT- / OCT+ change the octave. ENV lets notes ring after you let go.

## Always

| Control | What it does |
| --- | --- |
| ALGO | Guitar: Jumbo, Parlor (both steel) or Nylon |
| K1 PLUCK | Where you pluck: by the bridge (thin) to by the neck (round) |
| K2 TONE | Soft thumb to hard pick |
| K3 SUSTAIN | Palm-muted at 0, natural at 70 |
| K4 ROOM | The room's echo |
| EDIT | Turns K1 and K2 into two volumes: K1 chords (strums and patterns), K2 notes (single strings, notes, MIDI). Press again for pluck and tone |
| HOME | Stops everything and damps the strings |
| SAVE | Keeps your settings (lit when something changed) |
| GLO | Shows the processor load |

MIDI: USB in and out, TRS in. Notes in play the guitar, with pitch bend and the sustain pedal. No Bluetooth in 0.1.

## Test

`test/sim.sh $PWD/test/basic.txt /tmp/out` runs the app in fm1-base's simulator. `test/measure.py` checks tuning.

MPL-2.0. Built on fm1-base (Charles Vestal) and felucca-bsp (Leo Kuroshita).
