# CoralFlower

**Your M-VAVE FM-1, made for chords.** CoralFlower is free firmware for the FM-1. Press a chord key, and every note
you play becomes a whole chord, with a bass underneath. While you play, a pixel flower grows from your chords.

CoralFlower is inspired by the Telepathic Instruments Orchid. Its controls are redesigned for the FM-1's keys and
buttons, because every instrument is played differently.

<p align="center"><img src="docs/images/grow.gif" width="480" alt="A pink pixel flower growing and changing as chords are played"></p>

<p align="center">
  <a href="https://ficusficusov.github.io/CoralFlower/play/"><b>Play it in your browser</b></a> ·
  <a href="https://ficusficusov.github.io/CoralFlower/"><b>Install it on your FM-1</b></a> ·
  <a href="https://github.com/FicusFicusov/CoralFlower/releases"><b>Releases</b></a>
</p>

## Custom Edition

This is a modified copy of CoralFlower 8.1 (changed in December 2026, under the same GPL-3.0). What is different:

- **Keys:** press HOME on the main screen and the keys are a plain chromatic keyboard, with no scale and no chord
  buttons; press it again for chords. In Keys, HOME's knobs are sustain, velocity, release and glide. SUSTAIN is a
  pedal: Off, Half (a short ring) or On (up to six seconds, or until you turn it off). It needs a polyphonic sound.
  (With a Biotron connected, HOME switches its role as before, once you are back in chords.)
- **BLOOM** on ALGORITHM: right, the sound opens into a huge room with echoes and a wide chorus, and the flower with
  it; left, it closes and darkens. In the middle your effects are as you set them.
- **Bloom, Tide and Echo together:** a turn of ALGORITHM shows them side by side. While they are up, OCT- and OCT+
  pick which one ALGORITHM turns: Bloom, Tide (slow or fast movement), Echo (long or short) or All. Each stays where
  you leave it, so they sound together. Echo clicks to note values (1/32, 1/16T and 1/16 to the left; 1/8, 1/8 dotted
  and 1/4 to the right) and follows the tempo; a mark in the panel shows which one it is on.
- **Which chord is it?** Press SEL twice (once in Keys). The keys are a piano: press notes and the screen names the
  chord they make, with each note's degree and the chord's other name if it has one. Press a note again to take it
  out; SELECT clears. The other way round, the knobs ask for a chord (ROOT, TYPE, ADD, INV) and its keys light up. It
  is only a help: your chord buttons stay as they are. In Keys, HOME names the chords you play too.
- **ALGORITHM can be something else** in GLO > Layout > ALGO: Theme, Color, Backdrop or Tempo.
- **Drone:** hold HOME on the main screen for a player that keeps itself going. PLAY starts and stops it; a key adds a
  note or takes it away, up to four. PRESETS turns through ten scenes, a sound and a picture together; REC rolls the
  dice; GLO shows the help. SELECT turns the knobs' pages:
  - *Play:* TONE, MOTION (how it breathes), WANDER (how often it changes a note or sings), LEVEL.
  - *Chords:* CHORD, SOUND (six), JOURNEY (it travels to other chords by itself: Slow, Medium, Fast; Follow goes along
    with the chords you play on HOME), PULSE (it beats with the tempo).
  - *Sound:* WIDE, SUB (an octave below), WIND, SPARKS (how loud it sings).
  - *Picture:* LOOK (Rings, Tunnel, Kaleido, Lava, Ridges, Galaxy, Petals or Auto), COLOR (Mood goes from cool to hot
    with the music), SPEED, VIEW.
  - *Life:* BEAT (a soft drum tuned to the drone: Heart, Taiko, Frame, Dust or Ritual), BUSY (soft strokes between),
    MELODY (single Sparks, Phrases or an Arp), GARDEN (how overgrown the picture may get).

  What it does by itself follows the scale: JOURNEY picks related chords and leads each voice the shortest way, often
  over a held bass; the melody moves mostly by step, comes back to its own tunes and ends on a note of the chord.

  The flower is the middle of the picture: the notes' rings and their lights orbit it, passing behind it and in front.
  The garden lives on the music: a quiet drone grows about half of it, in cool colours; strokes, melodies and what you
  play bring more flowers, wind, petals and butterflies, and warmer colours. Each stroke sends a light up the vines, and
  each new chord changes the flowers' colours from the ground up.

  Leave it alone for seven seconds and the picture grows over the screen; touch anything and the keys are back (VIEW turns
  that off). Press HOME and it rings on, so you can play over it: the keys whose notes the drone holds have their
  letters in its flower's colour, and light up in it when you play them. OCT- and OCT+ move it by octaves; both together
  stop everything. It is as you left it after a power-off, but silent.
