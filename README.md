# Bassline Writer

A VST3 / AU instrument that writes **tech house** and **trap** basslines (plus drill, phonk, acid and bassline house) in any key and scale. You can shuffle and mutate them into new variations, hear them through a built-in bass synth, and drag them into Ableton Live 12 as MIDI clips.

![UI](docs/screenshot.png)

## Using it in Ableton Live 12

Ableton does **not** load third-party VST3/AU *MIDI effects*, so Bassline Writer is built as an **instrument** that also outputs MIDI. That gives you three ways to work:

1. **Built-in sound.** Drop it on a MIDI track and press play. It follows Live's tempo and loop, and the internal synth (Sub, 808, Reese, Acid, Pluck, Rubber) plays the bassline.
2. **Drag to clip.** Grab **DRAG TO CLIP** (top-right of the piano roll) and drop it on a Session clip slot or into the Arrangement. The clip is named after the style, key, scale, BPM and seed. **SAVE** writes the same file to disk.
3. **Drive your own synth (Serum, Operator, Analog…).**
   - Create a second MIDI track.
   - Set its *MIDI From* to the Bassline Writer track and choose *Bassline Writer* in the second dropdown (not *Post FX*, which sends nothing).
   - Set Monitor to *In*.
   - Turn the Sound panel's **ON** switch off if you only want the MIDI.
   - On macOS use the **VST3** version for this route, because Live doesn't pass AU MIDI output.

**KEY FOLLOW:** play a note into the Bassline Writer track (from a clip or a keyboard) and the bassline transposes to that root. Use this to sequence chord changes.
**PREVIEW:** loops the pattern while Live's transport is stopped.

The status chip (top right) shows whether the plugin is synced to Live, previewing, or stopped, and the tempo. When the tempo is outside the style's usual range, the chip adds a caution mark and that range. With Key Follow on, the roll title shows the transposed key (for example "A Minor → C").

## Controls

| Area | Control | What it does |
|---|---|---|
| Header | Style | 11 styles: Tech House (Offbeat Pump, Rolling 3-Note, Groovy Syncopated, Minimal One-Note, Bouncy Fisher/Lake), Bassline House/Garage, Acid 303, Trap 808 Classic, Trap 808 Bounce, UK/NY Drill, Phonk/Memphis. Changing style also applies its swing, scale and sound. |
| | Key / Scale | 12 keys × 10 scales (minor, dorian, phrygian, harmonic minor, minor/major pentatonic, phrygian dominant, blues…). Notes are stored as scale degrees, so changing key or scale keeps the melody's shape. |
| | Length | 1, 2, 4 or 8 bars. Phrases are built as call → answer → call → fill. |
| | Chord Roots | Moves the bass root bar by bar (i–VI–VII–i, i–iv–i–v, …). |
| Actions | GENERATE | New seed. Respects the locks. Becomes **APPLY** when you've hand-edited the roll and then changed a Pattern setting (see below). |
| | MUTATE + amount | A small, musical variation (re-pitch, octave, shift, add/remove, slide). The slider next to it sets how big. |
| | Undo / Redo | 100 steps of history. Actions that replace the bassline also show a notice with its own **Undo**. |
| | Lock rhythm / Lock notes | Keep the groove and re-roll the notes, or keep the note sequence and re-roll the groove. |
| | Avoid kick | Keeps house basslines off the 4/4 kick (sidechain-friendly). |
| Roll header | Title and seed | Key, scale, note count and seed. Click the seed to type one and recall that exact bassline. |
| | Preview / Key follow | See above. |
| | Bars ‹ › | Patterns longer than 4 bars show 4 bars at a time. The page follows the playhead. |
| | Slots 1–8 | Click an empty slot to store, click a filled one to recall (the active one gets a blue ring). Right-click to overwrite or clear; overwrites can be undone from the notice. Saved with the project. |
| | Drag to clip / Save | Export the bassline (see above). Right-click either one to choose how slides are written: overlapping notes (legato, the default) or pitch bend with a range of 2, 12 or 24 semitones. Pitch bend makes 808 slides play on any synth; set the synth's bend range to match. |
| Pattern | Density, Complexity, Octaves, Slides, Humanize | Generation settings. Moving one re-rolls from the same seed, so changes stay related. Once you've hand-edited notes, moving these no longer replaces your edits; GENERATE turns into **APPLY** instead. |
| Groove (live) | Swing, Gate, Octave (−/+) | Applied in real time without changing the pattern. The roll draws notes swung, as you hear them. |
| Sound | Preset, On, Tone, Reso, Drive, Glide, Decay, Level | The built-in mono bass synth. Overlapping notes glide, as 808 and 303 slides do. |

