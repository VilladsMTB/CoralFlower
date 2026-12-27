# CoralFlower

**Your M-VAVE FM-1, made for chords.** CoralFlower is free firmware for the FM-1. Press a chord key, and every note
you play becomes a whole chord, with a bass underneath. While you play, a pixel flower grows from your chords.

CoralFlower is inspired by the Telepathic Instruments Orchid. Its controls are redesigned for the FM-1's keys and
buttons, because every instrument is played differently.

<p align="center"><img src="docs/images/grow.gif" width="480" alt="A pixel flower before the hills at dusk, growing and changing as chords are played"></p>

<p align="center">
  <a href="https://ficusficusov.github.io/CoralFlower/play/"><b>Play it in your browser</b></a> ·
  <a href="https://ficusficusov.github.io/CoralFlower/"><b>Install it on your FM-1</b></a> ·
  <a href="https://github.com/FicusFicusov/CoralFlower/releases"><b>Releases</b></a>
</p>

## Custom Edition

This is a modified copy of CoralFlower 8.1 (changed in December 2026, under the same GPL-3.0). What is different:

<table>
  <tr>
    <td><img src="docs/images/loop.png" width="260" alt="LOOP: three layers and the drums going round the flower"></td>
    <td><img src="docs/images/drone.png" width="260" alt="The drone: rings that open like a flower round yours, and a garden behind them"></td>
    <td><img src="docs/images/live.png" width="260" alt="Live effects: their names over the lower keys, two held"></td>
  </tr>
  <tr>
    <td><img src="docs/images/lake.png" width="260" alt="HOME: the flower on its island in the lake, a chord's ring on the water"></td>
    <td><img src="docs/images/presets.png" width="260" alt="Presets: sixteen pots on the window sill"></td>
    <td><img src="docs/images/night.png" width="260" alt="Night in the garden: the light goes, the fireflies come"></td>
  </tr>
</table>

### Playing

- **Keys:** press HOME on the main screen and the keys are a plain chromatic keyboard, with no scale and no chord
  buttons; press it again for chords. In Keys, HOME's knobs are sustain, velocity, release and glide. SUSTAIN is a
  pedal: Off, Half (a short ring) or On (up to six seconds, or until you turn it off). It needs a polyphonic sound.
- **Chords by name:** play several notes in Keys and the screen names the chord they make: Cmaj, Am7, C/E. For more about
  it, press SEL twice (once in Keys): press notes and see each one's degree and the chord's other name, or ask for a chord
  with the knobs (ROOT, TYPE, ADD, INV) and its keys light up. It is only a help: your chord buttons stay as they are.
- **What next?** GLO > Play > LIGHTS: *Played* lights the keys you play, *Key note* the key note too, *Next* the chords
  that fit after the one you have just played, the closest brightest.
- **M and m7 held together** make a dominant seventh (G7), which had no button.
- **Lock:** hold the HOLD key for a second to turn it on or off. It is also in GLO > Controls.
- **Up to 16 voices** for a chord with its tails (it was 12).
- **Seven new sounds:** Felt Piano, Kalimba, Music Box, Harmonium, Singing Bowl, Bamboo and, among the basses, Boom Bass.
- **A chord on every key, in Keys:** hold SEL and tap an upper key, and every key plays that chord, built on itself. The same
  again and they are single notes.
- **Everything stays as you set it,** glide, sustain and the four included, after a power-off too.

### Bloom, Ember, Echo and Tide

Tap FX, on any screen, and the four knobs under it become four living pictures. Tap FX again and the screen's own knobs are
back. The sound stays where you leave it, and the four sound together:

<p align="center"><img src="docs/images/four.png" width="260" alt="HOME with the four in the knobs' place: a flower, embers, waves and echoes"></p>

- **Bloom:** right, the sound opens into a huge room with echoes and a wide chorus, and the flower with it; left, it closes
  and darkens. In the middle your effects are as you set them.