- **M and m7 held together** make a dominant seventh (G7), which had no button.
- **Lock:** hold the HOLD key for a second to turn it on or off. It is also in GLO > Layout.
- **Small things put right:** a note held while EDIT opened no longer hangs; a pattern's chords stay the same when the
  keys are in Keys; panels no longer follow you to the next page; HOME pressed twice is still HOME; looking at a page
  of ENV no longer changes the bass; REC on HOME records chords onto a beat that is playing; a high-pass filter turned
  right up no longer silences everything; MUTE goes on to the right and off to the left.
- **Land or water** (the Top and Side layouts) is chosen in GLO > Layout.
- **Six new themes** in GLO > Display that recolour the plants, the sky and the water: Midnight, Vapor, Aurora,
  Sunset, Sakura and Gold. COLOR is its own knob: the theme's own colour, or any of the nine from 8.1.
- **Four new backdrops,** each with a land and a water version: Rain, Glow, Drift and Comet.
- **The USB choice is remembered** (GLO > OTG & BLE). It starts in Computer instead of Auto.
- The Biotron connection plays the start-up bells instead of its recording, which freed about 50 KB.

Not sure yet? The browser version runs the same firmware with sound. Try it with your mouse or computer keyboard
before you install anything.

## What it does

- **Notes or chords.** The lower keys play the notes of a scale you choose. Press an upper key, and each note
  becomes a chord: major, minor, sus2 or sus4, plus major and minor 6, 7 and add9. Press two upper keys together to
  combine them. The chord stays on until you choose another one. The key marked Off turns chords off, and the keys
  play single notes, several at once. Choose from 27 scales, chromatic included, starting on any note. Chord glide (off by default) slides
  each note into the next chord.
- **Two layouts, each with a Lock mode.** In the Top layout, the upper row picks the chord type and the lower row the
  root. In the Side layout, a few keys on the left pick the type and the rest play roots. Lock mode keeps the chord
  type you tapped, so you don't have to hold its key. A new FM-1 starts in Top with Lock; without Lock, a chord
  plays only while you hold its key.
- **A bass part under your chords** (you can turn it off), with its own sound and range, plus an octaver that doubles each bass note.
- **An arpeggiator** with nine patterns, including a strum like the one on the Orchid chord synth. It locks to the
  metronome or to an external MIDI clock.
- **A sequencer** with ten patterns of chords, bass, drums and one more sound (the layer), and a song made of them.
  REC on the main screen records what you play into a new pattern, after a one-bar count-in.
  In SEQUENCER, turn SELECT to pick a pattern or open SONG. Turn ALGORITHM to select a track or a block in the song.
- **Six effects** in an order you choose: filter, drive, chorus, phaser, delay and reverb.
- **About 60 sounds** from two synth engines, virtual analogue and FM: pads, keys, strings and basses. Many pads
  change slowly on their own. Chords and basses have separate lists. Every sound has an editor, and you can save your
  own.
