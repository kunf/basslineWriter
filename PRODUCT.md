# Product

<!-- impeccable:product-schema 1 -->

## Platform

desktop audio plugin (JUCE C++: VST3 on macOS/Windows, AU on macOS, Standalone). Not web; not iOS/Android.

## Users
- **Working producer mid-session:** makes tech house or trap in Ableton Live 12 and wants a usable bassline fast while the track loops, then tweaks it by ear.
- **Learning producer:** doesn't yet know how to write basslines and uses the plugin to hear and see genre conventions (offbeat house bass, rolling 3-note, 808 slides, drill glides).
Both matter equally. The fast path must not hide the conventions; the teaching must not slow the fast path.

## Product Purpose
Generate genre-correct basslines in any key and scale, vary them (generate, mutate, shuffle with locks), hear them immediately on a built-in synth in sync with the host, and get them into Ableton as MIDI clips. Success: a producer goes from empty bass track to a bassline they keep in under a minute, and can explain why it grooves.

## Positioning
Genre-template and kick-aware generation: rhythms are built from style templates that avoid (house) or lock to (trap) the kick, notes are stored as scale degrees so key/scale changes keep the contour, and slides/glides are first-class. Surveyed competitors (Scaler, Captain Deep, Bassliner, Bass Dragon, Reason Bassline Generator) don't combine kick awareness, locks plus mutation, and 808 glide in one tool.

## Operating Context
- Runs inside Ableton Live 12 as an instrument plugin window, next to Live's own UI, usually while the transport loops.
- Output paths: built-in synth, MIDI out to another track ("MIDI From"), drag-and-drop .mid into a clip slot, Save .mid.
- Used on laptops (1× screens) and studio 4K displays.
- Ableton intercepts most keyboard input, so mouse interaction is primary.

## Capabilities and Constraints
- 11 styles (tech house ×5, bassline house/garage, acid 303, trap ×2, UK/NY drill, phonk); 12 keys × 10 scales; 1/2/4/8 bars; chord-root progressions.
- Generate (new seed, honours Lock Rhythm / Lock Notes), Mutate (amount), Undo/Redo (100), 8 pattern slots, Avoid Kick, Key Follow, Preview (free-run).
- Live groove controls: swing, gate, octave. Sound: 6 synth presets with tone, reso, drive, glide, decay, level.
- Scale-locked piano roll editor.
- UI is a JUCE `AudioProcessorEditor`, custom-drawn; no web views. Fonts must be embedded or system fonts.
- Personal tool: no store, licensing, or marketing surfaces.

## Brand Commitments
- Name is provisional: "Bassline Writer" may be renamed. Don't build the identity around the current name; keep the wordmark easy to swap.
- No binding colours, logos, or references.

## Evidence on Hand
- Research notes on genre bassline rules and competitor features (summarised in README Roadmap).
- No testimonials, user data, or press. Don't fabricate any.

## Product Principles
1. **Groove first:** every default should sound right in its genre before any tweaking.
2. **Never lose the user's work:** hand edits and favourites outrank automatic regeneration.
3. **Teach through the surface:** genre conventions (kick placement, slides, octave pops) are visible, not just audible.
4. **Fast in the loop:** the main actions work by mouse, mid-playback, without breaking the session's flow.

## Accessibility & Inclusion
No specific standard required (personal tool). Baseline: readable text at 1× laptop scale, state not shown by colour alone, accessible titles on controls.
