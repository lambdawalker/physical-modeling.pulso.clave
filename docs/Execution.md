# Physical execution in Madera

Madera separates the wood instrument and recording setup from the action performed on a MIDI key. Each key assigns a keyboard layout, rack slot and execution profile. Profiles are shared across claves and blocks. Editing one updates every assignment shown in the affected-keys list; **Copy for key** creates a separate profile. Assigning another slot with the same profile preserves the draft.

Ctrl-click a piano key or hold it on a touch screen. The native and HTML editors use the same native draft and schema. Changes stay local until Save. Audition and right-clicking the position map send a temporary recipe to the audio thread, without writing host parameters. Cancel discards the draft. The position map and available 3D surface editor edit the same draft coordinates. Middle-drag orbits the native view, Shift-middle-drag pans and the wheel zooms.

## Ownership

| Owner | Physical controls |
| --- | --- |
| Execution profile | Length and around/across impact coordinates; rotated ellipse or rectangle variation; MIDI or fixed velocity and variation; impact angle and variation; tip, shoulder or shaft contact; tangential speed and direction; follow-through acceleration; withdrawal acceleration and onset |
| Execution profile | Supporting-hand pressure, area and position; closing delay, duration and curve; release delay, duration, remaining pressure and curve; press without impact |
| Instrument slot | Body geometry, material, tuning, damping, support mount, edge radius and air-resonator geometry (cup, bore or slot); striker material, mass, diameter, effective hardness, flex and friction |
| Instrument slot | Tuning, decay, hardness, output, flex and friction variation, shown on the outer ring of their shared control |
| Recording | Microphone placement, polar pattern and capsule model, two paths, alignment, polarity, delay and output mix; Studio room, EQ, compression, reverb and echo |

For a clave, length runs along the rod and around runs around its circumference. For a block, the same chart runs along and across its striking surface. Supporting-hand coordinates control spatial modal damping. They do not add a second strike. The two air-resonance poles represent the supporting-hand cup around a solid clave, a bore, or a block slot. Shared Port opening and Cavity volume describe that resonator geometry; the profile’s support-contact area and pressure describe damping where the hand touches wood.

Impact velocity and angle determine normal contact energy and compression. Tangential movement follows the body chart; finite stick diameter and body-edge geometry determine edge overlap. Stick material also affects the striker's own modes. Its selection supplies an editable effective-hardness preset, with an explicit hardness value taking precedence on state recall. There is one hardness in the contact calculation.

Recontacts are the bounded result of normal separation, restitution, follow-through and withdrawal. The shared contact solver allows at most eight dissipative contacts within 120 ms. There is no extra-hit level, repeat probability, fixed secondary-hit delay or named-technique multiplier. Center, End, Damped, Rim, Low tap, Side, Ghost, High tap and Hold are initial physical recipes. MIDI, factory phrases, sequencer cells and surface audition all resolve recipes through this path.

CC1 is a transient supporting-hand pressure override for the sounding voice and does not rewrite a saved profile. Existing explicit MIDI-learn assignments to retained parameters remain available. Factory position, angle and gesture CC paths are retired. The HTML MIDI panel and native CC badges edit the same routing.

## State and sound compatibility

Released IDs, parameter strides and the original Common execution bank at ID 1717 are unchanged. New profile values, names, custom keyboard layouts and migration records are appended after existing Studio and modelling storage. Zero means unauthored in the new bank; authored values are encoded as value + 1. Hidden storage is saved and recalled but excluded from ordinary controls and search.

On first processing of a legacy state, Madera freezes authored impact, angle, support and release settings into an internal migration snapshot. Existing authored key-profile coordinates and pressure take precedence. Glancing intent becomes tangential travel. Output plus Trim is folded into Output once; material-adjusted hardness and stick wear are folded into effective hardness once. An authored legacy room becomes the single Studio room and early-reflection level. Subsequent automation of retired controls is inert. Synthetic doubles, fixed rebound level, old gesture switches, summed bleed and the second room feedback loop are intentionally not reproduced.

Kit format 104 includes the appended execution bank and Studio/model values. Formats 100–103 remain readable. Loading validates the entire file before any parameter writes. Save the converted kit or DAW session to persist its migration snapshot.

This is a physical-model revision, not a bit-exact sound-compatibility mode. Geometry-derived edge coupling, support loss, dissipative recontacts and propagation-based microphone pickup change attacks, decay and room sound. Existing tuning, body geometry, materials, calibration and MIDI identities are retained. Old named strokes continue as recipe assignments rather than algorithm selectors.

## Validation

`scripts/test.sh` covers retained-control effects in relevant physical contexts, retired-control inertness, frozen migration, fixed/MIDI velocity, bounded contact energy, block-size determinism, all body models at four sample rates, draft isolation, shared/copy transactions, native panels, measured modes and output routing. The pinned Common CI additionally builds native packages and Wasm, compares native/Wasm audio, and runs actual Chromium desktop/phone editor, audio, state, CC and concentric-control checks. `web/test-schema.mjs` checks the native presentation contract and draft actions; `web/test-layout.cjs` exercises the product's real HTML panels and profile editor.


## Surface editing

The S1 selector names the single wood striking surface. Rods show an unwrapped length/circumference chart; temple blocks show their round lid; other blocks show the rounded lid outline. The physical-outline toggle changes only the map presentation. The independent ellipse/rectangle control still defines position variation, and switching the outline never changes a stored execution. Main-map spread, angle, and ellipse/rectangle edits are local audition settings; they do not overwrite key profiles.

Clicking a playable point in the execution editor’s 3D view places and auditions the edited draft. Right-click does the same; empty space and occluding hardware remain silent. Dragging adjusts the draft position. Middle-drag orbits, Shift-middle-drag pans, and Control-middle-drag or the wheel zooms. Save commits the draft; Cancel discards it.

Microphone placement and acoustic pickup now use the same wood-body axes as the rendered model: length, height/depth, and width. This corrects capsule clearance on unequal-width blocks and can change their physical microphone response; square-section claves are unaffected. Displayed capsule distance now uses the same centimetre scale as the body and audio model, so distant microphones may extend beyond the focused view. This distance-display correction does not alter saved settings or sound.

The native main surface dock uses the same S1 selector, independent physical-outline toggle, variation shape, spread and rotation controls as the HTML map. Its changes are local audition overrides; they never write legacy variation storage or saved profiles. Shift-drag changes spread, the settings popup offers independent spread/angle controls, and right-click auditions.
