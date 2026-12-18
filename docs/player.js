const $ = s => document.querySelector(s);
const $$ = s => [...document.querySelectorAll(s)];
const button = (parent, label, onClick) => {
    const el = document.createElement('button');
    el.textContent = label;
    el.onclick = () => onClick(el);
    parent.append(el);
    return el;
};
function select(el) {
    for (const b of el.parentElement.children) b.setAttribute('aria-pressed', b === el);
}
$('#menu').onclick = () => $('#menu').setAttribute('aria-expanded', $('#menu').getAttribute('aria-expanded') !== 'true');
const links = $$('#contents a[href^="#"]');
function highlight() {
    const current = links.filter(a => $(a.hash).getBoundingClientRect().top < 175).pop() || links[0];
    for (const a of links) {
        if (a === current) a.setAttribute('aria-current', 'location');
        else a.removeAttribute('aria-current');
    }
}
window.addEventListener('scroll', highlight, {passive:true});
highlight();
for (const a of links) a.onclick = () => $('#menu').setAttribute('aria-expanded', 'false');
for (const b of $$('[data-os]')) b.onclick = () => {
    select(b);
    for (const section of $$('article')) section.hidden = section.id !== b.dataset.os;
};

const audio = new Audio();
let active, frame;
const demo = $('#demo');
const bars = data.peaks.map(value => {
    const bar = document.createElement('i');
    bar.style.height = Math.max(7, value) + '%';
    $('.wave').append(bar);
    return bar;
});
function paint() {
    const t = active === demo ? audio.currentTime : 0;
    $('#time').textContent = '0:0' + Math.floor(t);
    bars.forEach((b, i) => b.classList.toggle('lit', i < t * 20));
    const step = active?.dataset.phrase ? Math.floor(audio.currentTime * 4) : -1;
    $$('#grid span').forEach((s,i) => s.classList.toggle('now', i === step));
    if (active && (active === demo || active.dataset.phrase)) frame = requestAnimationFrame(paint);
}
function stop() {
    audio.pause();
    active?.classList.remove('playing');
    active = null;
    cancelAnimationFrame(frame);
    demo.setAttribute('aria-label','Play four-bar demo');
    paint();
}
audio.onended = stop;
function listen(el, src, toggle = false) {
    const again = active === el;
    stop();
    if (again && toggle) return;
    active = el;
    el.classList.add('playing');
    if (el === demo) demo.setAttribute('aria-label','Stop demo');
    audio.src = src;
    $('#status').textContent = '';
    audio.play().catch(err => {
        if (err.name !== 'AbortError' && active === el) {
            stop();
            $('#status').textContent = 'Audio unavailable. Check your browser’s playback settings.';
        }
    });
    paint();
}
demo.onclick = () => listen(demo, demo.dataset.src, true);

const letters = ['QWERT','YUIOP','ASDFG','HJKLZ'];
const strokes = ['Open center','Damped rim','Open rim','Damped center','Choke'];
const slot = $('#voice');
letters.forEach((keys,i) => {
    slot.add(new Option((i+1) + ' · ' + data.voices[i].name, i));
    const row = $('#mapping').insertRow();
    [i+1, keys.split('').join(' '), (60+i*5) + '–' + (64+i*5)].forEach(v => row.insertCell().textContent = v);
});
function showKeys() {
    const i = +slot.value;
    $('#range').textContent = 'MIDI ' + (60+i*5) + '–' + (64+i*5);
    $('#pads').replaceChildren();
    strokes.forEach((name,j) => {
        const pad = button($('#pads'), name, el => {
            if (j !== 4) return listen(el, data.notes[60+i*5+j]);
            stop();
            el.classList.add('playing');
            setTimeout(() => el.classList.remove('playing'), 150);
        });
        const key = document.createElement('kbd');
        key.textContent = letters[i][j];
        pad.prepend(key);
    });
}
showKeys();
slot.onchange = () => {stop(); showKeys();};

const families = {ALL:'All', PAIR:'Pairs', BORE:'Hollow', WOOD:'Wood blocks', POLY:'Polymer', BOWL:'Temple', SLIT:'Slit drums'};
for (const [kind, label] of Object.entries(families)) {
    button($('#filter'), label, el => {
        select(el);
        stop();
        $('#library').replaceChildren();
        for (const v of [...data.voices].sort((a,b) => a.name.localeCompare(b.name,'en',{numeric:true}))) {
            if (kind !== 'ALL' && v.kind !== kind) continue;
            const item = button($('#library'), '', btn => listen(btn, v.src));
            const text = document.createElement('span');
            text.textContent = v.name;
            const tone = document.createElement('small');
            tone.textContent = v.tone;
            text.append(tone);
            const freq = document.createElement('small');
            freq.textContent = v.hz + ' Hz';
            item.append(text, freq);
        }
    });
}
$('#filter button').click();

const phrases = 'XCVBNM';
function grid(id) {
    $('#grid').replaceChildren();
    for (let i=0; i<16; ++i) {
        const cell = document.createElement('span');
        cell.textContent = '1+2+3+4+'[i%8];
        cell.className = data.phrases[id][i];
        $('#grid').append(cell);
    }
}
['Son','Son','Rumba','Rumba','Son + block','Son + block'].forEach((name,i) => {
    const pad = button($('#phraseKeys'), '', el => {
        select(el);
        grid(i);
        listen(el, data.notes[i+54], true);
    });
    pad.dataset.phrase = phrases[i];
    pad.innerHTML = '<kbd>'+phrases[i]+'</kbd><span>'+name+(i%2?' 3–2':' 2–3')+'</span><small>MIDI '+(54+i)+'</small>';
});
select($('[data-phrase="C"]'));
grid(1);

// Keep letter shortcuts local to the visible examples.
window.addEventListener('keydown', e => {
    if (e.key === 'Escape') {stop(); $('#menu').setAttribute('aria-expanded','false'); return;}
    if (e.repeat || e.ctrlKey || e.altKey || e.metaKey || e.target.matches('select,input,textarea')) return;
    const key = e.key.toUpperCase();
    if (!/^[A-Z]$/.test(key)) return;
    const i = letters.findIndex(row => row.includes(key));
    const target = i >= 0 ? $('#pads') : $('#phraseKeys');
    const rect = target.getBoundingClientRect();
    if (rect.bottom < 100 || rect.top > innerHeight) return;
    if (i >= 0) {
        if (+slot.value !== i) {slot.value = i; showKeys();}
        target.children[letters[i].indexOf(key)].click();
    } else if (phrases.includes(key)) target.children[phrases.indexOf(key)].click();
});

const pair = {body: 0, striker: 0};
function auditionPair(play) {
    const {body, striker} = pair;
    const {stock} = data;
    const replay = $('#pair');
    replay.textContent = 'Play ' + stock.body[body].name + ' + ' + stock.striker[striker].name;
    if (play) listen(replay, stock.sounds[body][striker]);
}
for (const [kind, group] of [['body', '#bodies'], ['striker', '#sticks']]) {
    data.stock[kind].forEach(({name, color}, i) => {
        const swatch = button($(group), name, el => {
            pair[kind] = i;
            select(el);
            auditionPair(true);
        });
        swatch.style.setProperty('--swatch', color);
        swatch.setAttribute('aria-pressed', i === pair[kind]);
    });
}
$('#pair').onclick = () => auditionPair(true);
auditionPair(false);
