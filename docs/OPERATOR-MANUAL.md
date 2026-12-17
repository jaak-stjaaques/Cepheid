# CEPHEID operator manual

## The idea in one minute

<p align="center"><img src="screenshots/boot.png" width="320" alt="The boot screen: a gold star with blue rings round it, close and bright, far and faint; under it a row of small blips with one missing; CEPHEID, A STAR THAT BREATHES"></p>

CEPHEID is a **pulsar synth** for the **M‑VAVE FM‑1**. Every note is a train of **short blips with silence between
them**: a blip, a gap, a blip, a gap... Each blip (the **pulsaret**) is a few waves of a shape inside a little envelope.

Two things decide what you hear:

- **How often the blips come: the PULSE.** Slowly, you hear every blip: a rhythm, like a clock or a heartbeat. Faster,
  they blur into a **tone**. Turn one knob and a rhythm becomes a note, or a note falls apart into a rhythm.
- **How long each blip is: the FORMANT.** The waves inside a blip have their own pitch. Squeeze them (a higher FORMANT)
  and the blip gets shorter and brighter, like a vowel changing from *oo* to *ee*. The FORMANT follows the key you
  play, not the PULSE: so a slow rhythm still has a pitch in each blip, and a fast tone keeps its colour.

Leave some blips out (**MASK**) and a steady pulse turns into a pattern, or sinks an octave. Every voice pulses at its
own note's rate, so a chord played slowly is a **polyrhythm**.

A *Cepheid* is a star that breathes: it swells and shrinks, brightening and dimming in a steady rhythm. Pulsars and
Cepheids gave pulsar synthesis its name and CEPHEID its own.

```
 keys / MIDI / ARP / SEQ ─► SCALE ─► 4 VOICES: each a PULSE (its rate) of blips (SHAPE × WINDOW, CYCLES, SWEEP),
                                    some left out (MASK, GHOST), a little uneven (DRIFT), left and right (SPREAD)
                                        │
                                        ▼
                         RESONATOR ─► DELAY (a pulse long) ─► SPRING ─► LIMITER ─► out
                       (in series: each effect hears the one before it)
```

**SEL** is yours to perform with: **tap it: HOLD** (the notes go on after you let go). **Hold it: DIVE** (every pulse
sinks five octaves, a tone falling apart into blips, and comes back when you let go).

## The first minute

1. Play **C4**: a soft tone (FIRST LIGHT, PULSE at TONE). The star on HOME flares with every blip.
2. Turn knob 1 (**PULSE**) slowly up: the note drops and drops, then breaks into single blips. The row now says the
   rate in Hz.
3. Play a chord, C, E and G: three rhythms at once.
4. Turn knob 2 (**FORMANT**): each blip gets brighter and shorter, or rounder and longer.
5. Turn knob 3 (**MASK**): 1 IN 2 leaves out every other blip, 5 IN 8 makes a pattern, CHANCE leaves them to luck.
6. Back to TONE (knob 1 all the way down), hold a note and **hold SEL**: DIVE. Let go: it comes back.
7. **PRESETS** browses the 8 sounds. **SAVE** keeps yours in a USER slot.

## The buttons

| Button | What it does |
| --- | --- |
| **HOME** | PULSE, FORMANT, MASK, DRIFT. The picture: the star, the train of blips, the note, its rate and its formant. |
| **EDIT** | Two pages (EDIT again to go round, or turn SELECT): **PULSARET** (what one blip is), **TRAIN** (the voices). |
| **ENV** | ATTACK, DECAY, SUSTAIN, RELEASE: every voice's envelope. |
| **FX** | Three pages, the effects in the order the sound goes through them (FX again for the next): **RESONATOR**, **DELAY**, **SPRING**. |
| **LFO** | TARGET, RATE, DEPTH, SHAPE. LFO again: on / off. |
| **ARP** | PATTERN, RATE, RANGE, GATE. ARP again: on / off. **Hold ARP: LATCH**. |
| **SEQ** | The sequencer and the motion lanes. Hold SEQ: clear the notes. |
| **GLO** | KEY, SCALE, SCALE ON / OFF, PURE. GLO again: TEMPO, CONCERT, MIDI CH, SYNC. On GLO, the keys choose the KEY. |
| **SEL** | **Tap: HOLD**. The notes you play go on sounding after you let go of the keys (add more: up to four voices). Tap again: they end. The SEL light glows while HOLD is on. **Hold it: DIVE**: every pulse sinks five octaves while you hold, and comes back when you let go. While recording notes with the transport stopped: a rest. |
| **OCT− / OCT+** | The keyboard's octave (−2 .. +2). |
| **PLAY** | Starts and stops the SEQ and the motion lanes. |
| **REC** | Records notes into the SEQ, and with PLAY running, knob moves into the motion lanes. Hold REC: clear the motion. |

