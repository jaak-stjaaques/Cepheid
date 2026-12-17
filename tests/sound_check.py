#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CEPHEID's sound check: the firmware on the computer (the host build), driven through the FM-1's panel.

  python3 tests/sound_check.py

  PITCH     every key, PULSE at TONE, FORMANT X1.0, one SINE wave in a BOX window (a plain sine), the effects and
            the scale off: the pitch against the key, in cents
  RHYTHM    PULSE turned down: C4 blips at its own pitch divided by 2^octaves; MASK 1 IN 2 halves them, DUST leaves
            out most of them
  POLY      a C, an E and a G at RHYTHM: three rates at once (a polyrhythm), more blips than one note alone
  HOLD      SEL tapped: the notes go on after the keys are let go; tapped again: they end. Five notes held in every
            sound: about as loud as one (within 6 dB), under the ceiling
  DIVE      SEL held at TONE: the pulse sinks to a rhythm you can count; let go, it comes back to a tone
  SHAPES    every SHAPE and every WINDOW heard, under the ceiling
  EFFECTS   each effect alone: the RESONATOR rings on after the note, the DELAY repeats a pulse later, the SPRING
            sounds after the note
  SOUNDS    every factory sound: a chord, then a phrase. LEVEL (RMS while it plays), PEAK, DC
  WORST     everything up: four voices of TWIN at TONE, every effect full, DRIFT, SPREAD, the LFO, a fast arp
  LATCH     hold ARP: the arpeggio goes on once the keys are let go
  TRANSPOSE a key pressed on the GLO page moves the KEY, and the SEQ with it
