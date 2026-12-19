#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Bundle the same guide as a static site and a self-contained offline file."""
from array import array
from base64 import b64encode
from io import BytesIO
from pathlib import Path
import json
import sys
import re
import wave

work = Path(sys.argv[1])
site = Path('_site')
downloads = Path('Downloads')
site.mkdir(exist_ok=True)
downloads.mkdir(exist_ok=True)
files = {}


def add(name, mime, data):
    (site / name).write_bytes(data)
    files[name] = 'data:' + mime + ';base64,' + b64encode(data).decode()
    return name


def wav(name, frames):
    buf = BytesIO()
    with wave.open(buf, 'wb') as w:
        w.setparams((1, 2, 48000, 0, 'NONE', 'PCM'))
        w.writeframes(frames)
    return add(name + '.wav', 'audio/wav', buf.getvalue())


def mono(path):
    with wave.open(path, 'rb') as w:
        assert w.getparams()[:3] == (1, 2, 48000)
        return w.readframes(w.getnframes())


rows = [line.split('\t') for line in (work / 'voices.tsv').read_text().splitlines()]
profiles = mono('Demos/Profiles.wav')
assert len(profiles) == len(rows) * 96000, 'Refresh Demos/Profiles.wav after adding voices'
voices = []
for i, (name, tone, kind, hz) in enumerate(rows):
    voices.append(dict(name=name, tone=' '.join(tone.split()), kind=kind, hz=hz,
                       src=wav('voice-' + str(i), profiles[i*96000:(i+1)*96000])))

clips = {}
for n in range(54, 80):
    if n >= 60 and n % 5 == 4:
        continue
    samples = array('f', (work / f'{n}.f32').read_bytes())
    assert len(samples) == (192000 if n < 60 else 24000) and max(map(abs, samples)) > .001
    clips[n] = samples
# Verify the two-bar diagrams against the actual engine attacks at 120 BPM.
phrases = []
for n in range(54, 60):
    primary = {0, 3, 7 if n in (56, 57) else 6, 10, 12}
    answers = {2, 5, 9, 14} if n >= 58 else set()
    cells = []
    for step in range(16):
        beat = (step + (0 if n % 2 else 8)) % 16
        cells.append('hit' if beat in primary else 'answer' if beat in answers else '')
        peak = max(map(abs, clips[n][step*12000:(step+1)*12000]))
        assert (peak > .005) == bool(cells[-1]), (n, step, peak)
    phrases.append(cells)

stock = {'body': [], 'striker': [], 'sounds': []}
for line in (work / 'materials.tsv').read_text().splitlines():
    kind, name, color = line.split('\t')
    stock[kind].append(dict(name=name, color=color))
for i in range(1, len(stock['body']) + 1):
    row = []
    for j in range(len(stock['striker'])):
        key = f'pair-{i}-{j}'
        samples = array('f', (work / (key + '.f32')).read_bytes())
        assert len(samples) == 24000 and .001 < max(map(abs, samples)) <= 1
        clips[key] = samples
        row.append(key + '.wav')
    stock['sounds'].append(row)

gain = 28500 / max(max(map(abs, values)) for values in clips.values())
notes = {}
for n, values in clips.items():
    pcm = array('h', (round(sample * gain) for sample in values))
    if sys.byteorder != 'little':
        pcm.byteswap()
    if isinstance(n, str):
        wav(n, pcm.tobytes())
    else:
        notes[n] = wav('note-' + str(n), pcm.tobytes())

demo = 'Demos/Son-Rumba.wav'
pcm = array('h', mono(demo))
if sys.byteorder != 'little':
    pcm.byteswap()
bins = [max(map(abs, pcm[i:i+2400])) for i in range(0, len(pcm), 2400)]
peaks = [round(100 * (p/max(bins))**.45) for p in bins]
for path, mime in [(demo, 'audio/wav'), ('Demos/Son-Rumba.mid', 'audio/midi'),
                   ('Screenshots/Rack.png', 'image/png'), ('Source/standalone/PLAY.txt', 'text/plain')]:
    add(Path(path).name, mime, Path(path).read_bytes())

template = Path('docs/index.html').read_text()
for token, path in [('VERSION', 'VERSION'), ('STYLE', 'docs/style.css'), ('ART', 'docs/claves.svg'),
                    ('SCRIPT', 'docs/player.js')]:
    template = template.replace('@@' + token + '@@', Path(path).read_text().strip())
template = template.replace('@@DATA@@', json.dumps(dict(notes=notes, voices=voices, peaks=peaks, phrases=phrases, stock=stock)))
template = template.replace('@@REPO@@', 'https://github.com/lambdawalker/physical-modeling.pulso.clave')
assert '@@' not in template
(site / 'index.html').write_text(template)
# Inline all local media in one pass, including every body/striker combination.
template = re.sub(r'(?<!download=)"([\w.-]+\.(?:wav|mid|png|txt))"', lambda m: '"' + files[m[1]] + '"', template)
(downloads / 'Madera-Guide.html').write_text(template)
pairs = len(stock['body']) * len(stock['striker'])
print(f'Built guide for {len(voices)} voices, {pairs} pairings, {len(notes)} notes and a four-bar demo.')