| Encoder | |
| --- | --- |
| **SELECT** | The EDIT page: PULSARET, TRAIN |
| **ALGORITHM** | The SHAPE of the blips, from any page |
| **PRESETS** | The sounds: 8 factory, 8 USER |

The SEL light blinks with the blips of the newest note.

## HOME: the pulse

<p align="center"><img src="screenshots/tone.png" width="320" alt="HOME at TONE: the star, the blips touching each other in a continuous wave, C4, A TONE, 523 HZ; PULSE TONE, FORMANT X2.0, MASK OFF, DRIFT 10%"> <img src="screenshots/home.png" width="320" alt="HOME at RHYTHM: the star, a row of short separate blips with long silences between them, G4, 2.5 HZ, 1.5 KHZ; PULSE 2.5 HZ, FORMANT X4.0, MASK OFF, DRIFT 10%"></p>

- **PULSE** (knob 1): how often the blips come. All the way down: **TONE**, the blips come at the key's own pitch and
  you hear a note. Turned up, the pulse goes down, up to 11 octaves under the key. While it is still a tone the row
  says how far down (**−2.2 OCT**); once it is slow enough to count, it says the rate of the newest note in **HZ**.
  Each note pulses at its own rate: higher notes faster.
- **FORMANT** (knob 2): the pitch of the waves inside each blip, from **X1.0** (the key's pitch: at TONE, one blip
  fills the whole pulse) to **X32** (five octaves over it: a tiny, bright click). It follows the key you play, not the
  PULSE.
- **MASK** (knob 3): blips left out. **OFF**; **1 IN 2** (every other one: at TONE, an octave down); **2 IN 3**,
  **1 IN 3**, **3 IN 4**; **BURST** (four on, four off); **5 IN 8** and **3 IN 8** (the patterns spread as evenly as
  they go: x.xx.xx. and x..x..x.); **CHANCE 25%**, **50%**, **75%** (each blip left out by chance); **DUST** (almost all
  left out). The count starts again with every note, and its first blip always sounds. EDIT TRAIN's **GHOST** lets the
  left-out blips through softly instead.
- **DRIFT** (knob 4): each blip a little early or late (up to 8 %), its formant a little off (3 %): the star is never
  quite even. At TONE it is a soft, breathy wobble; at RHYTHM a human, loose feel.

The picture: **the star**, flaring with each blip of the newest note, its rings breathing out and in once a pulse.
Beside it **the train**: the last blips of the newest note, the newest on the right, each drawn with its shape and
window. A left-out blip is a dotted gap (with GHOST, a small blip). Under the train **the note**, its **pulse rate**
(A TONE, or in Hz) and its **formant** in Hz.

## EDIT: PULSARET

<p align="center"><img src="screenshots/pulsaret.png" width="320" alt="EDIT PULSARET: one blip drawn large, three sine waves dying away inside a PLUCK window drawn in blue; SHAPE SINE, WINDOW PLUCK, CYCLES 3 WAVES, SWEEP FLAT"></p>

What one blip is.

- **SHAPE** (knob 1, or **ALGORITHM** from any page): the waves inside it. **SINE** (pure), **TRIANGLE** (soft),
  **SAW** (bright, buzzy), **SQUARE** (hollow, woody), **TWIN** (two formants at once, the second a fifth over the first:
  more of a vowel), **BELL** (a little FM: metallic, bell-like), **NOISE** (a puff of noise, shaped by the window: at
  TONE a breathy, pitched hiss).
- **WINDOW** (knob 2): the envelope inside each blip. **BOX** (on and off at once: clicky, bright), **HANN** (a smooth
  hump: the classic, soft), **GAUSS** (narrower still: the purest formant), **PLUCK** (a fast start and a long fall:
  every blip is a tiny pluck), **SWELL** (the other way round: each blip swells and stops, a reversed sound),
  **PLATEAU** (flat, with soft edges: full but not clicky).
