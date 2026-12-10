---
name: Bassline Writer
description: The category-standard synth-plugin look, played straight, so the piano roll and its kick lane carry the idea.
colors:
  graphite-ground: "#15161a"
  panel: "#1d1f24"
  panel-recessed: "#191a1f"
  hairline: "#2c2f36"
  control: "#262930"
  control-hover: "#2e323a"
  slot-filled: "#323743"
  led-off: "#3a3e47"
  text: "#eceef2"
  text-dim: "#9198a5"
  text-faint: "#5d6370"
  signal-blue: "#4d9fff"
  signal-blue-line: "#4d9fff99"
  on-accent: "#ffffff"
  accent-note: "#b8d8ff"
  slide-amber: "#f0b23e"
  synced-green: "#46d38a"
  clash-red: "#ff6b6b"
  lane-even: "#1f2127"
  lane-root: "#4d9fff12"
  grid-step: "#262930"
  grid-beat: "#31353d"
  grid-bar: "#4a505c"
  kick-cell: "#4a505c"
  playhead: "#ffffff"
typography:
  wordmark:
    fontFamily: "Inter"
    fontSize: "16px"
    fontWeight: 700
  title:
    fontFamily: "Inter"
    fontSize: "14px"
    fontWeight: 600
  panel-title:
    fontFamily: "Inter"
    fontSize: "13px"
    fontWeight: 600
  body:
    fontFamily: "Inter"
    fontSize: "12.5px"
    fontWeight: 500
  meta:
    fontFamily: "Inter"
    fontSize: "12px"
    fontWeight: 500
  knob-caption:
    fontFamily: "Inter"
    fontSize: "11.5px"
    fontWeight: 500
  hint:
    fontFamily: "Inter"
    fontSize: "11.5px"
    fontWeight: 400
  button:
    fontFamily: "Inter"
    fontSize: "12px"
    fontWeight: 600
    letterSpacing: "0.04em"
  button-primary:
    fontFamily: "Inter"
    fontSize: "13px"
    fontWeight: 600
    letterSpacing: "0.04em"
  button-small:
    fontFamily: "Inter"
    fontSize: "11px"
    fontWeight: 600
    letterSpacing: "0.04em"
  field-caption:
    fontFamily: "Inter"
    fontSize: "11px"
    fontWeight: 600
rounded:
  note: "3px"
  chip: "4px"
  control: "6px"
  panel: "8px"
spacing:
  edge: "14px"
  panel-gap: "10px"
  control-gap: "6px"
components:
  button-primary:
    backgroundColor: "{colors.signal-blue}"
    textColor: "{colors.on-accent}"
    typography: "{typography.button-primary}"
    rounded: "{rounded.control}"
    height: "30px"
    width: "116px"
  button-secondary:
    backgroundColor: "{colors.control}"
    textColor: "{colors.text}"
    typography: "{typography.button}"
    rounded: "{rounded.control}"
    height: "30px"
  button-secondary-hover:
    backgroundColor: "{colors.control-hover}"
  led-switch:
    textColor: "{colors.text-dim}"
    typography: "{typography.button}"
    rounded: "{rounded.control}"
    height: "30px"
  led-switch-on:
    textColor: "{colors.text}"
  combo:
    backgroundColor: "{colors.control}"
    textColor: "{colors.text}"
    typography: "{typography.body}"
    rounded: "{rounded.control}"
    height: "26px"
  status-chip:
    backgroundColor: "{colors.control}"
    textColor: "{colors.text}"
    typography: "{typography.meta}"
    rounded: "{rounded.control}"
    height: "26px"
  slot-chip:
    backgroundColor: "{colors.slot-filled}"
    textColor: "{colors.text}"
    rounded: "{rounded.chip}"
    size: "21px x 22px"
  panel:
    backgroundColor: "{colors.panel}"
    textColor: "{colors.text}"
    typography: "{typography.panel-title}"
    rounded: "{rounded.panel}"
  tooltip:
    backgroundColor: "{colors.control}"
    textColor: "{colors.text}"
    typography: "{typography.meta}"
    rounded: "5px"
    padding: "6px 10px"
