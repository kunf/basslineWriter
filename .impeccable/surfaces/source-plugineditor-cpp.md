---
version: 1
slug: "source-plugineditor-cpp"
primary_target: "Source/PluginEditor.cpp"
related_targets: ["Source/ui/PianoRoll.cpp","Source/ui/Theme.cpp"]
---

# Surface brief: Bassline Writer plugin editor

Scope: the whole plugin window (JUCE editor, 1060x640 design size, resizable 75-150%). Mode: Operate.
Audience and job: see PRODUCT.md (producers mid-session and learners; generate, vary, hear, drag to clip).
Constraints: JUCE custom-drawn components only; embedded Inter; mouse-first (Ableton eats keys).
Craft bar (canon chosen by user): sits alongside Serum 2, Vital, and Ableton Live 12's own devices.

## Direction contract

THESIS: The standard modern synth-plugin look played straight, so the tool disappears into the groove; it refuses gimmick skins and lets the piano roll and its kick lane carry the product's idea.

OWN-WORLD: Graphite ground #15161a, panels #1d1f24, hairlines #2c2f36, one blue accent #4d9fff reserved for the primary action, live state and notes; amber #f0b23e only for slides; green dot for synced. Inter in four weights, sentence-case labels in panels, uppercase only for buttons. LED-dot switches, 6px radii, no glows, no gradients.

STORY: The producer picks a style, presses Generate, hears and sees the bassline against the kick, nudges groove live, keeps favourites in slots, and drags the clip into Live; hand edits are never silently lost.

FIRST VIEWPORT: Header rail with style/key/scale/length/chord roots and a sync status chip; action row with Generate (only solid button), Mutate with inline amount, undo/redo, lock and avoid-kick switches; the piano roll fills the middle with a labelled kick lane, slots and the drag-to-clip handle in its header and a hint strip under it; Pattern / Groove / Sound panels along the bottom.

FORM: seed: none (pinned) "go with the usual look" (user chose the category standard after seeing mockups docs/mockups/look-usual.png)

FINISH: "unreviewed and undocumented is unfinished; this build ends with the finish review, the verdict, DESIGN.md, and every shipping raster carrying its provenance"