- **CYCLES** (knob 3): how many waves fit in one blip, **1** to **8**. More waves make a longer blip and a narrower,
  more singing formant (a clearer vowel); one wave is a short click with a wide, breathy formant. If a blip is longer
  than its pulse, the next blip cuts it short.
- **SWEEP** (knob 4): the waves glide inside each blip. **FLAT** in the middle; turned right, they rise (up to three
  times their pitch by the blip's end: a chirp, *pew* backwards); turned left, they fall (to a quarter: *pew*).

The picture: one blip, large: the waves in gold inside the window in blue.

## EDIT: TRAIN

<p align="center"><img src="screenshots/train.png" width="320" alt="EDIT TRAIN: four lanes, one per voice, three of them sounding C4, F4 and G4, each a coloured dot placed between L and R; VOICES POLY 4, GLIDE 14 MS, SPREAD 30%, GHOST SILENT"></p>

The voices.

- **VOICES** (knob 1): **POLY 4**, four voices, each with its own pulse (a chord at RHYTHM is a polyrhythm); a fifth
  note takes the oldest voice. **MONO**, one voice, the newest key on top of the ones held, and GLIDE.
- **GLIDE** (knob 2, MONO only): how long the voice slides from note to note, **OFF** to about 0.7 s. Played legato,
  the pulse goes on through the slide.
- **SPREAD** (knob 3): each blip lands somewhere else between left and right, **OFF** (in the middle) to all over.
- **GHOST** (knob 4): what happens to the blips MASK leaves out. **SILENT**: they are gone. Turned up: they sound
  softly (up to 60 %): an accent pattern instead of gaps.

The picture: a lane for each voice, its note on the left (in its own colour), a dot where its last blip landed between
**L** and **R**, bigger the louder it is. MONO: one lane.

## ENV

<p align="center"><img src="screenshots/env.png" width="320" alt="ENV: an envelope shape, a quick rise, a fall to a level, a long flat part and a fall after LET GO; ATTACK 9 MS, DECAY 84 MS, SUSTAIN 70%, RELEASE 163 MS"></p>

Every voice's envelope, the same for each note: **ATTACK** (5 ms to 1.7 s), **DECAY** (5 ms to 6 s), **SUSTAIN** (the
level while the key is held), **RELEASE** (5 ms to 6 s, after you let go, or after HOLD lets go). A note always starts
with a blip, at once, whatever its pulse.

## FX: RESONATOR

<p align="center"><img src="screenshots/resonator.png" width="320" alt="FX RESONATOR: four teal bars on a line of pitches from C1 to C8, at C4, C5, G5 and C6, taller where they ring; HARMONICS, ON THE NOTE; CHORD HARMONICS, RING 1.1 S, BRIGHT 50%, MIX 50%"></p>

The first effect: four tuned **resonators** that the blips strike, as a mallet strikes bars or strings. At RHYTHM, each
blip sets them ringing between the blips; at TONE they colour the sound, and driven hard they saturate.