---

# Design System: Bassline Writer

## Overview

**Creative North Star: "The Usual, Played Straight"**

This is the category-standard modern synth-plugin look, deliberately unremarkable so the tool disappears into the groove. Graphite surfaces, one blue signal, Inter throughout, LED-dot switches and arc knobs: a producer opening it inside Ableton Live 12 already knows how to read every control. The personality is spent in one place only, the scale-locked piano roll with its kick reference lane, because that is where the product's idea (kick-aware, genre-template basslines) has to be seen.

The world refuses gimmick skins: no hardware photorealism, no glows, no gradients, no drop shadows, no hand-drawn record-label character. It replaces the retired lime-on-charcoal look. Direction was pinned by the user ("go with the usual look") after a degraded concept roll with no challengers, seed reference `seed:1a6534f100f58f59`; reference mockup `docs/mockups/look-usual.png`.

The editor is a JUCE custom-drawn surface at a fixed design size (1060 x 700), scaled 100-150% at a fixed aspect ratio and never below 100%, so every value below is a 1x pixel value.

**Key Characteristics:**
- Graphite tonal layering, flat, hairline-bordered.
- One blue signal for the primary action, live/on state and notes.
- Amber exists only as a slide/glide line.
- Inter in four embedded weights; uppercase only for buttons, switches and field captions.
- State is never colour alone: LED dots, drawn shape markers and a caution mark carry meaning.

## Colors

Cool graphite neutrals around a single saturated blue, with three tiny semantic hues that each mean exactly one thing.

