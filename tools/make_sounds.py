"""Generate the game's sound effects (16-bit mono WAV) into SourceCode/assets/sound/.

Every sound is synthesized from sine / square / triangle waves and noise, so the files are our own work.
Run from anywhere:  python tools/make_sounds.py
Needs numpy. The template's own Arrow.wav, growl.wav and BackgroundMusic.ogg are not touched.
"""
import os
import wave

import numpy as np

RATE = 44100
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "SourceCode", "assets", "sound")
rng = np.random.default_rng(21)


def time(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def phase(freq):
    """Phase (radians) of a tone whose frequency changes per sample."""
    return 2 * np.pi * np.cumsum(freq) / RATE


def sine(freq):
    return np.sin(phase(freq))


def triangle(freq):
    return 2 / np.pi * np.arcsin(np.sin(phase(freq)))


def soft_square(freq, hardness=4.0):
    """A square wave with rounded edges (less harsh than a real one)."""
    return np.tanh(hardness * np.sin(phase(freq))) / np.tanh(hardness)


def noise(n):
    return rng.uniform(-1, 1, n)


def lowpass(x, cutoff):
    """One-pole low-pass filter; cutoff (Hz) may be a number or one value per sample."""
    cutoff = np.broadcast_to(np.asarray(cutoff, dtype=float), x.shape)
    a = 1 - np.exp(-2 * np.pi * cutoff / RATE)
    y = np.empty_like(x)
    acc = 0.0
    for i in range(len(x)):
        acc += a[i] * (x[i] - acc)
        y[i] = acc
    return y


def highpass(x, cutoff):
    return x - lowpass(x, cutoff)


def decay(n, seconds):
    """Exponential fade that loses about 99% of its level after `seconds`."""
    return np.exp(-np.arange(n) / RATE * 4.6 / seconds)


def attack_release(n, attack, release):
    """Linear rise over `attack` seconds, then linear fall to 0 over the last `release` seconds."""
    env = np.ones(n)
    a = max(1, int(attack * RATE))
    r = max(1, int(release * RATE))
    env[:a] = np.linspace(0, 1, a)
    env[-r:] *= np.linspace(1, 0, r)
    return env


def sweep(n, start, end, curve=1.0):
    """Frequencies going from start to end (exponentially), curve > 1 lingers near the start."""
    s = np.linspace(0, 1, n) ** curve
    return start * (end / start) ** s


def place(total, part, at):
    """Add `part` into an array of `total` seconds, starting `at` seconds."""
    out = np.zeros(int(total * RATE))
    i = int(at * RATE)
    j = min(len(out), i + len(part))
    out[i:j] += part[: j - i]
    return out


def note(freq, seconds, wave_fn=triangle, decay_s=None):
    n = int(seconds * RATE)
    tone = wave_fn(np.full(n, float(freq)))
    env = decay(n, decay_s if decay_s else seconds)
    return tone * env * attack_release(n, 0.004, 0.01)


def save(name, x, peak):
    x = np.asarray(x, dtype=float)
    # tiny fades so no sound starts or stops with a click
    fade = min(len(x) // 4, int(0.003 * RATE))
    if fade > 0:
        x[:fade] *= np.linspace(0, 1, fade)
        x[-fade:] *= np.linspace(1, 0, fade)
    x = x / max(1e-9, np.max(np.abs(x))) * peak
    data = (np.clip(x, -1, 1) * 32767).astype("<i2")
    path = os.path.join(OUT, name)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())
    print(f"{name:18s} {len(x) / RATE:5.2f} s")


# ---- combat ----
def sword_swing():
    n = int(0.22 * RATE)
    cutoff = np.concatenate([sweep(n // 2, 700, 3800), sweep(n - n // 2, 3800, 900)])
    whoosh = highpass(lowpass(noise(n), cutoff), 300)
    return whoosh * attack_release(n, 0.06, 0.14)


def hit():
    n = int(0.12 * RATE)
    thud = sine(sweep(n, 190, 60)) * decay(n, 0.1)
    crack = lowpass(noise(n), 2500) * decay(n, 0.025)
    return thud + 0.8 * crack


def hurt():
    n = int(0.32 * RATE)
    t = np.arange(n) / RATE
    freq = sweep(n, 430, 150) * (1 + 0.04 * np.sin(2 * np.pi * 28 * t))
    return lowpass(soft_square(freq, 3), 2200) * decay(n, 0.3)


def block():
    n = int(0.28 * RATE)
    ring = sum(a * sine(np.full(n, f)) * decay(n, d) for f, a, d in
               [(1180, 1.0, 0.25), (1830, 0.6, 0.18), (2610, 0.4, 0.12), (3950, 0.25, 0.08)])
    click = highpass(noise(n), 1500) * decay(n, 0.01)
    return ring + 0.6 * click


def explosion():
    n = int(0.8 * RATE)
    rumble = lowpass(noise(n), sweep(n, 2800, 140, 0.6)) * decay(n, 0.75)
    thump = sine(sweep(n, 90, 38)) * decay(n, 0.35)
    return rumble * 1.4 + thump


def cast():
    n = int(0.38 * RATE)
    t = np.arange(n) / RATE
    tone = sine(sweep(n, 620, 260)) * (0.6 + 0.4 * np.sin(2 * np.pi * 22 * t))
    air = lowpass(noise(n), 1200)
    return (tone * 0.8 + air * 0.5) * attack_release(n, 0.05, 0.25)


# ---- pickups and power ----
def pickup():
    n = int(0.07 * RATE)
    return triangle(sweep(n, 1250, 1900)) * decay(n, 0.07)


def heal():
    return place(0.4, note(880, 0.16, sine), 0) + place(0.4, note(1318.5, 0.3, sine), 0.08)


def potion():
    total = 0.55
    out = np.zeros(int(total * RATE))
    for at in (0.0, 0.06, 0.13, 0.19):
        n = int(0.06 * RATE)
        bubble = sine(sweep(n, rng.uniform(260, 340), rng.uniform(650, 800))) * decay(n, 0.06)
        out += place(total, bubble * 0.8, at)
    for i, f in enumerate((1046.5, 1318.5, 1568.0)):
        out += place(total, note(f, 0.25, sine) * 0.6, 0.26 + 0.05 * i)
    return out


def level_up():
    total = 0.75
    out = np.zeros(int(total * RATE))
    for i, f in enumerate((523.25, 659.25, 783.99)):
        out += place(total, note(f, 0.1, lambda fr: soft_square(fr, 2)) * 0.7, 0.085 * i)
    out += place(total, note(1046.5, 0.5, lambda fr: soft_square(fr, 2)) * 0.8, 0.255)
    out += place(total, note(1568.0, 0.45, sine) * 0.3, 0.255)
    return lowpass(out, 5000)


def ultimate():
    n = int(0.85 * RATE)
    rise = soft_square(sweep(n, 180, 1100, 1.6), 2.5)
    rise = lowpass(rise, sweep(n, 600, 5000)) * attack_release(n, 0.05, 0.25)
    air = lowpass(noise(n), sweep(n, 500, 6000)) * attack_release(n, 0.3, 0.3)
    shimmer = place(0.85, note(1568.0, 0.3, sine) + note(2093.0, 0.3, sine), 0.55)
    return rise * 0.7 + air * 0.4 + shimmer * 0.5


# ---- menus and endings ----
def menu_move():
    n = int(0.045 * RATE)
    return soft_square(np.full(n, 880.0), 2) * decay(n, 0.04)


def menu_select():
    return place(0.18, note(660, 0.07, lambda f: soft_square(f, 2)), 0) + \
        place(0.18, note(990, 0.11, lambda f: soft_square(f, 2)), 0.06)


def victory():
    total = 1.8
    out = np.zeros(int(total * RATE))
    melody = [(392.0, 0.0), (523.25, 0.14), (659.25, 0.28), (783.99, 0.42)]
    for f, at in melody:
        out += place(total, note(f, 0.16, lambda fr: soft_square(fr, 2)) * 0.7, at)
    for f in (523.25, 659.25, 783.99, 1046.5):
        out += place(total, note(f, 1.2, triangle, 1.1) * 0.5, 0.6)
    return lowpass(out, 4500)


def game_over():
    total = 1.9
    out = np.zeros(int(total * RATE))
    for i, f in enumerate((392.0, 369.99, 349.23)):
        out += place(total, note(f, 0.32, triangle, 0.5), 0.3 * i)
    n = int(1.0 * RATE)
    t = np.arange(n) / RATE
    last = triangle(329.63 * (1 + 0.012 * np.sin(2 * np.pi * 5 * t))) * decay(n, 1.0) * attack_release(n, 0.01, 0.2)
    out += place(total, last, 0.9)
    return out


SOUNDS = [
    ("sword_swing.wav", sword_swing, 0.55),
    ("hit.wav", hit, 0.6),
    ("hurt.wav", hurt, 0.6),
    ("block.wav", block, 0.45),
    ("explosion.wav", explosion, 0.7),
    ("cast.wav", cast, 0.45),
    ("pickup.wav", pickup, 0.35),
    ("heal.wav", heal, 0.45),
    ("potion.wav", potion, 0.5),
    ("level_up.wav", level_up, 0.5),
    ("ultimate.wav", ultimate, 0.6),
    ("menu_move.wav", menu_move, 0.3),
    ("menu_select.wav", menu_select, 0.4),
    ("victory.wav", victory, 0.55),
    ("game_over.wav", game_over, 0.55),
]

if __name__ == "__main__":
    for name, make, peak in SOUNDS:
        save(name, make(), peak)
