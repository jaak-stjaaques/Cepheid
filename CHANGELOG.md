# Changelog

## 0.0.1

The first CEPHEID, on Dinghy (taken from ROSIN 0.0.2's platform): a pulsar synth. See
[the operator manual](docs/OPERATOR-MANUAL.md).

- **The pulse**: every note a train of blips and silences. **PULSE** from TONE down by up to 11 octaves; **FORMANT**
  X1.0 to X32, following the key; **MASK** (12 patterns and chances), **DRIFT**.
- **The pulsaret**: 7 SHAPES, 6 WINDOWS, 1 to 8 CYCLES, SWEEP up or down.
- **The train**: POLY 4 (each voice at its own rate: polyrhythms) or MONO with GLIDE; SPREAD; GHOST.
- **SEL**: tap for HOLD, hold for DIVE (five octaves down while held).
- **The effects, in series**: a RESONATOR bank (7 chords, on the note or on the key), a DELAY locked to the pulse
  (1/4 to 3 pulses, gliding with the note), a SPRING reverb (two springs, SIZE, DECAY, DRIP).
- ENV (ADSR), an LFO (FORMANT, PULSE, PITCH, DELAY), the ARP with LATCH, a 32-step SEQ with 4 motion lanes, 48 scales,
  PURE, 8 factory sounds and 8 USER slots, MIDI (CC 20-23, the sustain pedal for HOLD, CC 80 for DIVE).
- The levels: the more voices sound at once, the quieter each (a chord on HOLD is as loud as one note, no distortion);
  the resonators turn their input down before they clip; sparse blips lifted up to +8 dB (not +12).
- The sound check: the pitch of every key, the pulse's rate, the masks, the polyrhythm, HOLD, DIVE, every shape and
  window, each effect, every sound, five notes held in every sound, and the worst case under the ceiling.