### Primary
- **Signal Blue** (#4d9fff): solid fill of the single primary action (GENERATE, which relabels to APPLY when settings are stale); knob value arcs; slider fill; lit LED dots; note fills in the roll; root-lane label; caret and edit outlines. At 60% alpha (`signal-blue-line`) it outlines on switches, focused combos, the selected slot chip and the DRAG TO CLIP handle.
- **Accent Note** (#b8d8ff): accented notes, always paired with a ground-coloured corner notch.

### Semantic (one meaning each)
- **Slide Amber** (#f0b23e): the slide/glide line between notes and its legend swatch. Nothing else.
- **Synced Green** (#46d38a): the status-chip dot when the host transport is playing.
- **Clash Red** (#ff6b6b): the small dot over a note that lands on the kick when Avoid Kick is on (labelled "on the kick" in the legend), and error text in the notice bar.

### Neutral
- **Graphite Ground** (#15161a): window ground and the cut-out colour of the accent notch.
- **Panel** (#1d1f24) and **Panel Recessed** (#191a1f): bottom panels and roll body; the recessed tone fills the action-row band.
- **Hairline** (#2c2f36): every 1px border, rail rules, knob tracks.
- **Control** (#262930) / **Control Hover** (#2e323a): button, combo, chip, stepper and tooltip fills.
- **Slot Filled** (#323743), **LED Off** (#3a3e47): filled slot chips and unlit LED dots.
- **Text** (#eceef2), **Text Dim** (#9198a5), **Text Faint** (#5d6370): primary labels, captions/meta, disabled and idle.
- **Roll grid**: lanes alternate panel / #1f2127, root lanes tinted blue at 7% (#4d9fff12); step #262930, beat #31353d, bar #4a505c; kick cells #4a505c; playhead white 1.5px.

### Named Rules
**The One Signal Rule.** Blue means "act here, this is on, this is your note". Solid blue fill appears on exactly one control, the primary GENERATE/APPLY button; every other blue is an outline, a dot, an arc or a note.

**The Amber Is Glide Rule.** Amber (#f0b23e) is reserved for slides and glides. Warnings never use amber: they use text colour plus the drawn caution mark.

**The Not Colour Alone Rule.** Every state carries a non-colour cue: LED dot plus outline for switches, a corner notch for accents, an outline ring for octave jumps, the caution triangle for warnings, dashed outlines for empty slots.

## Typography

**Font:** Inter (Regular 400, Medium 500, SemiBold 600, Bold 700), embedded from `Resources/fonts`; no system faces. Neutral, compact and legible at 11px, which is what a dense plugin window needs.

### Hierarchy
- **Wordmark** (700, 16px): "Bassline Writer" in the header rail only; kept as plain text so the provisional name swaps easily.
- **Title** (600, 14px): roll title ("A Minor (Aeolian)") and the octave stepper value.
- **Panel title** (600, 13px, sentence case): Pattern, Groove, Sound; followed by a 11.5px Medium note in dim (text when highlighted).
- **Body** (500, 12.5px): combo values; popup menus at 13px Medium.
- **Meta** (500, 12px): roll meta and seed (seed value 600 in text), status chip (600), notice bar, tooltips, knob value readouts.
- **Knob caption** (500, 11.5px dim, sentence case); the two lead knobs (Density, Complexity) use 600 12px in text.
- **Hint** (400, 11.5px dim) with the gesture word in 600 text: "**Click** add".
- **Button** (600, 12px, uppercase, 0.04em tracking); primary 13px; small (switches in the roll header, Save, Undo) 11px.
- **Field caption** (600, 11px, uppercase, dim): STYLE / KEY / SCALE / LENGTH / CHORD ROOTS; SLOTS and the KICK / DRUMS lane label use 700. Lane note names and bar numbers are 11px.

### Named Rules
**The Two Cases Rule.** Sentence case for panel titles, knob captions, body and hints. Uppercase only for buttons, switches and field captions.

**The 11px Floor Rule.** No text below 11px at 100% scale, and the editor never scales below 100%.

## Layout

Fixed 1060 x 700 design canvas, uniformly scaled 100-150% with a locked aspect ratio. Horizontal stack of bands:
- Header rail (0-52): wordmark left, five captioned combos (caption 14px tall above a 26px combo), status chip right (232 x 26).
- Action row (53-98, recessed band, hairline above and below): GENERATE 116 x 30, MUTATE grouped with its amount slider in one framed box, undo/redo icon buttons, hairline separator, three LED switches, notice bar right-aligned.
- Roll header (109-135): roll title with editable seed, PREVIEW and KEY FOLLOW switches, page arrows, SLOTS label with eight 21px chips at a 23px pitch, separator, DRAG TO CLIP and SAVE.
- Piano roll (142-504) fills the width: 60px gutter, bar ruler, drum reference lane, scale-locked lanes, and a 60px step lane at the bottom.
- Hint strip with right-aligned legend (507-529).
- Three bottom panels (536-688, 152 tall): Pattern 372, Groove 214, Sound 426, 10px gutters.

Rhythm: 14px outer margin, 10px between panels, 6px between adjacent controls; controls are 30px (action row), 26px (combos, chips, header buttons) or 24px (small switches).

## Elevation & Depth

Flat. No shadows, no glows, no gradients anywhere. Depth is tonal: ground (#15161a) under recessed band (#191a1f) under panels (#1d1f24) under controls (#262930), each edge drawn as a 1px hairline (#2c2f36). Hover lifts a control one tonal step to #2e323a; press darkens 12-15%.

**The Hairline Not Shadow Rule.** Separation is a 1px hairline or a tonal step, never a shadow.

## Shapes

Soft-cornered rectangles throughout: 6px on buttons, switches, combos, chips, the roll frame and the mutate group; 8px on the bottom panels; 5px tooltips; 4px slot chips; 3px notes; 2px kick cells and legend swatches. Knobs are circles with a 270-degree arc track (3px stroke, 4px on lead knobs) and a short white pointer. Icons are drawn line paths at 1.8px stroke with round caps on a 24-unit grid, rendered 15px.

## Components

**Primary button.** Solid Signal Blue, white 13px uppercase label, 6px radius, 116 x 30. Only GENERATE (relabelled APPLY when pattern settings are stale). Hover brighter 12%, press darker 12%.

**Secondary button.** Control fill, hairline border, uppercase text label; hover Control Hover; disabled text faint. Icon variant (undo, redo, prev/next, stepper +/-) draws a stroked icon in text colour.

**LED switch.** Transparent with hairline outline; a 7px LED dot leads an uppercase label. On: blue dot, blue 60% outline, text label. Off: LED-off dot, dim label. Hover adds a 60% control fill. Used for LOCK RHYTHM, LOCK NOTES, AVOID KICK, PREVIEW, KEY FOLLOW, ON.

**Combo.** Control fill, hairline border (blue 60% when focused), 12.5px Medium value, small dim filled caret; captioned above by an uppercase field caption.

**Status chip.** Control-filled 26px chip: state dot (green synced, blue previewing, faint idle), "Synced · 140 BPM · style 124-128" in 12px SemiBold, and the caution mark in text colour when the tempo is outside the style's range, with the reason in its tooltip.

**Notice bar.** Dim 12px message with a small UNDO button on the right ("Stored in slot 2"); errors render in Clash Red text.

**Slot chips.** 21 x 22, 4px radius. Empty: dashed outline. Filled: Slot Filled fill. Selected: 1.75px blue outline. Numerals 11.5px SemiBold.

**Drag-to-clip handle.** Blue 60% outline, file-download icon and DRAG TO CLIP in blue 12px; hover adds a 12% blue wash. Outline only, never filled.

**Panels.** Panel fill, 8px radius, hairline border, 13px sentence-case title with a dim note; a caution mark precedes the note when hand edits are being protected.

**Knobs.** Lead (52px) and standard (40px) arc knobs; hairline track, blue value arc (faint when disabled), control-filled cap, white pointer; focus ring is a 1.5px blue 60% circle. Value readout 12px below.

**Signature: piano roll.** Scale-locked lanes labelled in the gutter (root lane tinted blue with a bold blue label), a KICK/DRUMS reference lane of grey cells (snares as thin dim bars), notes as 3px-radius blue blocks with velocity in alpha, accents in pale blue with a ground-coloured corner notch, octave jumps ringed in text colour, slides as a 2px amber line to the next note, kick clashes as a 5px red dot, and a white playhead. A dim legend under the roll names every mark. Notes with a chance below 100% are fainter with a dashed text-colour edge; notes with repeats carry ground-coloured split marks where each hit falls.

**Step lane.** Under the notes, one per-note value at a time, chosen in the gutter (VELOCITY / CHANCE / REPEATS as 11px uppercase captions; the active one in text colour, bold, with a 2px blue bar; the others faint). Values are thin blue bars from the lane floor, 4-12px wide at each note's swung start. Chance below 100% prints its percentage above the bar; 100% bars sit at reduced alpha. Repeats draw one stacked block per hit (shape, not height alone) with a "×N" label. Click or drag across bars to paint values.

## Do's and Don'ts

### Do:
- **Do** keep solid Signal Blue (#4d9fff) fill to the single primary action (GENERATE/APPLY).
- **Do** pair every state with a non-colour cue: LED dot, notch, ring, dashed outline or the drawn caution mark.
- **Do** signal warnings with text colour (#eceef2) plus the caution triangle.
- **Do** use Inter from the embedded faces only, sentence case for panel titles, knob captions and body, uppercase for buttons, switches and field captions.
- **Do** separate surfaces with 1px hairlines (#2c2f36) and tonal steps.
- **Do** keep all text at 11px or larger at 100% scale.

### Don't:
- **Don't** use amber (#f0b23e) for anything but slides and glides, including warnings.
- **Don't** add a second solid-blue button, or fill the DRAG TO CLIP handle.
- **Don't** add shadows, glows, gradients or hardware-skin texture.
- **Don't** allow the editor to scale below 100% (1060 x 700).
- **Don't** use system fonts or glyph-character icons; icons are drawn paths.
- **Don't** bring back the retired lime-on-charcoal palette.