- **CHORD** (knob 1): what the four resonators are tuned to. **On the note** (the newest one; they follow it):
  **OCTAVES** (an octave under, the note, one and two octaves over), **FIFTHS** (the note, its fifth, the octave, the
  twelfth), **HARMONICS** (1, 2, 3 and 4 times the note: a string), **BELL** (a bell's partials, not in tune with each
  other), **GLASS** (glass: high, inharmonic). **On the key** (they stay put whatever you play): **KEY CHORD** (the
  key's 1st, 3rd and 5th notes of the scale and the octave), **KEY DRONE** (the tonic in three octaves and its fifth).
- **RING** (knob 2): how long they ring, 60 ms to 13 s.
- **BRIGHT** (knob 3): how bright the blips are when they reach the resonators: dark wakes only the low ones, bright
  all of them.
- **MIX** (knob 4): the blips against the rings, **OFF** to 100 %. Turning it up brings the rings in and the blips
  down (at 100 %, the rings in full and the blips at half), so the level stays even.

The picture: the four resonators on a line of pitches, C1 to C8, each a bar that grows while it rings.

## FX: DELAY

<p align="center"><img src="screenshots/delay.png" width="320" alt="FX DELAY: a gold bar (a blip) and coral echoes after it, getting smaller, the pulses as dim lines behind them; 1/2 PULSE, NOW 194 MS; TIME 1/2 PULSE, REPEATS 46%, TONE 50%, MIX 36%"></p>

The second effect, after the resonators: a delay **locked to the pulse**. Its time is not in beats but in pulses of the
newest note: at **1/2 PULSE** every echo lands exactly in the middle of the silence between two blips. Play another
note and the delay's time follows it, gliding there (a little pitch bend in the repeats, like tape).

- **TIME** (knob 1): **1/4**, **1/3**, **1/2**, **2/3**, **3/4 PULSE**, **1 PULSE** (on the next blip), **1.5**, **2**, **3
  PULSES**. A time longer than the delay's 1.5 s is halved until it fits. At TONE the pulses are tiny, so the delay
  becomes a comb: it colours the tone (a hollow, flanged or octave-up sound) instead of repeating it.
- **REPEATS** (knob 2): how many repeats, up to 90 %.
- **TONE** (knob 3): the repeats dark to bright.
- **MIX** (knob 4): how much of them, **OFF** to 100 %.

The picture: a blip (gold), its echoes (coral) as far apart as the TIME says, the pulses as dim lines; top right, the
delay's time **NOW**, in ms.

## FX: SPRING

<p align="center"><img src="screenshots/spring.png" width="320" alt="FX SPRING: two coils drawn in lilac between their ends, and under them a wave that starts fast and slows down; TWO SPRINGS; SIZE 56 MS, DECAY 50%, DRIP 50%, MIX 30%"></p>

The last effect: a **spring reverb**, two springs (one left, one right), as in an old guitar amp. Not a room: a boingy,
dripping, metallic splash that loves short blips.

- **SIZE** (knob 1): the springs' length, 27 to 86 ms a trip: short and tight to long and loose.
- **DECAY** (knob 2): how long it rings.
- **DRIP** (knob 3): the springs' dispersion: on a spring the low notes travel slower than the high ones, so every
  sound comes back as a falling *pew*. Low: a plainer, flutter-echo reverb; high: drippy and boingy.
- **MIX** (knob 4): how much of it, **OFF** to 100 %.

The picture: the two coils, glowing while they ring, and the drip: a wave that starts fast and slows down.

## LFO

<p align="center"><img src="screenshots/lfo.png" width="320" alt="LFO ON: a sine wave and a dot where the LFO is; TARGET FORMANT, RATE 0.12 HZ, DEPTH 40%, SHAPE SINE"></p>

**TARGET**: **FORMANT** (up to two octaves either way: the vowel opens and closes), **PULSE** (the rate, two octaves
either way: a rhythm speeding up and slowing down, or at TONE a deep wobble), **PITCH** (vibrato, half a semitone at
most), **DELAY** (the delay's time, ±25 %: a tape wow in the repeats). **RATE** 0.02–10 Hz, **DEPTH**, **SHAPE** (SINE,
TRIANGLE, SQUARE, RANDOM). LFO again: on / off.

## ARP

<p align="center"><img src="screenshots/arp.png" width="320" alt="ARP ON: the held notes as steps, the one sounding lit; PATTERN UP, RATE 1/16, RANGE 1 OCTAVE, GATE 60%"></p>

**PATTERN** (UP, DOWN, UP DOWN, RANDOM, AS PLAYED), **RATE**, **RANGE** (1 to 3 octaves), **GATE**. ARP again: on / off.
Each ARP note starts with a blip, so at RHYTHM the arpeggio plays the blips, and the pulse decides what happens between
them.

**Hold ARP: LATCH** (the title says ARP  LATCH; it also turns the ARP on). Let go of the keys: the arpeggio goes on, and
both your hands are free for the knobs. The next notes you play, once every key is up, start a new arpeggio. Hold ARP
again: LATCH off. LATCH is saved with the sound.

## SEQ and the motion lanes

<p align="center"><img src="screenshots/seq.png" width="320" alt="SEQ running: five notes and a motion lane; RATE 1/16, GATE 60%, LENGTH 5 STEPS, MOTION AS RECORDED"></p>

**REC** with the transport stopped, then keys: notes, one step each (**SEL**: a rest). **PLAY**. With PLAY running and REC
on, every knob you turn is recorded into one of **4 motion lanes** and played back on every pass: record the PULSE, the
FORMANT, the MASK, an effect's MIX... RATE (1/8, 1/16, 1/32), GATE, LENGTH (1–32), MOTION (OFF, HALF, AS RECORDED,
DOUBLE, BACKWARDS). The SEQ and the motion are not saved with the sound.