- **Ember:** right, it glows, warm and full; left, it is dusty and worn.
- **Echo:** right, clearer and faster and faster: it clicks from 1/4 to 1/8 dotted, 1/8 and 1/16, and follows the tempo. Left,
  what you just played comes back backwards: it swells up and stops on the beat.
- **Tide:** movement, and a wave from one side to the other: right, slow and deep; left, a fast flutter.

SAVE lets all four rest at once, SELECT goes on to the whole chain of effects.

### ALGORITHM: your own knob

It does nothing until you say what. Turn it, press GLO, and choose one of 26 settings: theme, colour, backdrop, tempo, key,
scale, octave, glide, reverb, delay, a filter, Breath (the sound breathes, and the flower with it) and more. It can be
another one with the chords, in Keys and in the drone, and no page opens when you turn it.

### Live effects

Hold FX, on any screen, and the sixteen lower keys are effects on everything that sounds, each for as long as you hold it. The
screen shows their names over the keys.

| Lower keys, from the left | What they do |
| --- | --- |
| 1/4, 1/8, 1/16, 1/32 | a loop of what you just heard, again and again |
| Back, Slow, Fast, Stop | backwards, half speed, double speed, a tape that stops |
| Gate, Chop, Pump | the level goes with the beat |
| Dive, Rise | darker and darker, thinner and thinner |
| Tele, Bits, Cut | a telephone, a crunch, silence |

- One from each half works at once: hold 1/16 and Rise for a build-up, let go, and everything is back.
- **FADE** (KNOB1 while FX is held) says how long they take to end: at once, or gliding home over half a beat to four beats.
  **LATCH** (KNOB2) keeps them on without holding: a key turns its effect on, and off again.
- While a beat runs they follow it. The upper keys stay what they are, so you can play or drum along.
### LOOP

SEQ opens the looper: a ring with your flower in the middle, the notes around it where they sound. It is one loop of three
free layers and the drums, for playing something now; the sequencer, SEQ once more, is for writing patterns and songs, and
the two have nothing to do with each other. ALGORITHM or SELECT picks the layer.

- **REC** records the layer after a bar's count-in; press it again and the take ends, and plays. Hold it to undo. The first
  layer decides how long the loop is. REC on HOME takes into the next empty layer.
- **Any layer is anything:** each has its own sound (PRESETS) and its own volume, and holds chords, single notes or a melody. Go
  down with OCT- and it is your bass.
- **OCTAVE** moves what a layer holds up or down. **PLAYS** (or LFO) plays it as you played it, in reverse, at half speed or
  doubled, against the others, and all the way round it is as it was.
- **Drums:** the upper keys are eleven drums. Tap one and the sixteen lower keys are its steps, with lights that run along: tap
  a step to put it there or take it away, hold it for an accent. RHYTHM lays down one of 31 ready rhythms (turn it back and
  your own is there again), SWING moves it; hold OCT- or OCT+ with a drum and it rolls.
- **A layer remembers its instrument.** The sound you recorded it with goes with it, and HOME can have another one meanwhile.
- **ENV tidies** a take that was a little early or late, without making it stiff. **HUMAN**, on the Drums, goes the other way:
  small, living differences in time and strength. Turned all the way left it says Tidy, and every take is tidied by itself.
- **SEL** mutes the layer, held it clears it; held with a pad it clears that drum alone. ARP gives it its arpeggiator. EDIT
  opens its sound, and EDIT again goes back.
- **The Click** is a metronome: its sound, tempo and time signature on the knobs, and EDIT taps the tempo.
- The loop is kept over a power-off. What you recorded before this version is in the sequencer, where it always was too.

### The sequencer

- ENV tidies there too, ARP gives a track its arpeggiator, and **LFO makes a variation** in a free pattern: the same with a
  twist.
- The five ready patterns of the version before this can no longer be laid over A to E. What is there stays.

### Drone

