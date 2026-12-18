#!/usr/bin/env python3
"""make_skins.py - OPTIONAL: regenerate Muzitron/skins/ (the custom UI skin, v0.5 and v0.6) from ui.json.

Muzitron ships the finished skins in skins/. build.py copies skins/ verbatim into the plugin's
"Plugin Skins" folder, so build.sh does NOT need this script, Pillow or numpy.

Run this only after changing ui.json (page layout), and only where Pillow is installed:

    mv skins skins.old
    SDK=/path/to/sdk python3 $SDK/tools/build.py . --no-validate   # gen_ui.py writes build/.../Plugin Skins
    python3 tools/make_skins.py                                    # customises them into skins/
    mv skins.old away (keep it as a backup)

What it changes in the generated TUI.json:
  * every tab gets the diagonal sine-wave background (assets/background.png, on #1e1d1e)
  * knob and radio NAME labels become amber (#f0a830); values stay white
  * "Swell CC11" uses knobSwell: the name label is replaced by two static amber lines "Swell" / "CC11"
  * the four Reset buttons become 3D rounded rectangles (btn_reset_<page>), 206x70, centred in the
    bottom-right slot, label baked into the PNG ("Reset" / "<PAGE>"), grey idle, red pressed, no On/Off text
  * v0.6: the latching MIDI buttons CC76, CC74, CC91 and Polyphonic become the same 3D rounded rectangles
    (btn_cc76, btn_cc74, btn_cc91, btn_polyphonic), label baked into the PNG, raised grey = Off, lit red = On,
    no separate name or On/Off text. Vib Shape and CC1 Wheel are plain knobs.
The art in assets/ is used as-is; it is only redrawn (same recipe as preview/make_preview.py) if missing.
"""
import copy, json, os, shutil, sys

here = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
manifest = json.load(open(os.path.join(here, "plugin.json")))
src = os.path.join(here, "build", "%s - VST - %s" % (manifest["manufacturer"], manifest["name"]), "Plugin Skins")
dst = os.path.join(here, "skins")
assets = os.path.join(here, "assets")

AMBER = "fff0a830"
RESETS = {"Reset TONE": "reset_tone", "Reset VIBRATO": "reset_vibrato", "Reset ECHO": "reset_echo", "Reset MIDI": "reset_midi"}
LATCHES = {"CC76": "cc76", "CC74": "cc74", "CC91": "cc91", "Polyphonic": "polyphonic"}   # v0.6
SWELL = "Swell CC11"
ART = ["background.png"] + ["btn_%s_%s.png" % (s, st) for s in list(RESETS.values()) + list(LATCHES.values()) for st in ("off", "on")]

missing = [a for a in ART if not os.path.isfile(os.path.join(assets, a))]
if missing:
    sys.exit("missing skin art in assets/: %s" % ", ".join(missing))
if not os.path.isfile(os.path.join(src, "TUI.json")):
    sys.exit("no generated skins at %s - move skins/ aside and run build.py first (see the top of this file)" % src)

if os.path.isdir(dst):
    shutil.rmtree(dst)
shutil.copytree(src, dst)
for a in ART:
    shutil.copy2(os.path.join(assets, a), os.path.join(dst, a))

tui_path = os.path.join(dst, "TUI.json")
tui = json.load(open(tui_path))
pd = tui["pageData"]
defs = pd["componentDefinitions"]["localComponentDefinitions"]
bykey = {d["key"]: d["value"] for d in defs}

# amber control names, white values
for key in ("knobUni", "radio2", "radio3"):
    if key not in bykey:
        continue   # v0.6: no segmented switches left
    for c in bykey[key]["componentsData"]:
        if c["componentData"]["name"] == "name":
            c["componentData"]["data"]["textStyle"]["colour"] = AMBER

def text_label(name, text, bounds, size):
    return {"version": 2,
            "componentData": {"version": 1, "name": name, "type": "Label",
                              "data": {"version": 1,
                                       "textStyle": {"version": 1,
                                                     "font": {"version": 1, "name": "Titillium Web", "style": "Regular", "height": float(size)},
                                                     "colour": AMBER, "justification": "left", "case": "Original"},
                                       "type": "Text", "handleName": "Data", "text": text}},
            "handle remapping": {"version": 1, "map": []},
            "bounds": {"version": 1, "acceptsHWFocus": "No", "showWhenDataModelInvalid": "Show", "whenVisible": "Always",
                       "boundsType": "Absolute", "bounds": bounds}}

# two-line Swell / CC11
sw = copy.deepcopy(bykey["knobUni"])
comps = []
for c in sw["componentsData"]:
    n = c["componentData"]["name"]
    if n == "name":
        comps.append(text_label("name 1", "Swell", "110 3 156 26", 23))
        comps.append(text_label("name 2", "CC11", "110 29 156 26", 23))
    else:
        if n == "value":
            c["bounds"]["bounds"] = "110 58 156 42"
        comps.append(c)
sw["componentsData"] = comps
defs.append({"key": "knobSwell", "value": sw})

# 3D Reset buttons: only the Button child, centred in the slot, like ChordGenMPC's Do It / Save / Load
for name, slug in list(RESETS.items()) + list(LATCHES.items()):
    b = copy.deepcopy(bykey["toggle"])
    keep = []
    for c in b["componentsData"]:
        if c["componentData"]["type"] == "Button":
            c["componentData"]["name"] = "button"
            c["componentData"]["data"]["onImage"] = "btn_%s_on.png" % slug
            c["componentData"]["data"]["offImage"] = "btn_%s_off.png" % slug
            c["bounds"]["bounds"] = "36 18.5 206 70"
            keep.append(c)
    b["componentsData"] = keep
    b["actions"] = []
    defs.append({"key": "btn_%s" % slug, "value": b})

for tab in pd["tabs"]:
    cd = tab["componentDefinition"]
    for state in ("focussed", "unfocussed"):
        cd["backgroundData"][state]["image"] = "background.png"
        cd["backgroundData"][state]["colour"] = "ff1e1d1e"
    for e in cd["componentsData"]:
        n = e["componentData"]["name"]
        if n in RESETS or n in LATCHES:
            e["componentData"]["type"] = "btn_%s" % (RESETS[n] if n in RESETS else LATCHES[n])
            e["bounds"]["acceptsHWFocus"] = "No"
        elif n == SWELL:
            e["componentData"]["type"] = "knobSwell"

json.dump(tui, open(tui_path, "w"), indent=2)
print("skins written to", dst)