- **A plant that grows from your music.** In the Top key layout a flower grows; in the Side layout, a coral.
  Each note of the chord adds a part: a bloom, a bud, a cluster of berries. The plant's structure follows
  [PlantStudio](https://github.com/pdfernhout/PlantStudio), a program that models real plants.
- **USB audio.** Record the FM-1’s stereo mix at 44.1 or 48 kHz over the same USB connection you use for MIDI.
- **MIDI over USB.** The chords, the bass and the sequencer's Layer and Drums go out on four channels you set. The
  FM-1 follows an external MIDI clock or sends its own. With CLOCK set to In, the FM-1 follows MIDI Start, Stop and Continue.

<table>
  <tr>
    <td><img src="docs/images/home.png" width="260" alt="HOME: the chord name above a pink flower"></td>
    <td><img src="docs/images/coral.png" width="260" alt="The Side layout: a pink coral"></td>
    <td><img src="docs/images/chord.png" width="260" alt="CHORD: a chord button's notes on a piano"></td>
  </tr>
  <tr>
    <td><img src="docs/images/fm-voice.png" width="260" alt="The FM editor: the algorithm's operators"></td>
    <td><img src="docs/images/arp.png" width="260" alt="ARPEGGIO: the pattern as a little piano roll"></td>
    <td><img src="docs/images/take.png" width="260" alt="A take being recorded into a new pattern's Chords track"></td>
  </tr>
</table>

## Install

1. Open <https://ficusficusov.github.io/CoralFlower/> in **Chrome or Edge** on a computer. Only these browsers can talk
   to the FM-1 over USB.
2. Connect the FM-1 straight to the computer. Don't use a USB hub, and use a cable that carries data, not a
   charge-only one.
3. Press **Install on your FM-1**. Keep the page open and the cable in for about a minute. The FM-1 restarts as
   CoralFlower.

If the FM-1 runs CoralFlower, ChoralRoot or Felucca, the installer saves your sounds to a file first. The official firmware's sounds can't be backed up. To return to the stock firmware, download FM-1
V15 from [m-vave.com](https://www.m-vave.com) and install it from the same CoralFlower page. Installing firmware is at
your own risk.

## Build it yourself

- **From a fresh clone.** Nothing generated is in git: every build first writes the fonts, icons, tables and samples
  into `build/gen/`, with Python 3, Pillow and fontTools. `python3 tools/build.py --gen-only` does that step alone, for
  any other way of building the firmware. On GitHub, the check workflow (`.github/workflows/check.yml`) builds a fresh
  clone on every push.
- **The emulator and the site.** Install the [Emscripten SDK](https://emscripten.org), then run
  `sh tools/emu/web/build_web.sh` and `sh tools/make_site.sh build/site`. The site lands in `build/site/`, with the
  emulator in `build/site/play/`.
- **The headless runner.** `sh tools/emu/cf_headless.sh SCRIPT` plays a script of key presses, takes screenshots and
  records audio. The tests use it.
- **The firmware package.** `./build.sh --release X.Y` needs the toolchain from JieLi, the maker of the FM-1's chip.
  The toolchain runs on Linux x86-64 only, and `tools/get_toolchain.sh` fetches it. On GitHub, the release workflow
  (`.github/workflows/release.yml`) builds the package for you.

## Credits and licence

CoralFlower is a fork of [ChoralRoot FM-1](https://github.com/Quixotic7/ChoralRootFM1) by Quixotic7, which is itself
a fork of [Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments). The FM engine comes
from [Melodee](https://github.com/keremimo/melodee) by Kerem Kilic, and the screens use
[Departure Mono](https://departuremono.com), a font by Helena Zhang. Thank you all.

CoralFlower is free software under the GPL-3.0. `LICENSE` and `LICENSING.md` have the details.

M-VAVE and FM-1 are trademarks of their respective owners. Orchid is a product of Telepathic Instruments. CoralFlower
is not affiliated with M-VAVE, Cuvave or Telepathic Instruments.

## Feedback and support

CoralFlower is new, and your feedback decides what comes next. Tell me what feels good, what feels off, and which
sounds or features you want:

- open a [GitHub issue](https://github.com/FicusFicusov/CoralFlower/issues);
- email me at iambemoli@gmail.com;
- follow the news in the Telegram channel [t.me/ficusficusov](https://t.me/ficusficusov).

CoralFlower has no ads and no paid version. To support it, press **Support** on
[the site](https://ficusficusov.github.io/CoralFlower/): it lists crypto wallets.
