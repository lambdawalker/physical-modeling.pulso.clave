#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Rebuild synthetic previews with a compiled comparison driver and the actual stereo VST3."""
import os
from pathlib import Path
import subprocess
import wave

import mido
import numpy as np
from pedalboard import VST3Plugin

root = Path(__file__).resolve().parents[2]
demos = root / "Demos"
demos.mkdir(exist_ok=True)
os.chdir(root / "Source")
rate = 48000


def write(name, samples):
    assert np.isfinite(samples).all() and np.abs(samples).max() > .01
    pcm = np.rint(samples * (28900 / np.abs(samples).max())).astype("<i2")
    with wave.open(str(demos / name), "wb") as f:
        f.setparams((1, 2, rate, 0, "NONE", ""))
        f.writeframes(pcm.tobytes())


# Each pair lasts one second. Retain the dynamic relationship between strikes.
samples = np.frombuffer(subprocess.check_output(["build/compare"]), "<f4")
pairs = samples.reshape(-1, 4, rate // 2)[:, (0, 2)]
write("Profiles.wav", pairs.ravel())

# A two-bar son, then a two-bar rumba with wood and polymer answers.
# Write the actual notes, so players can edit individual hits in the DAW.
mid = mido.MidiFile(type=0, ticks_per_beat=480)
track = mido.MidiTrack()
mid.tracks.append(track)
track.append(mido.MetaMessage("set_tempo", tempo=500000))
track.append(mido.MetaMessage("time_signature", numerator=4, denominator=4))
events = []


def add(step, note, velocity):
    events.append((step * 240, mido.Message("note_on", note=note, velocity=velocity)))
    events.append((step * 240 + 72, mido.Message("note_off", note=note, velocity=0)))


for start in (0, 16):
    for n, vel in zip([0, 3, 7 if start else 6, 10, 12], [119, 98, 110, 101, 114]):
        add(start + n, 60, vel)
    for n in (2, 5, 9, 14):
        add(start + n, 65 if n in (2, 9) else 66, 82 if n in (2, 9) else 68)
for n in (17, 21, 25, 29):
    add(n, 72, 77)
for n in (20, 24, 30, 31):
    add(n, 75 if n != 31 else 78, 94 if n != 31 else 75)
t = 0
for tick, msg in sorted(events, key=lambda pair: pair[0]):
    track.append(msg.copy(time=tick - t))
    t = tick
track.append(mido.MetaMessage("end_of_track", time=32 * 240 - t))
mid.save(demos / "Son-Rumba.mid")

messages, time = [], 0
for msg in mido.MidiFile(demos / "Son-Rumba.mid"):
    time += msg.time
    if not msg.is_meta:
        messages.append(msg.copy(time=time))
assert time == 8
instrument = VST3Plugin(str(root / "bin" / "Madera.vst3"))
track = instrument(messages, 8.5, rate, num_channels=2, buffer_size=256)
write("Son-Rumba.wav", track.mean(axis=0))
