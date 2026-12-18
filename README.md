[Download Muzitron v1.0.0 for MPC](https://github.com/WesHowe51/MuzitronMPC/raw/main/Muzitron-v1.0.0-MPC.zip)`
# Muzitron for MPC — v1.0

A lead instrument for Akai MPC standalone, inspired by the Max Crook "Musitron" / Clavioline sound of "Runaway" (1961). It needs MPC OS 3.10.1 or later (made for 3.11).
MIDI in (or Pads), sound out. Standard pitch (A440, equal temperament) with no transpose knob.
The song Runaway was sped up on tape, from Am to Bbmin. Use the MPC's Transpose or external keyboard settings to play along.
With **Polyphonic Off** (the default) it plays one note at a time (the highest held key wins), exactly as in v0.3. With Polyphonic On it plays chords on up to 8 voices. Overlapping notes play legato, with no retrigger. Responds to pitch bend, CC11 (expression / "knee lever" swell), the wheel CCs listed below, and All Notes Off.

Vibe coding by Grok, design and reviewed by Wes Howe.

## Install on the MPC
1. Use MPC OS 3.10.1 or later (3.11 is fine).
2. Go to Menu > Preferences > Enhancements, set **Enable Enhancements** to On, then turn on **External Plugin Support**.
3. Copy the folder `VST2 Plugins/Wes Howe - VST - Muzitron` from this zip into a folder named exactly **VST2 Plugins** at the top level of an SD card, USB drive or the MPC's internal drive. Copy the whole folder, not just its contents. Muzitron has its own folder and its own plugin ID, so it can sit next to an older Musitron folder.
4. Restart the MPC. Add a plugin track and pick **Muzitron** under External Plugins. A project saved with an older version keeps its old knob settings. Load a fresh instance to get the current defaults.

Third-party plugins are an unsupported, experimental feature. If the MPC crashes, 3.11 switches the Enhancements off by itself, and you can turn them back on. Save your work often.

**MPC desktop software (3.10.2 or later, Windows/Mac):** the same folder also contains the Windows and Mac libraries.
On Windows, copy it into `Documents\MPC 3\VST2 Plugins` (or `C:\ProgramData\Akai\MPC 3\VST2 Plugins`), then choose Tools > Rescan 'External' Plugins.

## Knobs (v0.2 defaults)
| Page | Knob | Range | Default | What it does |
|---|---|---|---|---|
| TONE | Pulse Width | 5–50 % | 28 % | Shape of the pulse wave. The record's weak 3rd harmonic points to about 28–33 % |
| TONE | Sub Octave | 0–100 % | 0 % | Adds a square wave one octave down |
| TONE | Tone | 300–6000 Hz | 3000 Hz | Centre of the adjustable formant filter |
| TONE | Resonance | 0–100 % | 35 % | Strength of that formant |
| TONE | Tube Drive | 0–100 % | 20 % | Asymmetric tube-amp overdrive |
| TONE | Attack | 1–500 ms | 5 ms | Fade-in of each new phrase |
| TONE | Release | 5–2000 ms | 80 ms | Fade-out after the last key is let go |
| TONE | **Speaker** (new) | 1500–12000 Hz | 3500 Hz | Speaker/cabinet low-pass (12 dB/oct). Turn it up for a brighter, more modern tone |
| TONE / ECHO | Output | −40 to +6 dB | −6 dB | Output level (a soft safety limiter stops hard clipping) |
| VIBRATO | Vib Rate | 1.0–10.0 Hz, 0.1 Hz steps | 5.6 Hz | Vibrato speed |
| VIBRATO | Vib Depth | 0–150 cents | 60 cents | **Total** vibrato swing (in v0.1 it was ± from the note) |
| VIBRATO | **Vib Shape** (knob) | Sine / Triangle / Saw / Square | Sine | Vibrato waveform. Always centred: the pitch swings above and below the played note |
| VIBRATO | Vib Delay | 0–1000 ms | 0 ms | Time before vibrato starts on a new phrase. The record has vibrato from the first moment, and its vibrato runs freely, not restarting on each note |
| VIBRATO | Glide | 0–500 ms | 0 ms | Slide between legato notes. The record jumps between notes |
| VIBRATO | Swell CC11 | 0–100 % | 100 % | How much CC11 (expression) controls the volume |
| VIBRATO | Bend Range | 0–12 semitones | 2 | Pitch-bend range |
| ECHO | Echo Time | 30–400 ms | 100 ms | Spring "slap" echo delay |
| ECHO | Echo Feedback | 0–90 % | 25 % | Number of repeats |
| ECHO | Echo Mix | 0–100 % | 20 % | Echo level |

## New in v0.6
- **Vib Shape** is now a knob with four waveforms: **Sine** (default), **Triangle**, **Saw** and **Square**. The vibrato is always centred, swinging half the depth above and below the played note, so the pitch never drifts sharp. The Saw rises smoothly and drops back; the Square jumps between sharp and flat. The jumps of the Saw and Square are rounded over a few milliseconds so they don't click.
- **Vib Rate** now goes from **1.0 to 10.0 Hz** in **0.1 Hz** steps, shown with one decimal (e.g. 5.6). Default stays 5.6 Hz. CC1 (Depth+Rate) and CC76 sweep the same 1.0–10.0 Hz range in 0.1 Hz steps: CC 0 = 1.0 Hz, CC 127 = 10.0 Hz.
- **CC1 Wheel** is now a knob: Off, Vib Depth, Depth+Rate (default Depth+Rate).
- **CC76, CC74 and CC91** are now latching 3D buttons, labelled CC76 / Vib Rate, CC74 / Tone+Drive and CC91 / Echo Mix. Raised grey = Off, lit red = On. They stay where you set them. Default On.
- **Polyphonic** replaces the Voices 1–8 knob: a latching 3D button. Off (grey, default) = 1 voice, mono with glide. On (red) = 8 voices, polyphonic, oldest-note stealing and chord level scaling.
- **Reset MIDI** restores CC1 = Depth+Rate, CC76/CC74/CC91 = On and Polyphonic = Off. The other Reset buttons don't touch the MIDI page.
- The v0.5 skin (background, amber names, white values, two-line Swell / CC11, 3D Reset buttons) is unchanged.
- Note: saved projects from v0.5 store the old Voices and Vib Shape positions. With v0.6, an old project that had Voices 2–4 may load with Polyphonic Off (Voices 5–8 load as On), and the old Vib Shape "Centred" loads as "Square". Saved Vib Rate values also shift because the range changed (the old default 5.6 Hz loads as about 5.8 Hz). Check Vib Rate, Vib Shape and Polyphonic after loading an old project.

## New in v0.5 (look only)
The approved custom skin is used on all 4 pages (TONE, VIBRATO, ECHO, MIDI):
- **Background:** low-contrast diagonal sine waves with a gap and a dot at each zero crossing, on dark charcoal (#1e1d1e).
- **Colours:** control names in amber (#f0a830), values in white.
- **Swell CC11** (VIBRATO page) is labelled on two lines: "Swell" / "CC11".
- **Reset buttons:** 3D rounded rectangles in the bottom-right slot, centred under column 4, labelled "Reset" / page name. Raised grey when idle, lit red while pressed, with no On/Off text. They work exactly as in v0.4.
- The Reset parameter names are now plain text ("Reset TONE", "Reset VIBRATO", "Reset ECHO", "Reset MIDI"). The two-line label is drawn into the button picture.

The sound, vibrato, polyphony and defaults are unchanged from v0.4.

The finished skin is shipped in Muzitron/skins/, and build.sh copies it into the plugin, so rebuilding needs no Pillow or numpy. Muzitron/tools/make_skins.py is optional and only needed if the page layout in ui.json changes. Muzitron/tools/render_pages.py draws approximate pictures of the 4 pages (needs Pillow).

## New in v0.4

### Voices (MIDI page)
- **Voices** 1–8, default **1**. 1 = mono, exactly the v0.3 behaviour (high-note priority, legato, Glide).
- 2–8 = polyphonic. Each note gets its own oscillator, sub oscillator and amp envelope. All voices share one vibrato, the tone filters, the tube drive, the speaker and the echo, so a chord sounds like one instrument.
- **Glide only works in mono** (Voices = 1). In poly every note starts right on its own pitch.
- Voice allocation: a note that is already sounding reuses its voice; otherwise a free voice; if all are busy, the oldest released voice is taken, or else the oldest held voice.
- If Voices is turned down while notes are held, the extra voices fade out with the normal Release, so nothing hangs. All Notes Off releases everything.
- Chord level: one note is as loud as in mono. When several voices sound, the sum is scaled by 1/sqrt(number of sounding voices), smoothed over 20 ms, so chords stay well below 0 dBFS (an 8-note chord peaks around −6 dBFS at the defaults).

### Reset buttons
Each page (TONE, VIBRATO, ECHO, MIDI) has a **Reset** button in the bottom-right corner, labelled on two lines ("Reset" / page name). Tap it to put back the default values of the controls on that page only:
| Button | Resets |
|---|---|
| Reset TONE | Pulse Width, Sub Octave, Tone, Resonance, Tube Drive, Attack, Release, Speaker, Output |
| Reset VIBRATO | Vib Rate, Vib Depth, Vib Shape, Vib Delay, Glide, Swell CC11, Bend Range |
| Reset ECHO | Echo Time, Echo Feedback, Echo Mix, Output |
| Reset MIDI | CC1 Wheel, CC76, CC74, CC91, Polyphonic |

Output is on both the TONE and ECHO pages, so either Reset puts it back to −6 dB. The button springs back to Off by itself, and the on-screen knobs move to the restored values.

The Q-Link knobs follow the controls on each page.

## MIDI CC / wheel controls (new in v0.3)
Your Nektar wheel can be set to send any of these CCs. Each CC value 0–127 moves the knob from fully left to fully right, and the on-screen knob follows so you can read off the value.
With no CC received (a fresh load), every knob stays at its v0.2 default.

| MIDI CC | Moves | Knob range covered by 0–127 | Note |
|---|---|---|---|
| **CC1** (Mod Wheel) | **Vib Depth** and **Vib Rate** together | Vib Depth 0–150 cents, Vib Rate 1.0–10.0 Hz in 0.1 Hz steps | Default. The **CC1 Wheel** knob on the MIDI page can change it to *Vib Depth* only, or *Off* |
| **CC76** (Vibrato Rate) | **Vib Rate** on its own | 1.0–10.0 Hz in 0.1 Hz steps | For testing vibrato speed without changing depth |
| **CC74** (Brightness) | **Tone** and **Tube Drive** together | Tone 300–6000 Hz, Tube Drive 0–100 % | |
| **CC91** (Effects) | **Echo Mix** | 0–100 % | |
| **CC11** (Expression) | Live volume swell (the knee lever), as in v0.2 | — | Does **not** move any knob. The *Swell CC11* knob is the swell *amount*, so moving it would change that setting |

CC1 has an Off position on its knob, and CC76, CC74 and CC91 each have an on/off button on the **MIDI** page, in case a controller sends one of them by accident.
A CC sets the knob to its own position, so turning the knob by hand afterwards works until the next CC message arrives.
After trying a setting with the wheel, read the knob values on screen (or take a photo) to note the defaults you like.
The screen update relies on the plugin telling the host that a parameter changed. That was verified in the SDK's test host. It has not yet been checked on the MPC itself.

## v1.0
- Renamed from Musitron to **Muzitron**. The plugin, its folder (`Wes Howe - VST - Muzitron`), its files and the source (`Muzitron/src/Muzitron.cpp`) all use the new name.
- New plugin ID `Muzi` (was `W4NK`), so the MPC tells Muzitron apart from any older Musitron install.
- Version 1.0.0.
- Sound, parameters, defaults, CC mappings and the screen skin are exactly the same as v0.6. The rendered audio is byte-identical to v0.6.
- Because the plugin ID changed, projects saved with Musitron will not load Muzitron in its place.

## Changelog
**v1.0.0**
- Renamed Musitron to Muzitron, new plugin ID `Muzi`. No change to sound, parameters or skin versus v0.6.

**v0.6**
- Vib Shape knob: Sine (default), Triangle, Saw, Square; vibrato always centred.
- Vib Rate 1.0–10.0 Hz in 0.1 Hz steps (was 4–7 Hz).
- CC1 Wheel is a knob (Off / Vib Depth / Depth+Rate).
- CC76, CC74, CC91 are latching 3D on/off buttons (default On).
- Voices 1–8 knob replaced by the latching Polyphonic button (Off = 1 voice, On = 8 voices; default Off).
- Plugin version 0.6.0.

**v0.5**
- New custom UI skin on all 4 pages: diagonal sine-wave background, amber control names, white values, two-line "Swell / CC11" label, and 3D rounded-rectangle Reset buttons (grey idle, red pressed, no On/Off text).
- Reset parameter names cleaned up to "Reset TONE" etc. (no line break in the name).
- Audio is byte-identical to v0.4. Plugin version 0.5.0.

**v0.4**
- Added **Voices** 1–8 (default 1) on the MIDI page: polyphony with mono-only glide and shared vibrato, filters, tube amp, speaker and echo.
- Added a **Reset** button at the bottom right of each of the 4 pages, which resets only that page's controls to their defaults and springs back to Off.
- Voices = 1 renders byte-identical audio to v0.3. Vibrato, colours and labels are unchanged from v0.3.

**v0.3**
- Added MIDI CC wheel controls: CC1 = Vib Depth + Vib Rate, CC76 = Vib Rate, CC74 = Tone + Tube Drive, CC91 = Echo Mix. The on-screen knobs follow. New MIDI page with Off switches (CC1 can also be set to Vib Depth only).
- CC11 stays a live volume swell and moves no knob.
- No change to the sound, voicing, defaults or Vib Rate range (still 4–7 Hz). With no CC, the rendered audio is identical to v0.2.

**v0.2**
- Voiced against Wesley's MP3 of "Runaway". The solo runs 1:11.6–1:36.7, and the record plays 80 cents sharp of A440 because of the tape speed-up. Every measurement was converted back to standard speed. See ANALYSIS.md.
- New **Vib Shape** knob (Up/Centred). Vib Depth is now the total swing (0–150 cents). The vibrato now runs freely instead of restarting at each new phrase.
- New **Speaker** knob: a 12 dB/oct low-pass that replaces the fixed 6.5 kHz 6 dB/oct filter.
- The fixed resonance moved from 2.8 kHz (+5 dB, Q 1.4) to **3.7 kHz (+12 dB, Q 5)**, measured from how the solo's harmonics rise and fall across notes.
- New defaults: Pulse Width 28, Tone 3000 Hz, Resonance 35, Vib Rate 5.6 Hz, Vib Depth 60 cents (Up), Vib Delay 0, Glide 0, Attack 5 ms, Release 80 ms, Tube Drive 20, Echo 100 ms / 25 % / 20 %, Speaker 3500 Hz.
- Output safety limiter kept. Plugin version 0.2.0.

**v0.1**: the first playable version.

## Rebuilding (Linux Mint)
1. Download the SDK as a zip from https://github.com/inmusic-software/mpc-plugin-builder-sdk and unzip it, e.g. to `/home/wes/mpc-plugin-builder-sdk-main`.
2. Run:
```sh
cd Muzitron-MPC-v1.0
chmod +x build.sh
SDK=/home/wes/mpc-plugin-builder-sdk-main ./build.sh          # add --no-desktop for MPC only, --test to render a WAV
```
The fresh plugin folder lands in `VST2 Plugins/Wes Howe - VST - Muzitron`. The sound engine is in `Muzitron/src/Muzitron.cpp`.

## Signal path
Pulse oscillator (+ sub octave) → reed high-pass (140 Hz) → adjustable formant (Tone/Resonance) → fixed 3.7 kHz resonance → envelope × CC11 swell → asymmetric tube drive → Speaker low-pass → dark spring slap echo → output.

## Test renders (in `test/`)
- `muzitron-solo-standard-pitch.wav`: the solo melody as transcribed from the record, played by the plugin at A440 with the defaults.
- `muzitron-solo-record-speed.wav`: the same render sped up by 1.0473 (+80 cents), like the 1961 tape, for comparing against the record.