Hold HOME on the main screen for a player that keeps itself going. PLAY starts and stops it; a key adds a note or takes it
away, up to four. PRESETS turns through eleven scenes, a sound and a picture together; REC rolls the dice; GLO shows the help.
SELECT turns the knobs' pages:

| Page | The four knobs |
| --- | --- |
| Play | TONE, BREATH (how deep it breathes), PACE (how fast), LEVEL |
| Chords | CHORD, SOUND, JOURNEY (it travels to other chords by itself; Follow goes along with what you play on HOME), AUTO |
| Motion | MOTION, WANDER, PULSE (it glides into a beat, 1 bar to 1/32), TEMPO |
| Life | SPARKS, MELODY (Sparks, Phrases or an Arp), SPACE (the reverb), GARDEN (how overgrown the picture may get) |
| Sound | WIDE, SUB, WIND, AIR (the breath itself) |
| Picture | LOOK (seven of them, or Auto), COLOR (Mood goes from cool to hot with the music), SPEED, VIEW |
| Drums | your own drums over it: the upper keys are drums, the lower ones the steps; VOLUME, KIT (*Drone* has soft ones: heart, taiko, frame drum, rain, wood, bowl, wind), RHYTHM, HITS (fewer or more of them, your own steps stay); REC clears them, and again brings them back |

- **AUTO** turns the knobs and the four for you: Calm, Free or Wild. Switch it off and all of it goes back to where you had
  it. **Sleep** gets softer and slower and is silent after twenty minutes.
- Its drums are its own: they start and stop with it, stay as you left them and have nothing to do with the loop.
- What it does by itself follows the scale: JOURNEY picks related chords and leads each voice the shortest way, often over
  a held bass; the melody moves mostly by step, comes back to its own tunes and ends on a note of the chord.
- The rings open like a flower round the plant, an oval seen a little from above, as Saturn's are: they go behind it and
  come round in front of its stem, with five to eight petals. A new chord folds them up and opens them with others, in other
  colours. Every stroke runs out through them and off the screen.
- The garden stands in the dark behind them until the music gets to it. A quiet drone grows about half of it, in cool
  colours; strokes, melodies and what you play bring more flowers, wind and butterflies, and warmer colours.
- Leave it alone for seven seconds and the picture grows over the screen, with the night sky all the way up; touch anything
  and the keys are back (VIEW turns that off). Press HOME and it rings on, so you can play over it: the keys whose notes it holds have their letters in its
  flower's colour. OCT- and OCT+ move it by octaves; both together stop everything.

### Presets

SAVE on HOME or on the DRONE opens a window sill with sixteen pots, one over each lower key. Hold a key and its pot keeps
everything as it is: the sounds, the key and scale, the effects, the four, the arpeggiator and the drone. Tap it and it is
all back; tap it again and you have what you had before. Hold SAVE and tap a key to change it while you play, without a
sound of its own. The tempo and the loop stay out of it: over a loop that plays, a preset is for the keys alone.

### How it looks

- **Seven new themes** in GLO > Display that recolour the plants, the sky and the hills: Midnight, Vapor, Aurora, Sunset,
  Sakura, Gold and Contrast (easy to read: the knob you turn shows its value large). COLOR is its own knob: the theme's own
  colour, or any of the nine from 8.1.
- **New landscapes behind the flower,** painted in the theme's own evening light: *Scene* (dusk over the hills), *Ripples* (a
  still lake that takes a ring from every chord), *Rain*, *Glow* (fireflies in a wood), *Drift* (a branch in blossom) and
  *Comet* (the Milky Way, and a shooting star for every chord).
- **The flower grows with the music,** on HOME and in the drone's rings: the more goes on, the longer and wider its petals, and
  in the end one more ring of them opens. When it gets quiet they slowly fold back.
- **The land has depth.** The stars twinkle, more of them the louder you play, and a chord's light goes out through them. Play to
  one side of the keys and you see the flower from there: the hills, the moon and the stars shift behind it, the farthest the
  most.
