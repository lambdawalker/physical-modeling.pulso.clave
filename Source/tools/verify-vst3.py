#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Compare the built stereo VST3 against build/compare in a plug-in host."""
import os
from pathlib import Path
import subprocess
import sys

import mido
import numpy as np
from pedalboard import VST3Plugin

root = Path(__file__).resolve().parents[2]
path = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else root / "bin" / ("Madera-" + (root / "VERSION").read_text().strip() + ".vst3")
os.chdir(root / "Source")
instrument = VST3Plugin(str(path))


def set_value(name, normalized):
    # Controls are recreated when Pedalboard resets an instrument.
    instrument._get_parameter(name).raw_value = normalized


def note(number):
    return mido.Message("note_on", note=number, velocity=110, time=0)


def cc(key, value):
    return mido.Message("control_change", control=key, value=value, time=0)


def render(events, duration=.3):
    audio = instrument(events, duration, 48000, num_channels=2, buffer_size=256)
    assert np.isfinite(audio).all() and .002 < abs(audio).max() <= 1
    return audio[0]


for name in ("Position variation", "Hardness variation", "Angle variation"):
    set_value(name, 0)
reference = np.frombuffer(subprocess.check_output(["build/compare"]), "<f4").reshape(-1, 4, 24000)
for profile, expected in enumerate(reference):
    set_value("Profile", profile / (len(reference) - 1))
    for stroke in (0, 2):
        sample = render([note(60 + stroke)])
        correlation = np.corrcoef(sample, expected[stroke, :len(sample)])[0, 1]
        assert correlation > .99, (profile, stroke, correlation)

set_value("Profile", 0)
for mode in range(7):
    set_value("Slot 1 Gesture", mode / 6)
    set_value("Grip", 114 / 127)
    direct = render([note(63)])
    set_value("Slot 1 Gesture", 0)
    set_value("Grip", 0)
    via_midi = render([cc(1, 114), cc(26, mode * 20), note(63)])
    assert np.max(abs(direct - via_midi)) < 1e-5, mode
for trigger in range(54, 60):
    render([note(trigger)], 4.65)
print("VST3 center, rim, CC routing and all six pattern triggers passed.")