The window can be resized from the corner (100–150 %); the size and the step lane's mode are saved with the project.

**Piano roll:** the rows are locked to the scale, and a hint strip with a legend sits under it.
- Click an empty cell to add a note.
- Drag a note to move it.
- Double-click a note to delete it.
- Right-click a note for a menu: slide into next note, octave jump, accent, chance, repeats, delete.
- Shift-click toggles an octave jump; Alt-click toggles an accent.
- Accented notes are lighter with a corner notch; octave jumps have an outline; amber lines are glides (a "slide" to the same note is drawn as one held note).
- Notes with a chance below 100% are fainter with a dashed edge. Notes with repeats show split marks where each hit falls.

**Step lane** (under the notes): pick **VELOCITY**, **CHANCE** or **REPEATS** on its left, then click or drag across the bars.
- **Velocity:** how hard each note plays.
- **Chance:** how likely the note is to play on each pass of the loop (5% steps), so the line keeps moving while it plays. Each pass rolls the same way every time, so a looped section in Live repeats exactly. Exports (drag and SAVE) always contain every note.
- **Repeats:** play the note as 2, 3 or 4 quick hits spread over its first two 16ths: ×2 = 16ths, ×3 = 16th triplets, ×4 = 32nds (on shorter notes they're twice as fast). Use it for trap 808 rolls and tech house stutters. MUTATE also adds repeats in trap, drill and phonk styles.

The lane above the notes is a drum reference: **KICK** (four on the floor) for house, acid and garage styles, and **DRUMS** (kick on 1 and the "a" of 3, outlined snare on beat 3) for trap, drill and phonk. In kick-avoiding styles, a red dot marks any note that lands on a kick.

## Roadmap: future features

These come from a survey of about 17 similar tools: Scaler 3, Mixed In Key Captain Deep, Bassliner, Reason Bassline Generator, Unison Bass Dragon, Orb Bass, Xfer Cthulhu, Audiomodern Riffer and Playbeat, UJAM Virtual Bassist, Live 12 MIDI Tools, and Max for Live acid generators. A later deep-dive into Scaler 3 added the mood, harmony, recording, user-style and scene items. They also draw on user complaints from KVR forums and reviews. Items are grouped by priority. The *Seen in* column names a tool that already has the feature; **gap** means no surveyed tool does it well.

### Priority 1: next up

| | Feature | Seen in | Notes |
|---|---|---|---|
| [x] | **Per-step probability** | 303 M4L devices (partly) | Each note gets a 0–100% chance to play on every loop, so the bassline keeps moving while it plays. Shown as a lane under the piano roll. |
| [x] | **Ratchets / note repeats** | **gap** | Split a step into 2, 3 or 4 hits (16th triplets / 32nds). Gives trap 808 rolls and tech house stutters. The generator already makes trap rolls; this exposes them per step. |
| [x] | **808 slides that survive MIDI export** | **gap** (FL Studio's slide notes only) | Optionally write glides as pitch-bend curves with a configurable bend range, so slides play on any synth, not only mono synths with legato glide. Users ask for this a lot. |
| [ ] | **Follow chords from incoming MIDI** | Scaler, Bass Dragon, Bassliner, Captain Deep | Detect chord roots and key from a chord clip routed into the plugin, then build the bassline on those roots instead of the Chord Roots menu. |
| [ ] | **Kick-aware generation from your real kick** | **gap** | Feed the kick pattern in as MIDI (or pick a kick template). House styles keep off it; trap and drill 808s lock to it. This goes beyond the current fixed 4/4 AVOID KICK. |
| [ ] | **Mood picker** | Scaler 3 (mood suggestions) | Dark / Hypnotic / Uplifting / Aggressive moods that weight note choices (minor 2nds and tritones for dark, 5ths and octaves for hypnotic). A friendlier way in than Scale + Complexity. |
| [ ] | **Scale per chord** | Scaler 3 (Dynamic Scale) | Each chord root gets its own fitting scale instead of one scale for the whole loop, so lines over progressions stop hitting wrong notes. |
| [ ] | **Record your own line, then vary it** | Scaler 3.2 (track recording, external MIDI) | Capture a bassline played or sketched in Live, then use Mutate, Locks and Swing on it. |

### Priority 2: workflow & variation

| | Feature | Seen in | Notes |
|---|---|---|---|
| [ ] | **Infinite / evolve mode** | Playbeat | Automatically mutate or regenerate every N loops while playing. Lock rhythm or notes to keep the groove. |
| [ ] | **Song-section variants** | Captain Plugins, Scaler arrange | Generate related Intro / Groove / Build / Drop / Break versions of one bassline and drag them out together. |
| [ ] | **Fill / turnaround button** | Reason Bassline Gen (fills) | Regenerate only the last bar (or last beat) as a fill. |
| [ ] | **Lock zones** | Bassliner | Lock a range of bars or steps and regenerate only the rest. |
| [ ] | **Odd-length / polymetric patterns** | 303 devices, Live Euclidean | 12, 13 or 15-step acid loops played over a 4/4 kick, plus Euclidean rhythm mode. |
| [x] | **Velocity / accent lane** | Cthulhu, Live Velocity Shaper | Draw velocities and accents under the piano roll; velocity-shape presets. |
| [ ] | **Groove templates** | Ableton groove pool | Beyond swing: MPC 16 swing, shuffle feels, and push/pull timing per step. |
| [ ] | **Like / dislike learning** | Bassliner | Thumbs up/down nudges the style's pitch and rhythm weights over time. Runs offline. |
| [ ] | **Favorites browser** | rare | Name, tag and audition saved patterns across projects (an extension of the 8 slots). |
| [ ] | **Slot switching via MIDI** | Captain Plugins | Trigger slots 1–8 from MIDI notes for live performance and arrangement. |
| [ ] | **Save as style** | Scaler 3 (custom Motions) | Turn the current rhythm and pitch shape into a reusable user style next to the built-in ones. |
| [ ] | **Scenes** | Scaler 3.2 | Slots save the whole setup (style, knobs, sound) as well as the notes. |

### Priority 3: styles & sound

| | Feature | Seen in | Notes |
|---|---|---|---|
| [ ] | **More genres** | Bass Dragon (30 genres), Playbeat | Afro house, melodic techno, UK garage 2-step, jersey club, rage / plugg 808, Brazilian funk, rolling techno. |
| [ ] | **Style blending** | Playbeat | Mix two styles' rhythms and pitch weights (e.g. 70% tech house / 30% garage). |
| [ ] | **Layered output** | bassline house practice | Separate sub and top layers (octave split) on two MIDI channels or a second drag lane. |
| [ ] | **Synth upgrades** | Bass Dragon, UJAM | More presets, a sample-based 808 import, built-in sidechain ducking, and a wobble LFO (1/8, 1/16) for bassline house. |
| [ ] | **Ableton Live 12 MIDI Tool (Max for Live)** | Live 12 Generators, Generators by Iftah | Port the generator core to a Max `v8` MIDI Generator so it runs in Live's clip *Generate* panel and uses the clip's scale and seed. Suite / M4L users only. |
| [ ] | **Audio key detection** | Scaler | Detect key from an audio track or loop. |
| [ ] | **Borrowed notes / key change** | Scaler 3 (modulation: modal interchange, mediants) | A Borrowed notes amount takes the occasional note from a related scale, and an optional key change in the last bar lifts into a drop. |
| [ ] | **Matching chords from the bassline** | Scaler 3 | Suggest a chord progression or pad part that fits the generated bassline, offered as a second drag-to-clip. |
| [ ] | **Host your own synth** | Scaler 3 (plugin hosting) | Load Serum, Vital etc. inside the plugin to skip Live's MIDI From routing. A big job. |

### Housekeeping
- [x] Test in Ableton Live 12 on macOS: drag-to-clip, the MIDI From route (pick "Bassline Writer" in the second MIDI From menu, not "Post FX"), and key follow all work.
- [ ] Test the same in Ableton Live 12 on Windows.
- [ ] Notarized macOS installer and a Windows installer.
- [ ] Factory preset bank per style.
- [x] Resizable / scalable UI (100–150%).
- [ ] CLAP format.

### Build batches: suggested order

The roadmap grouped into batches that share code, so each batch is one focused piece of work and later batches build on earlier ones.

| Batch | Theme | Items | Why this order |
|---|---|---|---|
| **0** | Verify in Live | Test in Ableton Live 12 on macOS and Windows (drag-to-clip, MIDI From, key follow) | Find hosting problems before building more on top. |
| **1** ✅ | Per-step data | Per-step probability, ratchets, velocity / accent lane, 808 slides as pitch bend in exports | All extend the note model, the renderer and the piano roll lanes. Most later features rely on this richer note data. |
| **2** | Harmony | Mood picker, scale per chord, borrowed notes / key change, matching chords from the bassline | All live in the generator's pitch choice (`Theory`, `Generator`). Building scale per chord first makes chord following in batch 3 simpler. |
| **3** | MIDI input | Follow chords from incoming MIDI, kick-aware generation from your real kick, record your own line then vary it, slot switching via MIDI | Share one MIDI-input capture path in the processor and feed batch 2's harmony code. |
| **4** | Variation over time | Infinite / evolve mode, fill / turnaround button, lock zones, odd-length / polymetric patterns, groove templates | Playback-time and partial regeneration. Lock zones and fills reuse the lock logic; evolve reuses fills. |
| **5** | Library & presets | Scenes, save as style, favorites browser, factory preset bank, song-section variants, like / dislike learning | Needs a stable state format, so it comes after the note model and settings stop changing. |
| **6** | Styles & sound | More genres, style blending, layered output, synth upgrades | Content work. Easier once user styles (batch 5) define the style format. |
| **7** | Release | Notarized macOS installer, Windows installer, CLAP format | Package once the features settle. |
| **8** | Big bets | Host your own synth, Ableton Live 12 MIDI Tool (Max for Live), audio key detection | Each is a large separate project. Pick based on what batches 0–7 teach. |

## Building

Requires CMake ≥ 3.22 and a C++17 compiler. JUCE 8 is downloaded automatically, or you can pass `-DJUCE_DIR=/path/to/JUCE`.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build --config Release
```

Plugins land in `build/BasslineWriter_artefacts/Release/` (VST3, AU on macOS, Standalone). Copy the `.vst3` to:

- **macOS:** `~/Library/Audio/Plug-Ins/VST3/` (and the `.component` to `~/Library/Audio/Plug-Ins/Components/`)
- **Windows:** `C:\Program Files\Common Files\VST3\`

Then rescan plug-ins in Live (Settings → Plug-Ins).

**Prebuilt binaries:** every push runs GitHub Actions (`.github/workflows/build.yml`), which builds a universal macOS bundle (VST3 + AU + app) and a Windows VST3. Download them from the run's *Artifacts*. The macOS build is ad-hoc signed but not notarized. If macOS blocks it, run `xattr -dr com.apple.quarantine "<path to plugin>"`.

### Tests

```bash
cmake -B build-core -DBW_BUILD_PLUGIN=OFF
```

```bash
cmake --build build-core
```

```bash
ctest --test-dir build-core
```

```bash
./build-core/bassgen --list
```

```bash
./build-core/bassgen --style 9 --key 5 --bars 4 --seed 7 --out drill.mid
```

On Linux, `bw_plugin_harness` (built with the plugin) drives the real plugin headlessly. It checks the MIDI out, the audio, the locks, undo, slots, state recall and .mid export, and renders the UI to PNG.

## Code layout

```
Source/core/     pure C++ generator (no JUCE): styles, theory, generator, MIDI writer
Source/          JUCE processor (host sync, MIDI out, state), BassSynth, editor
Source/ui/       piano roll + look and feel
Tests/           unit tests, CLI generator, plugin harness
```

Style templates are plain data in `Source/core/Styles.cpp`. Each bar is a 16-step string (`x` hit, `X` accent, `o` optional, `-` hold) with pitch hints (`R`, `O` octave, `5`, `7`…) and slide marks (`~`), so adding a new genre doesn't require touching the algorithm.