- **Night in the garden:** leave the FM-1 alone for a few minutes and it gets dark, but for the fireflies. The first touch
  brings the light back. GLO > Garden sets how long, and whether HOME's flower breathes.
- **Top or Side,** the two places for the chord buttons, is a setting: GLO > Controls > LAYOUT. The flower and its landscape
  are the same in both.
- Small numbers say which page of a screen's knobs you are on, and lists of names go round.
- The garden is said to hold a few more things than this list.

### Under the hood

- The screens cost less to draw (the looper less than half of what it was), and less of them is sent to the panel, so
  everything moves more smoothly.
- **The USB choice is remembered** (GLO > OTG & BLE). It starts in Computer instead of Auto.
- Put right: a note held while EDIT opened no longer hangs; a pattern's chords stay the same when the keys are in Keys;
  panels no longer follow you to the next page; EDIT no longer shows a page the next sound has not got; looking at a page
  of ENV no longer changes the bass, and what the bass followed is kept over a power-off; a high-pass filter turned right up
  no longer silences everything; a computer that lets go of many notes at once no longer leaves a key silent; a knob turned on
  HOME just before the looper opens is no longer lost.
- Gone, to make room: the connection for a Playtronica Biotron, the rhythm machine's own screen (its rhythms are in LOOP) and
  the coral under water that the Side layout had.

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
  In SEQUENCER (SEQ twice), turn SELECT to pick a pattern or open SONG. Turn ALGORITHM to select a track or a block in the song.
- **Six effects** in an order you choose: filter, drive, chorus, phaser, delay and reverb.
- **Almost 70 sounds** from two synth engines, virtual analogue and FM: pads, keys, strings and basses. Many pads
  change slowly on their own. Chords and basses have separate lists. Every sound has an editor, and you can save your
  own.
- **A plant that grows from your music.** Each note of the chord adds a part: a bloom, a bud, a cluster of berries. The plant's structure follows
  [PlantStudio](https://github.com/pdfernhout/PlantStudio), a program that models real plants.
- **USB audio.** Record the FM-1’s stereo mix at 44.1 or 48 kHz over the same USB connection you use for MIDI.
- **MIDI over USB.** The chords, the bass and the sequencer's Layer and Drums go out on four channels you set. The
  FM-1 follows an external MIDI clock or sends its own. With CLOCK set to In, the FM-1 follows MIDI Start, Stop and Continue.

<table>
  <tr>
    <td><img src="docs/images/home.png" width="260" alt="HOME: the chord's name above its flower"></td>
    <td><img src="docs/images/scale.png" width="260" alt="HOME set to A minor pentatonic: the lower keys show only its notes"></td>
    <td><img src="docs/images/chord.png" width="260" alt="CHORD: a chord button's notes on a piano"></td>
  </tr>
  <tr>
    <td><img src="docs/images/fm-voice.png" width="260" alt="The FM editor: the algorithm's operators"></td>
    <td><img src="docs/images/arp.png" width="260" alt="ARPEGGIO: the pattern as a little piano roll"></td>
    <td><img src="docs/images/take.png" width="260" alt="REC on HOME: the first take goes round the ring, bar 2 of 8"></td>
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

## The things to find

The Custom Edition's garden hides five small things. They are nicer to find than to read about, so four of them are folded
away here, and the fifth is not in the list at all.

<details>
<summary>Spoilers: where they are</summary>

- **Snow:** GLO > Display, turn BACKDROP twice round in one go, without a rest. It stays on that knob.
- **Fireworks:** once you have the snow, twice round again.
- **A frog:** pick *Ribbit* as the Click's sound (SEQ, ALGORITHM to the Click, KNOB2). It moves in, and jumps on the beat.
- **The golden flower:** it opens when the last empty pot on the preset sill is filled. It also comes by itself, about one
  night in three, some time after the garden has gone dark; it is yours if you are there to touch something.

GLO > Garden keeps the frog and the flower once you have them.

</details>