A scenario FAILS when PEAK > 17500 (the soft ceiling sits at 16000), the DC > 300, a pitch is off by more than 4 cents,
a sound is silent, or something above does not happen. The WAVs: build/host/check/."""
import array
import math
import subprocess
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build/host/check"
BIN = OUT / "dinghy"
FS = 44100

OCT_DN, OCT_UP, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC = range(14)
E_SEL, E_ALG, K1, K2, K3, K4, E_PRE = range(7)
FACTORY = ["FIRST LIGHT", "DELTA CEPHEI", "POLARIS", "VOWEL STAR", "DUST LANES", "BINARY", "HEARTBEAT", "SUPERGIANT"]
C4, E4, G4 = 1 << 7, 1 << 11, 1 << 14
fails = []


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cc", "-O2", "-Wall", "-Wno-unused-function", "-DDINGHY_HOST", '-DAPP_VER="check"',
                    "-Ifirmware/hal", "-Ifirmware/src", "-Ifirmware/gen", "-o", str(BIN), "firmware/src/dinghy.c"],
                   cwd=ROOT, check=True)


def run(name, lines, end):
    script = OUT / f"{name}.txt"
    script.write_text("\n".join(lines + [f"{end} end"]) + "\n")
    subprocess.run([str(BIN), str(OUT / name), str(script)], cwd=ROOT, check=True, capture_output=True, text=True)
    with wave.open(str(OUT / f"{name}.wav")) as w:
        a = array.array("h", w.readframes(w.getnframes()))
    return a[0::2]


def rms(x):
    return math.sqrt(sum(v * v for v in x) / len(x)) if x else 0.0


def seg(a, t0, t1):
    return a[int(t0 * FS):int(t1 * FS)]


def freq(x):
    """The frequency of a clean tone: upward zero crossings, interpolated."""
    c = []
    for i in range(1, len(x)):
        if x[i - 1] < 0 <= x[i]:
            c.append(i - 1 + (-x[i - 1]) / (x[i] - x[i - 1]))
    return (len(c) - 1) * FS / (c[-1] - c[0]) if len(c) > 2 else 0.0


def cents(f, midi):
    return 1200 * math.log2(f / (440 * 2 ** ((midi - 69) / 12))) if f > 0 else 9999.0


def blips(x, gap=0.02, thr=None):
    """How many blips: the moments the sound rises out of silence (an envelope over 1 ms, a rise past THR after at least
    GAP of quiet)."""
    env, n, quiet, step = [], 0, gap * FS, 44
    for i in range(0, len(x) - step, step):
        env.append(max(abs(v) for v in x[i:i + step]))
    top = max(env) if env else 0
    thr = thr or top * 0.25
    q = quiet
    for e in env:
        if e > thr:
            if q >= quiet:
                n += 1
            q = 0
        elif e < thr * 0.3:
            q += step
    return n


def check(ok, what):
    print(("  ok    " if ok else "  FAIL  ") + what)
    if not ok:
        fails.append(what)


# DRY: the effects off (RESONATOR, DELAY, SPRING: MIX 0; FX left on its first page), DRIFT and SPREAD off
DRY = ["100 btn 2", f"110 enc {K4} -50", "120 btn 2", f"130 enc {K4} -50", "140 btn 2", f"150 enc {K4} -50",
       "155 btn 2", "160 btn 8", f"170 enc {K4} -50", "180 btn 6", "190 btn 6", f"200 enc {K3} -50", "210 btn 8"]
# PLAIN: a plain sine: FORMANT X1.0, SINE, BOX, one wave; the scale off; PURE off
PLAIN = DRY + [f"300 enc {K2} -100", "320 btn 6", "330 btn 6", f"340 enc {K2} -9", f"350 enc {K3} -9",
               "400 btn 7", f"420 enc {K3} -1", f"440 enc {K4} -1", "460 btn 8"]


def pitch():
    print("PITCH")
    lines, t = list(PLAIN), 1000
    for k in range(27):
        lines += [f"{t} keys {1 << k}", f"{t + 400} keys 0"]
        t += 500
    a = run("pitch", lines, t + 200)
    worst = 0.0
    for k in range(27):
        t0 = 1.0 + k * 0.5
        c = cents(freq(seg(a, t0 + 0.12, t0 + 0.38)), 53 + k)
        worst = max(worst, abs(c))
        if abs(c) > 4:
            print(f"    key {k}: {c:+.1f} cents")
    check(worst <= 4, f"27 keys at TONE: the worst {worst:.1f} cents off")


def rate_hz(midi, pulse):
    return 440 * 2 ** ((midi - 69) / 12) / 2 ** (pulse * 11 * 256 // 100 / 256)


def rhythm():
    print("RHYTHM")
    base = DRY + [f"300 enc {K1} 50", "1000 keys 0x80"]
    want = rate_hz(60, 50) * 4.0
    a = run("rhythm", base, 6000)
    n = blips(seg(a, 1.5, 5.5))
    check(abs(n - want) <= 1.5, f"PULSE 50: C4 blips {n} times in 4 s (want {want:.1f}: {rate_hz(60, 50):.2f} Hz)")
    b = run("mask2", base + [f"400 enc {K3} 1"], 6000)
    m = blips(seg(b, 1.5, 5.5))
    check(abs(m - want / 2) <= 1.5, f"MASK 1 IN 2: {m} blips (want {want / 2:.1f})")
    c = run("dust", base + [f"400 enc {K3} 11"], 6000)
    d = blips(seg(c, 1.5, 5.5), thr=max(abs(v) for v in seg(a, 1.5, 5.5)) * 0.25)
    check(d < want * 0.35, f"MASK DUST: {d} blips of about {want:.0f}")
    g = run("ghost", base + [f"400 enc {K3} 1", "500 btn 6", "510 btn 6", "520 btn 6", f"530 enc {K4} 50"], 6000)
    lo = rms(seg(b, 1.5, 5.5))
    hi = rms(seg(g, 1.5, 5.5))
    check(hi > lo * 1.15, f"GHOST 100%: the blips MASK leaves out sound softly (RMS {lo:.0f} -> {hi:.0f})")


def poly():
    print("POLY")
    one = run("poly1", DRY + [f"300 enc {K1} 50", "1000 keys 0x80"], 6000)
    three = run("poly3", DRY + [f"300 enc {K1} 50", f"1000 keys {C4 | E4 | G4}"], 6000)
    n1, n3 = blips(seg(one, 1.5, 5.5), gap=0.008), blips(seg(three, 1.5, 5.5), gap=0.008)
    check(n3 > n1 * 1.8, f"C, E, G at RHYTHM: {n3} blips in 4 s against {n1} for C alone (three rates at once)")


def hold():
    print("HOLD")
    a = run("hold", DRY + ["500 btn 3", "1000 keys 0x80", "1500 keys 0", "3000 btn 3"], 5000)
    held, gone = rms(seg(a, 2.0, 2.9)), rms(seg(a, 4.2, 4.9))
    check(held > 500 and gone < 30, f"SEL: the note goes on with the key let go (RMS {held:.0f}); SEL again: it ends ({gone:.0f})")
    # five notes held (the fifth takes a voice) against one: about as loud, under the ceiling, in every sound
    for i, name in enumerate(FACTORY):
        pre = [f"100 enc {E_PRE} {i}"] if i else []
        one = run(f"hold1_{i}", pre + ["1000 keys 0x80", "5000 keys 0"], 5500)
        keys = [1, 1 << 3, 1 << 26, 1 << 12, 1 << 4]
        lines = pre + ["800 btn 3"]
        for k, bit in enumerate(keys):
            lines += [f"{1000 + k * 200} keys {bit}", f"{1100 + k * 200} keys 0"]
        five = run(f"hold5_{i}", lines, 5500)
        a, b = loud(seg(one, 2.5, 5.0)), loud(seg(five, 2.5, 5.0))
        pk = max(abs(v) for v in five)
        db = 20 * math.log10(max(b, 1) / max(a, 1))
        check(db < 6 and pk <= 17500, f"{name:14s} five notes held: {db:+.1f} dB against one note, PEAK {pk}")


def dive():
    print("DIVE")
    a = run("dive", DRY + ["1000 keys 0x80", "2000 btndown 3", "6000 btnup 3", "9500 keys 0"], 10000)
    tone = blips(seg(a, 1.3, 1.9), gap=0.01)
    deep = blips(seg(a, 4.5, 5.9), gap=0.01)
    back = blips(seg(a, 8.6, 9.4), gap=0.01)
    check(tone <= 1 and 3 <= deep <= 16 and back <= 1,
          f"at TONE: no single blips ({tone}); SEL held: {deep} blips in 1.4 s (C4 five octaves down: 8.2 Hz); "
          f"let go: a tone again ({back})")


def shapes():
    print("SHAPES")
    worst, quiet = 0, 99999
    for s in range(7):
        a = run(f"shape{s}", DRY + ["300 btn 6", "310 btn 6", f"320 enc {K1} {s}", f"1000 keys {C4 | G4}"], 2500)
        pk, lv = max(abs(v) for v in a), rms(seg(a, 1.3, 2.3))
        worst, quiet = max(worst, pk), min(quiet, lv)
    for w in range(6):
        a = run(f"window{w}", DRY + ["300 btn 6", "310 btn 6", f"320 enc {K2} {w - 1}", f"1000 keys {C4 | G4}"], 2500)
        pk, lv = max(abs(v) for v in a), rms(seg(a, 1.3, 2.3))
        worst, quiet = max(worst, pk), min(quiet, lv)
    check(worst <= 17500 and quiet > 300, f"7 SHAPES, 6 WINDOWS: the loudest PEAK {worst}, the quietest RMS {quiet:.0f}")


def effects():
    print("EFFECTS")
    note = [f"300 enc {K1} 50", "1000 keys 0x80", "1300 keys 0"]
    dry = run("fx_dry", DRY + note, 4000)
    res = run("fx_res", DRY + note + ["400 btn 2", f"410 enc {K4} 40", f"420 enc {K2} 20", "430 btn 8"], 4000)
    dly = run("fx_dly", DRY + note + ["400 btn 2", "410 btn 2", f"420 enc {K4} 40", f"430 enc {K2} 20", "440 btn 8"], 4000)
    spr = run("fx_spr", DRY + note + ["400 btn 2", "410 btn 2", "420 btn 2", f"430 enc {K4} 50", f"440 enc {K2} 20", "450 btn 8"], 4000)
    tail = [rms(seg(x, 1.6, 2.4)) for x in (dry, res, dly, spr)]
    check(tail[1] > tail[0] * 4 + 20, f"RESONATOR: it rings on after the note (RMS {tail[1]:.0f}, dry {tail[0]:.0f})")
    check(tail[2] > tail[0] * 4 + 20, f"DELAY: the repeats after the note (RMS {tail[2]:.0f})")
    check(tail[3] > tail[0] * 4 + 20, f"SPRING: it rings on after the note (RMS {tail[3]:.0f})")
    for name, x in (("RESONATOR", res), ("DELAY", dly), ("SPRING", spr)):
        pk = max(abs(v) for v in x)
        check(pk <= 17500, f"{name} alone: PEAK {pk}")


def loud(x):
    """How loud it sounds: the 90th percentile of the RMS over 50 ms windows (a click train is judged by its clicks)."""
    w = int(0.05 * FS)
    r = sorted(rms(x[i:i + w]) for i in range(0, len(x) - w, w))
    return r[int(len(r) * 0.9)] if r else 0.0


def measure(name, a, t0, t1):
    s = seg(a, t0, t1)
    lev, peak, dc, ld = rms(s), max(abs(v) for v in a), sum(s) / max(1, len(s)), loud(s)
    ok = peak <= 17500 and abs(dc) <= 300 and ld > 600   # (600: far from silent; a sparse click train sits near it)
    check(ok, f"{name:15s} LOUD {ld:6.0f}  LEVEL {lev:6.0f}  PEAK {peak:6d}  DC {dc:+5.0f}")
    return ld


def sounds():
    print("SOUNDS")
    phrase = [C4, E4, G4, 1 << 19, G4, 1 << 9, C4]
    levels = []
    for i, name in enumerate(FACTORY):
        lines = [f"100 enc {E_PRE} {i}"] if i else []
        lines += [f"1000 keys {C4 | E4 | G4}", "3500 keys 0"]
        t = 4000
        for k in phrase:
            lines += [f"{t} keys {k}"]
            t += 450
        lines += [f"{t} keys 0"]
        a = run(f"sound{i}", lines, t + 3000)
        levels.append(measure(name, a, 1.0, t / 1000))
    lo, hi = min(levels), max(levels)
    # (a train of blips measures lower than a tone that sounds as loud: their peaks are as high, the silence between
    # them pulls the RMS down)
    check(hi / lo < 5.6, f"the sounds as loud as each other within 15 dB ({20 * math.log10(hi / lo):.1f} dB apart)")


def worst():
    print("WORST")
    lines = [f"100 enc {K2} -50", f"120 enc {K3} 8", f"140 enc {K4} 50",
             "200 btn 6", f"220 enc {K1} 4", f"240 enc {K3} 8", f"260 enc {K4} 50",
             "300 btn 6", f"320 enc {K3} 50", f"340 enc {K4} 50",
             "400 btn 4", f"420 enc {K3} 50", f"440 enc {K4} 50",
             "500 btn 2", f"520 enc {K2} 50", f"540 enc {K4} 50",
             "600 btn 2", f"620 enc {K2} 50", f"640 enc {K4} 50",
             "700 btn 2", f"720 enc {K2} 50", f"740 enc {K3} 50", f"760 enc {K4} 50",
             "800 btn 5", "820 btn 5", f"840 enc {K3} 50",
             "900 btn 10", "950 btn 10", f"960 enc {K2} 6",
             "1000 btn 8", "1100 btn 3", "1500 keys 0x84881"]
    a = run("worst", lines + ["9000 keys 0", "9100 btn 3"], 14000)
    measure("EVERYTHING", a, 2.0, 9.0)
    b = run("worst_rhythm", lines + [f"1200 enc {K1} 60", "9000 keys 0", "9100 btn 3"], 14000)
    measure("EVERYTHING SLOW", b, 2.0, 9.0)


def latch():
    print("LATCH")
    base = DRY + ["1000 btn 10", "1050 btn 10"]
    on = run("latch", base + ["1100 btndown 10", "1900 btnup 10", f"2000 keys {1 << 12}", "2300 keys 0"], 4500)
    off = run("nolatch", base + [f"2000 keys {1 << 12}", "2300 keys 0"], 4500)
    a, b = rms(seg(on, 3.0, 4.2)), rms(seg(off, 3.0, 4.2))
    check(a > 300 and b < a / 50, f"hold ARP: the ARP plays on after the keys are let go (RMS {a:.0f}; unlatched: {b:.0f})")


def peak_hz(x, lo=200, hi=700):
    """The strongest frequency between lo and hi (Goertzel, 1 Hz apart, the peak interpolated; no numpy)."""
    x = list(x)
    n = len(x)
    w = [0.5 - 0.5 * math.cos(2 * math.pi * i / (n - 1)) for i in range(n)]
    x = [v * wi for v, wi in zip(x, w)]

    def power(f):
        c = 2 * math.cos(2 * math.pi * f / FS)
        s1 = s2 = 0.0
        for v in x:
            s1, s2 = v + c * s1 - s2, s1
        return s1 * s1 + s2 * s2 - c * s1 * s2

    best = max(range(lo, hi), key=power)
    y0, y1, y2 = (math.log(power(best + d) + 1e-9) for d in (-1, 0, 1))
    return best + 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2)


def onset_freqs(x, t0, t1):
    """The pitch of each note between t0 and t1 that starts out of silence (from 20 to 110 ms into it)."""
    a, out, i, n = seg(x, t0, t1), [], 0, int(0.005 * FS)
    while i < len(a) - int(0.12 * FS):
        if max(abs(v) for v in a[i:i + n]) > 1000 and (i < n or max(abs(v) for v in a[i - n:i]) < 50):
            out.append(freq(a[i + int(0.02 * FS):i + int(0.11 * FS)]))
            i += int(0.12 * FS)
        else:
            i += n
    return out


def transpose():
    print("TRANSPOSE")
    lines = PLAIN + ["600 btn 4", f"620 enc {K4} -50", f"640 enc {K3} 50",   # (ENV: no release, full sustain)
                     "900 btn 11", f"920 enc {K1} -1", f"950 enc {K2} -2", "1000 btn 13", f"1100 keys {1 << 12}",
                     "1200 keys 0", "1300 btn 13", "1400 btn 12", "4000 btn 7", f"4100 keys {1 << 21}", "4200 keys 0"]
    a = run("transpose", lines, 7500)
    f0, f1 = onset_freqs(a, 1.5, 3.9), onset_freqs(a, 4.6, 7.4)
    if not f0 or not f1:
        check(False, f"the SEQ plays, before and after the key on GLO ({len(f0)} and {len(f1)} notes heard)")
        return
    c = 1200 * math.log2(sum(f1) / len(f1) / (sum(f0) / len(f0)))
    check(abs(c - 200) < 5, f"a key on GLO (D, the key was C): the SEQ from {f0[0]:.1f} Hz to {f1[0]:.1f} Hz, {c:+.0f} cents (want +200)")


build()
pitch()
rhythm()
poly()
hold()
dive()
shapes()
effects()
sounds()
worst()
latch()
transpose()
print("\n" + ("ALL PASSED" if not fails else f"{len(fails)} FAILED"))
sys.exit(1 if fails else 0)