## GLO: the key, the scale, PURE and CONCERT

<p align="center"><img src="screenshots/glo.png" width="320" alt="GLO: the key C and the scale MINOR PENT on a keyboard; KEY C, SCALE MINOR PENT, SCALE ON, PURE OFF"> <img src="screenshots/glo2.png" width="320" alt="GLO 2: TEMPO 100 BPM, CONCERT A = 440, MIDI CH OMNI, SYNC AUTO"></p>

- **KEY**: the tonic. The KEY CHORD and KEY DRONE resonators are tuned to it.
- **The keyboard on GLO chooses the KEY** (on the GLO pages only: the keys play no notes there). The **SEQ and the ARP
  move with it**, by the nearest way. The footer says how far they moved.
- **SCALE**: 48 scales (the classics, the modes, pentatonics, ragas, maqam-like, Japanese, just intonation...).
  CEPHEID starts in **MINOR PENT**.
- **SCALE ON / OFF**: ON, every key plays the nearest note of the scale (no wrong notes), the very last step after the
  keys, MIDI, the ARP and the SEQ. **OFF: every key plays exactly the note it is.**
- **PURE**: each note tuned as a pure interval against the tonic: chords and resonators ring without beating. OFF: the
  piano's tuning.
- **GLO 2**: **TEMPO** (the ARP and the SEQ), **CONCERT** (the whole instrument ±50 cents), **MIDI CH**, **SYNC** (AUTO: a
  MIDI clock leads; INTERNAL: CEPHEID's own tempo).

## The sounds

| | |
| --- | --- |
| **FIRST LIGHT** | A soft tone: sine blips in a HANN window at TONE, a little of every effect. Where to start. |
| **DELTA CEPHEI** | The rhythm: plucked blips about twice a second (on C4), the HARMONICS resonators ringing between them, a half-pulse delay. Play chords. |
| **POLARIS** | A slow, breathy drone: TWIN blips with lots of DRIFT and SPREAD, a long spring, the formant moving by itself. |
| **VOWEL STAR** | MONO, at TONE: TWIN in a GAUSS window, five waves a blip: a voice; the LFO opens and closes the vowel. GLIDE. |
| **DUST LANES** | BELL blips, half of them left out by chance, the BELL resonators ringing, a drippy spring. |
| **BINARY** | MONO, a buzzy saw at TONE, every other blip only a GHOST (1 IN 2): an octave down, growling. A short delay. |
| **HEARTBEAT** | A slow 5 IN 8 pattern, the KEY CHORD resonators ringing long: a pulse in the key, whatever you play. |
| **SUPERGIANT** | Square blips swelling and rising (SWELL, SWEEP up), spread wide, a big spring with the FIFTHS resonators. |

## Safe for your ears

The output goes through a DC blocker and a smooth peak limiter, with a hard stop at about −6 dB behind it. Below the
limiter nothing bends the sound: no soft clipping anywhere, so a chord stays clean. The more voices sound at once, the
quieter each one is, so a chord held with HOLD is about as loud as a single note. Short blips at a slow PULSE are made a
little louder (up to +6 dB) so a rhythm keeps up with a tone. The resonators turn down what goes into them when they
ring too hot (a tone fed into a long RING), so they never clip.

The sound check (`tests/sound_check.py`) plays everything turned up at once (four voices at TONE, every effect at full,
DRIFT, SPREAD, the LFO, a fast arp), at TONE and at RHYTHM, and five notes held in every sound: the peak stays under
the ceiling. The HOME light comes on while the limiter is pulling hard.

## MIDI

Notes in (on MIDI CH) play the voices; the keys go out. **CC 1** (mod wheel): LFO depth. **CC 20**: PULSE. **CC 21**:
FORMANT. **CC 22**: MASK. **CC 23**: DRIFT. **CC 64** (sustain pedal): HOLD. **CC 80**: DIVE (64 and up: diving). CC 7:
the volume. Program change: the sound. Clock in: the tempo and the transport (SYNC AUTO).
