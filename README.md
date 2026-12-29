# Madera

[HTML benchmark](benchmark/index.html) · [Sound measurements](benchmark/README.md) · [MIDI and profile mapping](benchmark/cases.json)

**Download Madera** · [Windows x64 (.exe)](https://lambdawalker.github.io/physical-modeling.pulso/download/Madera/windows/) · [macOS universal (.dmg)](https://lambdawalker.github.io/physical-modeling.pulso/download/Madera/macos/) · [Debian / Ubuntu amd64 (.deb)](https://lambdawalker.github.io/physical-modeling.pulso/download/Madera/linux/)

**[▶ Play Madera in your browser](https://lambdawalker.github.io/physical-modeling.pulso.clave/play/)** · [Download desktop plug-ins](https://github.com/lambdawalker/physical-modeling.pulso.clave/releases/latest)

[Open the Madera guide](https://lambdawalker.github.io/physical-modeling.pulso.clave/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

Madera is a physically modeled clave and block instrument. Build a rack of up to 13 voices from 24 profiles. Strike pairs of sticks, play across a block, change hand pressure while the note rings, or trigger a two-bar phrase.

[Physical execution profiles and compatibility](docs/Execution.md) describe per-key impact, motion and supporting-hand controls, isolated draft audition, and the shared native/HTML editor. Techniques now resolve from those physical inputs; saved legacy IDs remain reserved.

[Download Madera](#download-madera) · [Play the four-bar demo](Demos/Son-Rumba.wav) · [Get its MIDI notes](Demos/Son-Rumba.mid) · [Compare all 24 voices](Demos/Profiles.wav) · [Text guide](Source/standalone/PLAY.txt)

**Interactive player’s guide** · Open the latest successful [guide build](https://github.com/lambdawalker/physical-modeling.pulso.clave/actions/workflows/pages.yml) and download `madera-player-guide` under **Artifacts**. Extract and open `Madera-Guide.html` in a browser to play the factory rack, compare all 24 profiles, audition all 208 material pairings and follow the six phrase grids offline.

To build the guide locally, run `scripts/site.sh` with `uv` and a C++20 compiler. Open `_site/index.html` or the self-contained `Downloads/Madera-Guide.html`. For GitHub Pages, choose **GitHub Actions** in **Settings → Pages** and run **Publish Madera player guide**. Changes to the guide, audio, engine headers and screenshots trigger a fresh build.

![Madera with a grenadilla pair, wood block, polymer block and hollow clave](Screenshots/Rack.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The microphone follows the selected slot and shares its controls with the mixer. Neutral keeps the original uncolored pickup.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Bypass FX** to compare processing while keeping the mic and the existing room sound.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

Click the small rectangle above a key to edit it without playing it. Scroll to reach any MIDI note from 0 to 127. The color at the tip matches the destination in the instrument selector. Play the key itself to audition the result.

**Edit on the 3D model.** With the key editor open, the amber point marks the saved offset before MIDI movement. The teal area shows the variation shape, radii and angle from **Position**. Click or drag on the assigned shaft or block to move the point without playing a note. Middle-drag to orbit, Shift + middle-drag to pan and scroll to zoom. If the point is hidden, rotate the model to bring it into view. Use **Copy** first to edit just this key.

![A custom execution projected onto the 3D instrument and its square position map](Screenshots/Execution.png)

**Studio** starts with the live controls. **Rock**, **Cha-cha**, **Salsa** and **Timba** each suggest a different fingering for C4–B4 (MIDI 60–71). They are editable maps. You supply the rhythm. Changing an assignment affects only the current layout.

Select a slot, gesture, grip and release. X and Y locate the strike along and around the body. Try **Rock** on E4 and F4 to compare the centers of the first and second slots.

- Select a destination or execution with the arrows to assign it, or click **Assign** to accept the displayed pair. **Silence** disables a key. **Default** restores that layout's original behavior for the key.
- Slots 01–08 start with factory executions. Edits affect every key using that execution, even in another layout. **Copy** assigns a free slot from 09–16 to the selected key for independent editing. **Rename** accepts up to 12 printable ASCII characters. Press Enter to save. Click **Reset** twice to restore the shared execution.
- On **Position**, drag the point or set each coordinate from 0 to 127. Choose an ellipse or rectangle, adjust the two radii independently and rotate the area. Zero fixes an axis before rotation. Both radii at zero disable position variation. Each note adds the channel's signed movement to the offset, then samples within both the area and the playable bounds.

### MIDI input for assigned keys

| Mode | X | Y |
| --- | --- | --- |
| Switches (default) | CC102, negative if CC112 ≥ 64 | CC103, negative if CC113 ≥ 64 |
| Bipolar | CC102 − 64 | CC103 − 64 |
| Separate | CC102 − CC112 | CC103 − CC113 |

Select the mode on **MIDI input**. It applies to every layout in the instance. CC121 resets movement on that channel. The host saves the maps and profiles with the project. Standalone keeps the mappings with the kit.

## Editing controls

The top bar shows the full preset name and an abbreviation on each numbered slot. Use the wheel over the slots or click the arrows at the ends to reach all 13. The piano shows note names and octaves alongside the typing shortcuts. MIDI note 60 is C4. Click the articulation name to hear the selected slot.

Drag a knob up or down. Click its number once to type in the displayed unit. Press **Enter** to apply or **Esc** to cancel. A dim **CC --** is unassigned. Click any CC badge, type a controller number from 0 to 119 and press **Enter**. Press **Delete** while editing a badge to clear its override and restore any available factory mapping.

Drag the amber center up or down to change a value. Drag the teal outer ring to change its variation, or click either number to type. At 0% the ring is off. A depth of 25% on a 0–100 control allows 60 to range from 35 to 85. The engine picks a new value for each strike or movement and leaves the knob at its base setting.

The panel left of the piano contains Gesture, Position, Angle and Grip. Switch to Surface for X and Y in place of Position and Angle. Set audition velocity and decay on Play. Edit sequenced velocity and timing on Steps.

### Surface point

Open Surface and drag the amber point beside the piano. Click X or Y to type a coordinate. The arrow opens a larger view with separate sliders for X and Y variation. Click either teal percentage to type it or its badge to assign a controller. Right-click the pad to center it. Right-click a slider to reset that axis.

Choose the ellipse for a rounded area or the rectangle for independent X and Y movement. The teal area stays within the current surface. Set one slider to zero to move along a line, or both to zero to repeat the same target. Press Strike to hear the point. MIDI notes use the incoming coordinates for their channel.

## First take

Play **Q** for the center of the grenadilla pair. Alternate **Q** and **E** for center and rim, and compare **R** with **Q** to hear hand damping. Press **T** to choke. Play **Y**, **A** and **H** to audition the other three instruments. Click the name in the header to replace the selected instrument. Select an unused number to extend the rack.

The **Articulation** knob beside the piano sets the gesture for the selected slot. Drag it or step with the arrows. On larger racks, drag the piano sideways, scroll with the wheel or use the bar under the keys. Selecting a slot brings its keys into view.

The six colored keys at the far left play two-bar phrases. Press **C** for son clave 3-2, then **B** for rumba 3-2. Listen for the third note moving from beat 4 to the offbeat. **X** and **V** reverse the two sides. **N** and **M** add answers on slot 2. These correspond to MIDI 54–59 in X C V B N M order. The five strokes per slot start at MIDI 60, through 124 with the full rack. MIDI channels 1–13 address the matching slot for factory controllers.

Try **African Hollow** with Contact open. Increase Air volume and listen for the lower air resonance. Vary Palm / port opening to change how the air couples to the stick. Open Hand Bloom and select it in the gesture selector, raise Grip to 90%, set Opening duration to 45 ms and play R. Grip can take over midway through the release. A held strike can decay completely before the hand opens.

## Strike surfaces

Click the receiving clave or a block top in 3D. **Surface** opens beside the piano with **Gesture**, **X**, **Y**, **Grip** and **Strike**. Each slot remembers its own aim. Click a number to type an exact value. Right-click **Strike** for a damped hit. Toggle **Surface** again to return to the articulation control. The current gesture stays active.

| Body | X · CC102 | Y · CC103 |
|---|---|---|
| Solid and hollow claves | Along the shaft from left to right | Around the cylinder. 64 is near the top and 0 and 127 meet underneath |
| Blocks, temple bowls and slit drums | Left to right | Near to far across the top |

The teal ring marks the target. Drag to rotate the view or choose **Focus slot** to see its far side. The ends, bevels and bore of the claves stay outside the working area. On blocks, positions beyond the outline project onto the rounded top.

For a quick comparison, send CC102 = 32 and CC103 = 64 before MIDI note 60, then repeat with CC103 = 95. Note velocity sets the force. Each channel keeps its own coordinates until CC20 or CC121 clears them. Either axis starts the other at 64. Position variation no longer moves an explicit point. Other variations, grip, damping and rebound still apply. A learned assignment takes priority. The five original notes per slot and all phrase triggers still work.

Use **More → System → Record MIDI take** to save X/Y with the strokes. Live takes use one MIDI channel per slot. Kit files and the groove sequencer retain their existing format.

## Body and striker materials

Choose **Body → Material** or **Mallet → Stick material**. The picker stays open while you play. Try Q for center and E for rim. Choose **Done** to return to the other controls. **Profile** restores the body material of the current instrument.

Each slot offers 16 body materials and 13 striker materials. Glass, steel, brass, bronze, aluminum, bone, porcelain and slate work on both sides of the impact. Cork is a soft striker option. Try a glass body with a cork tip, a bronze block with a steel tip or a bone pair with a wooden striker.

Body material changes bending speed, density, contact time and losses across the resonances. Striker material changes effective hardness and the striker’s own modes. Weight and diameter stay under player control. The material coefficients are sound-design estimates. Imported measurements supply their own modal frequencies and lifetimes. Original kit IDs and VST3 automation points are preserved.

![Material picker with Glass selected on the first slot](Screenshots/Materials.png)

## Listening guide

Each second of [Profiles.wav](Demos/Profiles.wav) starts with an open center stroke and an open rim stroke follows half a second later. Velocity is 110. Variation is off and one shared gain preserves level differences. The menu sorts names alphabetically while the comparison uses stable profile IDs.

| Second | Instrument | Second | Instrument | Second | Instrument |
| --- | --- | --- | --- | --- | --- |
| 0 | LP261 Grenadilla | 8 | Maple Pocket | 16 | Temple Piccolo |
| 1 | LPA211 Large | 9 | Bamboo Tube | 17 | Studio Amber |
| 2 | Pearl Medium | 10 | Concert Small | 18 | Studio Spark |
| 3 | African Hollow | 11 | Concert Medium | 19 | Log Drum Low |
| 4 | LP211R Standard | 12 | Temple Bass | 20 | Log Drum High |
| 5 | Pearl High | 13 | Temple Tenor | 21 | Jam Piccolo |
| 6 | Pearl Low | 14 | Temple Alto | 22 | Jam Bass |
| 7 | LP597 King | 15 | Temple Treble | 23 | Songo Pair |

The [performance](Demos/Son-Rumba.wav) came from the stereo Linux VST3. The first two bars use son and a wood block. At four seconds the rumba pattern brings in polymer and hollow voices. Import [the MIDI clip](Demos/Son-Rumba.mid) at 120 BPM with the factory layout to edit each note individually.

![Profile picker grouped by name with body type shown at right](Screenshots/Profiles.png)

## Sound design and evidence

Each voice holds 16 damped resonators. The design combines the response of a struck body, a separate striker and air in a cupped hand, bore or chamber. For the rods, a [free beam model](https://euphonics.org/2-2-beam-vibration-and-free-free-modes/) supplies signed displacement at the contact and support points. The block, bowl and slit models use different partial spacing and spatial responses. Stiffness, dimensions, stock, striking mass, grip and wear affect the modal and contact calculations. Hand opening changes damping on existing state. Double contact uses two short impulses with different signed modal weights. Body rotation, movement and impact waves are visual aids. The instrument runs with its editor closed.

All models are approximations. The branded profiles use descriptive references and estimated tuning, damping and geometry. No isolated recordings of those specific products were available for fitting. The product names identify inspirations and imply no endorsement.

- [LP261](https://www.lpmusic.com/products/lp261-wood-clave/) specifies two equal 8 by 1.25 inch sticks. The [retailer](https://www.qandf.com/products/products/view/22161/s/LP261/Grenadilla-Wood-Claves) names grenadilla. LP specifies exotic hardwood. Madera uses the retailer's species as a modeling choice.
- [LP Aspire LPA211](https://www.lpmusic.com/products/lpa211-aspire-large-wood-block-w-striker/) informs the low hardwood block and separate wood beater. [LP597](https://www.lpmusic.com/products/lp597-king-klave/) informs the brighter composite pair. [LP211R](https://www.lpmusic.com/products/lp211r-exotic-wood-standard-clave/) and [African claves](https://www.lpmusic.com/products/lp212r-exotic-wood-african-clave/) inspired the other stick designs.
- The [Pearl blocks](https://drummersworld.com/store/products/pearl-clave-blocks/) share external dimensions. The three models retain one outline and use different body and air modes, with orange low, yellow medium and green high.
- The public-domain [VSCO collection](https://github.com/sgossner/VSCO-2-CE/tree/440300901dfe9275fd84e0b7763af1f8443ae62e) provided comparison recordings. Across 12 clave takes, the first group showed modes near 1,852, 2,002 and 2,058 Hz. The other group showed energy near 2,338 Hz and 5.5–5.7 kHz. These informed Studio Amber and Studio Spark. Eight slit-drum takes informed the log voices, with low peaks near 280 and 319 Hz. The recordings include room sound. The instrument stores synthesis coefficients and an example eight-mode fit. No source recordings are distributed.

## Download Madera

Starting with **1.4.0**, each release has its own VST3 ID and filename. After a rescan, select **Madera 1.4.0** or **Madera Multi 1.4.0** in your DAW. Keep the previous pair during setup so projects can reopen the plug-ins they used. Choose removal only if you no longer need that pair. Older releases share the original IDs, so keep one unversioned pair for those projects. The standalone app updates in place.

See [all Madera releases](https://github.com/lambdawalker/physical-modeling.pulso.clave/releases) for older versions and portable packages. The release includes `SHA256SUMS` for package verification.

For a development build, sign in to GitHub and open [Build and release Madera](https://github.com/lambdawalker/physical-modeling.pulso.clave/actions/workflows/release.yml). Choose a successful run on `main`, scroll to **Artifacts**, and download the ZIP for your platform. Extract the ZIP before running the installer.

| Platform | GitHub Actions artifact | Installer |
| --- | --- | --- |
| Linux x64 | `madera-packages` | `*-Linux-amd64.deb` |
| Windows x64 | `madera-packages` | `*-Windows-x64-Setup.exe` |
| macOS Intel and Apple silicon | `madera-macos-installer` | `*-macOS-universal.dmg` |

Each installer lets you choose a VST3 folder. For portable standalone apps on any platform, use `madera-packages`. It also contains a Linux VST3 ZIP.

[GitHub Releases](https://github.com/lambdawalker/physical-modeling.pulso.clave/releases) lists versioned downloads and SHA256SUMS once a maintainer pushes a matching version tag, such as `v1.0.0`. Builds on `main` produce Actions artifacts.

## Install and build

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python tools. Run scripts with `uv run`. The first run can download the interpreter and dependencies declared in each script.

Choose the stereo VST3 for a mixed output or **Madera Multi** in By instrument mode for 13 instrument returns plus a room pair. They have independent IDs from Foundry. Kits, calibrations and MIDI exports live under `~/.madera`.

- **Linux x64** — Extract the standalone archive and run `./Madera` inside the extracted folder with the adjacent SDL2 library. For a user VST3 install, copy both bundles from the Linux VST3 ZIP to `~/.vst3` and rescan. The Debian/Ubuntu installer offers a plug-in directory prompt. The Linux VST3 editor uses Cairo and bgfx and requires SSE4.2.
- **Windows x64** — Run the Setup executable, choose a scanned VST3 folder, then rescan. The separate portable ZIP contains the standalone and its DLL. Setup is unsigned.
- **macOS 11+** — The universal standalone ZIP includes the Intel and Apple silicon executables. The application is ad hoc signed and unnotarized. For the VST3 bundles, open the disk image and run **Install Madera**.

For a clean source build, clone recursively or run `git submodule update --init --recursive`. The pinned dependency revisions live in the Git submodules. Follow the tool setup in [the build workflow](.github/workflows/release.yml). On Linux run `Source/standalone/setup.sh` with a fresh DEPS directory, then `scripts/build.sh` and `packaging/linux-windows.sh`. Use the same DEPS directory throughout. The macOS job consumes the universal ZIP and generated editor includes and runs `packaging/macos.sh` with Xcode.

After setup, run `scripts/test.sh` to check notes, controllers, release envelopes, timbres, effects, kit playback, rendering and the reference frequency bands. Run `make -C Source render-test` in a graphical session for the bgfx paths. To regenerate the listening files, run `scripts/demo.sh` after building. The script uses uv for NumPy, mido and Pedalboard. Set CXX to select your compiler.

Madera adapts Foundry's MIT-licensed rack, editor, performance and packaging code. The new synthesis model and visual geometry live in [Bodies.hpp](Source/Bodies.hpp), [Timbre.hpp](Source/Timbre.hpp), [Engine.hpp](Source/Engine.hpp) and [the Pulso blocks model](https://github.com/lambdawalker/physical-modeling.pulso.art/blob/main/include/pulso/art/blocks.hpp).

## Verification for 1.0.0

The Linux stereo plug-in was tested with Pedalboard. After generating the demos, run `uv run Source/tools/verify-vst3.py` with an optional bundle path to repeat the comparison. The check uses the host's raw parameter interface. Both workstations and hosts can treat simultaneous MIDI CCs differently. Madera orders each block by sample and applies controllers before notes at the same sample.

| Check | Result |
| --- | --- |
| Control endpoints | 95 comparisons passed in their relevant playing contexts |
| Stereo host | Open center and rim across 24 profiles matched engine renders above 0.99 correlation |
| MIDI | All seven CC26 settings matched direct automation. All six pattern notes produced sound |
| Graphics | Standalone and VST3 resized under X11. The offscreen renderer handled 20 views and 13 simultaneous rack impacts |
| Coexistence | Foundry and Madera both loaded and rendered in the same host process |
| Linux packaging | Standalone smoke test and both VST3 factories passed from extracted archives and both VST3s loaded from the Debian payload |
| Other targets | The [GitHub Actions build](https://github.com/lambdawalker/physical-modeling.pulso.clave/actions/runs/50245470964) installed both VST3s into custom folders, loaded their factories and ran the standalone audio smoke test on Windows and macOS. Windows uninstall also passed. |

The virtual test environment used dummy standalone audio. Physical MIDI hardware and live audio latency were not tested. DPF printed activation and teardown warnings during Pedalboard's plug-in resets. The audio comparisons completed.

## Shared Pulso dependencies

After cloning or pulling, run `git submodule update --init --recursive` from this repository. The product pins [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) for DSP, MIDI, editor and build code and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art) for procedural 3D models. Both are build-time dependencies under `Source/vendor/pulso/`. No separate library installation is needed to play the instrument.

## Modeling and capture

Open **Model + I/O** beside **Mic + FX** in Madera 1.3.0. Start with the factory map. To compare one control, keep velocity fixed and turn off Player humanization and variation.

- **Change the grain.** Under Bodies, enable Material and turn Grain while repeating MIDI 60. Keep the selected wood and the striker fixed.
- **Change the stick.** Hold the body constant and compare two Diameter settings under Contact. Listen to the first click before the block rings.
- **Test the rack.** Activate a second mounted slot. Compare Sympathetic on and off, with a nonzero rack coupling. Turn off bleed when listening for transfer.

**Sympathy** starts at 16% on a new rack. Set it to zero to remove sympathy. Switching off **Sympathetic** also bypasses stand transfer. For a steady attack, check the original Alternation and Fatigue controls as well as the Player tab.

**Inspect** shows the spectrum and a slow-motion illustration of a mode. Switch on **Pickup 3D** under Outputs to see how each microphone faces the source. For a measured room, choose **Import WAV** in the plug-in or drop a WAV on the standalone window. Enable **Custom IR** and raise **IR level**.

### Madera Multi routing

Open **Outputs**, leave **Independent outs** on and click the route name. Each number below is a stereo pair in your DAW.

| Route | What to connect |
| --- | --- |
| One mix | Pair 1 carries the complete mix by default. The standard VST3 and standalone always use stereo. |
| By instrument | Slots 1–4 use pairs 1–4. Slots 5–13 use pairs 6–14. Room uses pair 5. |
| By mic | A stays on the original part pairs. B uses pairs 15–27 in the same order. Room stays on 5. |

Select **Live stage** on the current strip to activate B. If the host shows fewer than 27 pairs, rescan Multi and enable the additional returns. To restore the older split layout, select **By instrument**.

[Body and striker materials](#body-and-striker-materials) · [Controls and IR formats](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/01a32024a1b160bcd0ea0146e9d8596305949ebb/docs/Modeling.md) · [Compare takes in Escenario](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen)

## CLAP and browser builds

The shared build produces stereo and Multi CLAP alongside VST3 (`make -C Source clap-versioned` and `make -C Source MULTI=1 clap-versioned`). Installers include CLAP in the platform standard location; separate CLAP ZIPs are also produced.

For the browser build, activate Emscripten 4.0.22 and run `scripts/web.sh --sdk /path/to/webaudiomodules-sdk`. Serve `dist/web/Madera` over HTTPS or localhost, then open `index.html`. Compatible WAM 2 hosts load `index.js`. Choose Native UI for the full portable editor, or HTML + WebGL (preview) for responsive concentric HTML knobs (amber value / teal variation) and GPU-rendered Art models. Both views use the same AudioWorklet and retain sound settings when switching. Direct links accept `?view=native` and `?view=html`. Hardware MIDI, WAV import and shared JSON presets are available; native profile pickers, pattern editing and browser-local kits remain in Native UI. The earlier plain HTML editor remains at `wam.html`; WAM hosts still use its accessible controls. See [web build details](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/01a32024a1b160bcd0ea0146e9d8596305949ebb/docs/Web.md).

After the Pages workflow deploys this revision, [play Madera in your browser](https://lambdawalker.github.io/physical-modeling.pulso.clave/play/).

The HTML editor follows the native concentric-knob and piano design, with separate CC assignments and a visible Web MIDI input selector. Hover the piano or 3D scene to use computer-keyboard shortcuts. In both the VST and web editors, hold Shift when starting a drag on the inner knob to adjust its outer variation ring.

