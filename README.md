# CEPHEID

<p align="center">
  <img src="docs/screenshots/boot.png" width="320" alt="CEPHEID boot screen: a gold star with blue rings round it, close and bright, far and faint; under it a row of small blips with one missing">
  <img src="docs/screenshots/home.png" width="320" alt="HOME page at a slow pulse: the star, a train of short blips with silence between them, G4 2.5 HZ 1.5 KHZ; PULSE, FORMANT, MASK, DRIFT">
</p>
<p align="center">
  <img src="docs/screenshots/pulsaret.png" width="320" alt="EDIT PULSARET page: one blip drawn large, three sine waves dying away inside a PLUCK window; SHAPE, WINDOW, CYCLES, SWEEP">
  <img src="docs/screenshots/resonator.png" width="320" alt="FX RESONATOR page: four resonators on a line of pitches, ringing; CHORD HARMONICS, RING, BRIGHT, MIX">
</p>

> [!WARNING]
> Tested on a real FM-1, but use at your own risk.

CEPHEID is a **pulsar synth** for the **M‑VAVE FM‑1**. Every note is a train of short blips with silence between
them. Slow, you hear each blip: a rhythm. Fast, they blur into a tone. Turn one knob and a rhythm becomes a note, or a
note falls apart into a rhythm; the blips keep their colour all the way. *A Cepheid*: a star that breathes, brightening
and dimming in a steady rhythm.

- **PULSE**: how often the blips come, from **TONE** (at the key's own pitch) down by up to 11 octaves (a blip every
  few seconds). Each voice pulses at its own note's rate: a chord played slowly is a **polyrhythm**.
- **The pulsaret**, one blip: its **FORMANT** (the waves' pitch inside it, up to 5 octaves over the key, following the
  key, not the pulse), **SHAPE** (SINE, TRIANGLE, SAW, SQUARE, TWIN, BELL, NOISE), **WINDOW** (BOX, HANN, GAUSS, PLUCK,
  SWELL, PLATEAU), **CYCLES** (1 to 8 waves a blip) and **SWEEP** (the waves rise or fall inside each blip).
- **MASK**: blips left out, by a pattern (1 IN 2, 5 IN 8, BURST...) or by chance, or let through softly (**GHOST**).
  **DRIFT**: each blip a little early or late. **SPREAD**: each blip somewhere else between left and right.
- **SEL**: tap for **HOLD** (the notes go on), hold for **DIVE** (every pulse sinks five octaves while you hold: a tone
  falls apart into blips, then comes back).
- **Three effects in series**, none of them the usual reverb or echo: a **RESONATOR** bank (four resonators the blips
  strike, tuned on the note or on the key), a **DELAY locked to the pulse** (its echoes land a fraction of a pulse later,
  in the silences, and follow the note you play), a **SPRING** reverb (two springs, their drip).
- Four voices (or one, with GLIDE), an ADSR, an LFO (FORMANT, PULSE, PITCH, DELAY), the ARP (LATCH: hold ARP), a 32-step
  SEQ with 4 lanes of recorded knob moves; 48 scales at the end; 8 sounds and 8 USER slots. Every button does what it
  says; one page each.
- **Dinghy inside**: MIDI clock sync, MIDI in and out, USB audio, FM‑1 Mirror, the backup page.

[Read the operator manual](docs/OPERATOR-MANUAL.md) · [Credits and licenses](LICENSING.md) · [Changelog](CHANGELOG.md)

**Version 0.0.1** builds as `cepheid_0.0.1.fwsc` (on the `build` branch; a tagged release: `cepheid-0.0.1.fwsc`). The
host tests and the sound check pass.

## Build

CEPHEID builds like [Dinghy](https://github.com/zvenson/dinghy), the platform it is written on: Python 3 with Pillow,
the JieLi toolchain (`tools/get_toolchain.sh`) and three files of the JieLi AC79 SDK, then `sh build.sh` (macOS:
through Docker). `sh tests/run_host.sh` runs CEPHEID on your computer: the screens as PNG, the sound as WAV;
`python3 tests/sound_check.py` checks the pitch, the pulse and its masks, the polyrhythm, HOLD and DIVE, every shape and
window, each effect, every sound and the worst case.
Every push to `main` builds the package on GitHub and leaves it on the `build` branch. A release is a pull request that
raises the version and adds to the changelog: merging it tags it and publishes the release.

## Credits

CEPHEID is written on [Dinghy](https://github.com/zvenson/dinghy) by zvenson (its platform, MIDI clock sync, MIDI,
mirror and backup kit), which carries the [Felucca](https://github.com/hugelton/Felucca) and
[SLOOP](https://github.com/isod89/sloop-fm1) platform work, as [ROSIN](https://github.com/jaak-stjaaques/Rosin) has
it. The scales, the ARP, the SEQ, the motion lanes and the look of the pages come from ROSIN,
[SKIRL](https://github.com/jaak-stjaaques/Skirl), [LARSEN](https://github.com/jaak-stjaaques/Larsen),
[SINEFX](https://github.com/jaak-stjaaques/SineFx), [SWELL](https://github.com/jaak-stjaaques/Swell),
[LOOPHEADS](https://github.com/jaak-stjaaques/LOOPHEADS-public) and [BUOY](https://github.com/jaak-stjaaques/BUOY). The
screen font is [IBM Plex Mono](https://github.com/IBM/plex). Pulsar synthesis is Curtis Roads' (with Alberto de Campo's
PulsarGenerator), named after the pulsars of radio astronomy.

The firmware is distributed under [GPL-3.0-only](LICENSE). The [full credits](LICENSING.md) keep the upstream notices
and list the separately licensed assets.
