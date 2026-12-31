"""Render kitchen cues offline with NumPy and the system's CMU Flite voices.

The in-game reader expects raw little-endian mono PCM16 at 22050 Hz. No
runtime speech engine or network is needed. Do not add a WAV header.
"""
import ctypes as c
from pathlib import Path

import numpy as np


RATE = 22050
OUT = Path(__file__).resolve().parents[1] / 'Content' / 'KitchenAudio'


class Wave(c.Structure):
    _fields_ = [('type', c.c_char_p), ('rate', c.c_int), ('frames', c.c_int),
                ('channels', c.c_int), ('samples', c.POINTER(c.c_int16))]


def shout(voice, text, contour):
    flite = c.CDLL('libflite.so.1')
    flite.flite_init()
    lib = c.CDLL(f'libflite_cmu_us_{voice}.so.1')
    register = getattr(lib, f'register_cmu_us_{voice}')
    register.argtypes, register.restype = [c.c_char_p], c.c_void_p
    speaker = register(None)
    flite.flite_text_to_wave.argtypes = [c.c_char_p, c.c_void_p]
    flite.flite_text_to_wave.restype = c.POINTER(Wave)
    wave = flite.flite_text_to_wave(text.encode('ascii'), speaker)
    try:
        w = wave.contents
        assert w.channels == 1 and w.rate == 16000 and 5000 < w.frames < 80000
        x = np.ctypeslib.as_array(w.samples, shape=(w.frames,)).astype(float)
    finally:
        flite.delete_wave.argtypes, flite.delete_wave.restype = [c.POINTER(Wave)], None
        flite.delete_wave(wave)
        unregister = getattr(lib, f'unregister_cmu_us_{voice}')
        unregister.argtypes, unregister.restype = [c.c_void_p], None
        unregister(speaker)
    # Keep quiet initial consonants. Remove leading/trailing synthesized pauses.
    active = np.flatnonzero(abs(x) > 24)
    x = x[max(0, active[0]-320):active[-1]+640]
    # Vary speed and pitch together for a startled upward inflection.
    speed = np.interp(np.linspace(0, 1, len(x)), np.linspace(0, 1, len(contour)), contour)
    t = np.cumsum(1 / (16000 * speed))
    return np.interp(np.arange(0, t[-1], 1 / RATE), t, x)


def shriek():
    # Short breathy, cracking /a/ sound. Move the formants as the mouth opens.
    t = np.arange(round(.76 * RATE)) / RATE
    rng = np.random.default_rng(741)
    hiss = rng.standard_normal(len(t))
    f0 = np.interp(t, [0, .08, .17, .33, .37, .43, .57, .76],
                   [310, 560, 695, 610, 480, 645, 530, 285])
    phase = 2 * np.pi * np.cumsum(f0 + 18*np.sin(53*t) + 24*hiss) / RATE
    x = .06 * hiss
    for harmonic in range(1, 15):
        f = f0 * harmonic
        weight = .38 / harmonic
        for center, width, gain in [(870, 185, .9), (1430, 245, .61), (2960, 340, .28)]:
            weight += gain * np.exp(-.5*((f-center+105*np.cos(12*t))/width)**2)
        x += weight * np.sin(harmonic * phase)
    return x * np.interp(t, [0, .046, .21, .36, .41, .52, .69, .76],
                         [0, .66, 1, .2, .86, .6, .18, 0])


def save(name, x):
    x -= np.mean(x)
    x = np.tanh(x / (4 * np.std(x)))
    fade = np.linspace(0, 1, 120)
    x[:120] *= fade
    x[-120:] *= fade[::-1]
    pcm = np.rint(x * (26200 / np.max(abs(x)))).astype('<i2')
    path = OUT / f'{name}.pcm'
    pcm.tofile(path)
    check = np.fromfile(path, dtype='<i2').astype(float)
    assert np.array_equal(pcm, check) and not check[0] and not check[-1]
    rms = 20 * np.log10(np.std(check) / 32768)
    assert -25 < rms < -7 and np.max(abs(check)) == 26200
    print(f'{name}: {len(check)/RATE:.3f}s, {path.stat().st_size} bytes, {rms:.1f} dBFS RMS')


if __name__ == '__main__':
    OUT.mkdir(exist_ok=True)
    # Phonetic respelling for Flite's English lexicon: Holy palak paneer!
    save('Priya', shout('slt', 'Holy paw luck puhneer!', [1.08, 1.19, 1.06, 1.13, 1.04]))
    save('Ravi', shout('rms', 'My goodness me!', [1.04, 1.22, 1.05, 1.18, 1.08]))
    save('Alarm', shriek())
