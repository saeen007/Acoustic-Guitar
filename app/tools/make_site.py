#!/usr/bin/env python3
"""docs/play (GitHub Pages): fm1-base's browser emulator with this firmware in it (tools/build.py acoustic-guitar --web).
index.html and cheatsheet.html are written by hand.
Usage, from the repository's root: python3 app/tools/make_site.py [path/to/fm1-base/acoustic-guitar]"""
import re, shutil, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
APP = Path(sys.argv[1]) if len(sys.argv) > 1 else Path.home() / "fm1-base" / "acoustic-guitar"
EMU, FM1, OUT = APP / "build" / "emu", APP.parent, ROOT / "docs" / "play"

CSS = """
:root, :root[data-theme], :root:not([data-theme="light"]) { --ground: #14100D; --ink: #F8ECD4; --muted: #B7A48C; --rule: #3A2C22;
        --accent: #FFB048; --teal: #FFB048; --card: #1E1712; --bad: #FF6A4A; --focus: #FFB048; color-scheme: dark;
        --panel-lit: #FFB048; --panel-lit-ink: #14100D; --panel-lit-white: #FFB048; --panel-lit-black: #FF9A28;
        --panel-dim: #6B4A22; --panel-dim-white: #C9AE84; --panel-dim-black: #6B4A22; }
header nav { display: flex; flex-wrap: wrap; gap: 6px 18px; margin-top: 6px; }
header nav a, .how a { color: var(--accent); }
.how { max-width: 66ch; margin: 18px 0; } .how h2 { font-size: 1.15rem; margin: 18px 0 4px; } .how li { margin: 5px 0; }
"""
HEADER = """<header>
  <h1>Acoustic Guitar</h1>
  <p>The real firmware, running in your browser. Press Switch on, then press a chord key: the lowest 12 keys are chords.</p>
  <nav><a href="../">About</a><a href="../cheatsheet.html">Cheat sheet</a><a href="https://github.com/saeen007/Acoustic-Guitar">Source</a></nav>
</header>"""
HOW = """<section class="how"><h2>Four things to try</h2><ol>
  <li><strong>Strum:</strong> press G, C and D on the low keys. Then press PLAY and keep changing chords.</li>
  <li><strong>Jam:</strong> press HOME, then SEQ, then PLAY. The chords loop. Press ENV and turn KNOB 1 for drums.</li>
  <li><strong>Find chords:</strong> press HOME, then LFO. The circle shows the seven chords of a key. Every lit key fits.</li>
  <li><strong>Solo:</strong> with LFO on, turn KNOB 2 for the scale and KNOB 3 right to see it on a guitar neck.</li>
</ol>
<p>Drag a knob up or down, or scroll over it. HOME stops everything. Headphones sound best.</p></section>
</main>"""

if not (EMU / "app.wasm").exists():
    raise SystemExit(f"no emulator build in {EMU}: run tools/build.py acoustic-guitar --web in fm1-base first")
(OUT / "fonts").mkdir(parents=True, exist_ok=True)
for f in ["app.js", "app.wasm", "app_worklet.js", "worklet.js"]:
    shutil.copyfile(EMU / f, OUT / f)
shutil.copytree(EMU / "parts", OUT / "parts", dirs_exist_ok=True)
for f in (FM1 / "web" / "fonts").glob("*"):
    shutil.copyfile(f, OUT / "fonts" / f.name)
s = (EMU / "index.html").read_text()
s = s.replace("</style>", CSS + "</style>", 1).replace('href="../fonts/fonts.css"', 'href="fonts/fonts.css"')
s = re.sub(r"<title>[^<]*</title>", "<title>Acoustic Guitar for the FM-1 - play in your browser</title>", s, count=1)
s, n = re.subn(r"<header>\s*<h1>[^<]*</h1>\s*</header>", HEADER, s, count=1)
assert n == 1 and s.count("</main>") == 1
s = s.replace("</main>", HOW).replace("ACOUSTIC-GUITAR", "Acoustic Guitar").replace("ACOUSTIC GUITAR", "Acoustic Guitar")
(OUT / "index.html").write_text(s)
(ROOT / "docs" / ".nojekyll").touch()
print("docs/play")
