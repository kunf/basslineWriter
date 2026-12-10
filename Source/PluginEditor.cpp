#include "PluginEditor.h"

using namespace juce;

//==============================================================================
void DragMidiButton::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    const bool over = isMouseOver();
    g.setColour (over ? Theme::accent.withAlpha (0.18f) : Theme::panelLight);
    g.fillRoundedRectangle (r, 6.f);
    g.setColour (Theme::accent);
    const float dash[] = { 5.f, 4.f };
    Path p;
    p.addRoundedRectangle (r.reduced (1.f), 6.f);
    PathStrokeType (1.5f).createDashedStroke (p, p, dash, 2);
    g.fillPath (p);
    g.setFont (FontOptions (14.f, Font::bold));
    g.drawText (CharPointer_UTF8 ("\xe2\x87\xa2  DRAG MIDI TO CLIP"), getLocalBounds(), Justification::centred);
}

void DragMidiButton::mouseDrag (const MouseEvent& e)
{
    if (dragStarted || e.getDistanceFromDragStart() < 4)
        return;
    dragStarted = true;
    const auto file = proc.exportMidiToTempFile();
    if (file.existsAsFile())
        DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this,
                                                              [this] { dragStarted = false; });
}

//==============================================================================
BasslineEditor::BasslineEditor (BasslineProcessor& p)
    : AudioProcessorEditor (p), proc (p), dragBtn (p), roll (p)
{
    setLookAndFeel (&lnf);

    setupCombo (style, "style", "STYLE", BasslineProcessor::styleNames());
    setupCombo (key, "key", "KEY", BasslineProcessor::keyNames());
    setupCombo (scale, "scale", "SCALE", BasslineProcessor::scaleNames());
    setupCombo (bars, "bars", "LENGTH", BasslineProcessor::barChoices);
    setupCombo (progression, "progression", "CHORD ROOTS", BasslineProcessor::progressionNames());
    setupCombo (sound, "sound", "SOUND", BasslineProcessor::soundNames());

    setupKnob (density, "density", "DENSITY", "How many optional notes are played");
    setupKnob (complexity, "complexity", "COMPLEXITY", "Pitch variety and how far it strays from the classic style template");
    setupKnob (octaveJumps, "octaveJumps", "OCTAVES", "Chance of octave jumps");
    setupKnob (slides, "slides", "SLIDES", "Chance of glides between notes (808 / 303 slides)");
    setupKnob (humanize, "humanize", "HUMANIZE", "Velocity variation");
    setupKnob (mutation, "mutation", "MUTATION", "How much MUTATE changes the pattern");
    setupKnob (swing, "swing", "SWING", "16th-note swing (live). Tech house sits around 54-58%");
    setupKnob (gate, "gate", "GATE", "Note length (live)");
    setupKnob (octave, "octave", "OCTAVE", "Register shift (live)");
    setupKnob (tone, "tone", "TONE", "Filter brightness");
    setupKnob (resonance, "resonance", "RESO", "Filter resonance");
    setupKnob (drive, "drive", "DRIVE", "Saturation");
    setupKnob (glide, "glide", "GLIDE", "Slide time");
    setupKnob (decay, "decay", "DECAY", "Envelope decay (long 808 tails to the right)");
    setupKnob (level, "level", "LEVEL", "Output level of the internal sound");

    setupToggle (lockRhythm, "lockRhythm", "LOCK RHYTHM", "GENERATE / MUTATE keep the current rhythm");
    setupToggle (lockPitch, "lockPitch", "LOCK NOTES", "GENERATE / MUTATE keep the current note sequence");
    setupToggle (avoidKick, "avoidKick", "AVOID KICK", "Keep house basslines off the 4/4 kick (sidechain friendly)");
    setupToggle (keyFollow, "keyFollow", "KEY FOLLOW", "Play a MIDI note into the track to transpose the bassline");
    setupToggle (preview, "preview", "PREVIEW", "Loop the bassline even when the host transport is stopped");
    setupToggle (synthOn, "synthOn", "INTERNAL SOUND", "Turn off to use only the MIDI output with your own synth");

    generateBtn.getProperties().set ("primary", true);
    generateBtn.setColour (TextButton::textColourOffId, Theme::bg);
    generateBtn.setTooltip ("New bassline (respects the locks)");
    generateBtn.onClick = [this] { proc.generateNew(); };
    mutateBtn.setTooltip ("Small variation of the current bassline");
    mutateBtn.onClick = [this] { proc.mutatePattern(); };
    undoBtn.onClick = [this] { proc.undo(); };
    redoBtn.onClick = [this] { proc.redo(); };
    saveBtn.setTooltip ("Save the bassline as a .mid file");
    saveBtn.onClick = [this] { saveMidiFile(); };
    for (auto* b : { &generateBtn, &mutateBtn, &undoBtn, &redoBtn, &saveBtn })
        addAndMakeVisible (*b);

    for (int i = 0; i < 8; ++i)
    {
        auto& b = slotBtns[(size_t) i];
        b.setButtonText (String (i + 1));
        b.setTooltip ("Click: recall slot. Shift-click or right-click: store current bassline");
        b.onClick = [this, i] {
            const auto mods = ModifierKeys::getCurrentModifiers();
            if (mods.isShiftDown() || mods.isPopupMenu() || ! proc.slotUsed (i))
                proc.storeSlot (i);
            else
                proc.recallSlot (i);
            updateSlotButtons();
        };
        addAndMakeVisible (b);
    }
    slotsLabel.setText ("SLOTS", dontSendNotification);
    slotsLabel.setFont (FontOptions (11.f, Font::bold));
    slotsLabel.setColour (Label::textColourId, Theme::textDim);
    addAndMakeVisible (slotsLabel);

    infoLabel.setFont (FontOptions (12.f));
    infoLabel.setColour (Label::textColourId, Theme::textDim);
    infoLabel.setJustificationType (Justification::centredRight);
    addAndMakeVisible (infoLabel);

    addAndMakeVisible (dragBtn);
    addAndMakeVisible (roll);

    updateSlotButtons();
    setSize (1060, 640);
    startTimerHz (10);
}

BasslineEditor::~BasslineEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BasslineEditor::setupKnob (Knob& k, const char* id, const String& name, const String& tip)
{
    k.slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (Slider::TextBoxBelow, false, 60, 16);
    k.slider.setTooltip (tip);
    k.slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    k.slider.setColour (Slider::textBoxTextColourId, Theme::textDim);
    k.slider.setDoubleClickReturnValue (true, proc.apvts.getParameter (id)->convertFrom0to1 (
                                                  proc.apvts.getParameter (id)->getDefaultValue()));
    k.label.setText (name, dontSendNotification);
    k.label.setFont (FontOptions (11.f, Font::bold));
    k.label.setColour (Label::textColourId, Theme::textDim);
    k.label.setJustificationType (Justification::centred);
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<APVTS::SliderAttachment> (proc.apvts, id, k.slider);
}

void BasslineEditor::setupCombo (Combo& c, const char* id, const String& name, const StringArray& items)
{
    c.box.addItemList (items, 1);
    c.label.setText (name, dontSendNotification);
    c.label.setFont (FontOptions (11.f, Font::bold));
    c.label.setColour (Label::textColourId, Theme::textDim);
    addAndMakeVisible (c.box);
    addAndMakeVisible (c.label);
    c.attachment = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, id, c.box);
}

void BasslineEditor::setupToggle (Toggle& t, const char* id, const String& name, const String& tip)
{
    t.button.setButtonText (name);
    t.button.setClickingTogglesState (true);
    t.button.setTooltip (tip);
    addAndMakeVisible (t.button);
    t.attachment = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, id, t.button);
}

void BasslineEditor::updateSlotButtons()
{
    for (int i = 0; i < 8; ++i)
    {
        auto& b = slotBtns[(size_t) i];
        const bool used = proc.slotUsed (i);
        b.setColour (TextButton::textColourOffId, used ? Theme::accent : Theme::textDim);
    }
}

void BasslineEditor::timerCallback()
{
    undoBtn.setEnabled (proc.canUndo());
    redoBtn.setEnabled (proc.canRedo());
    if (proc.getPatternVersion() != lastVersion)
    {
        lastVersion = proc.getPatternVersion();
        const auto& s = bw::getStyles()[(size_t) proc.currentGenParams().style];
        String info;
        info << (int) proc.getPattern().notes.size() << " notes   |   seed " << String ((int64) (proc.getSeed() % 100000))
             << "   |   style tempo " << s.bpmLow << "-" << s.bpmHigh << " BPM";
        infoLabel.setText (info, dontSendNotification);
    }
}

void BasslineEditor::saveMidiFile()
{
    chooser = std::make_unique<FileChooser> ("Save bassline as MIDI",
                                             File::getSpecialLocation (File::userMusicDirectory)
                                                 .getChildFile (proc.suggestedFileName()),
                                             "*.mid");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles
                              | FileBrowserComponent::warnAboutOverwriting,
                          [this] (const FileChooser& fc) {
                              auto f = fc.getResult();
                              if (f == File())
                                  return;
                              const auto bytes = proc.currentMidiBytes();
                              f.withFileExtension ("mid").replaceWithData (bytes.data(), bytes.size());
                          });
}

//==============================================================================
void BasslineEditor::paint (Graphics& g)
{
    g.fillAll (Theme::bg);

    g.setColour (Theme::accent);
    g.setFont (FontOptions (22.f, Font::bold));
    g.drawText ("BASSLINE WRITER", 18, 10, 260, 26, Justification::centredLeft);
    g.setColour (Theme::textDim);
    g.setFont (FontOptions (11.f));
    g.drawText ("tech house  /  trap  /  drill  /  acid", 18, 34, 260, 16, Justification::centredLeft);

    // knob group panels
    auto drawGroup = [&] (Rectangle<int> r, const String& title) {
        g.setColour (Theme::panel);
        g.fillRoundedRectangle (r.toFloat(), 8.f);
        g.setColour (Theme::outline);
        g.drawRoundedRectangle (r.toFloat(), 8.f, 1.f);
        g.setColour (Theme::accent);
        g.setFont (FontOptions (11.f, Font::bold));
        g.drawText (title, r.getX() + 12, r.getY() + 6, 200, 14, Justification::centredLeft);
    };
    const int gy = 404, gh = 168;
    drawGroup ({ 12, gy, 418, gh }, "PATTERN");
    drawGroup ({ 438, gy, 216, gh }, "GROOVE  (live)");
    drawGroup ({ 662, gy, 386, gh }, "SOUND");
}

void BasslineEditor::resized()
{
    // header: labelled combos
    auto placeCombo = [] (Combo& c, int x, int w) {
        c.label.setBounds (x, 8, w, 14);
        c.box.setBounds (x, 24, w, 26);
    };
    int x = 290;
    placeCombo (style, x, 270);        x += 278;
    placeCombo (key, x, 66);           x += 74;
    placeCombo (scale, x, 172);        x += 180;
    placeCombo (bars, x, 92);          x += 100;
    placeCombo (progression, x, 1048 - x);

    // action bar
    int y = 64;
    generateBtn.setBounds (12, y, 150, 36);
    mutateBtn.setBounds (170, y, 96, 36);
    undoBtn.setBounds (274, y, 62, 36);
    redoBtn.setBounds (340, y, 62, 36);
    lockRhythm.button.setBounds (418, y, 112, 36);
    lockPitch.button.setBounds (534, y, 104, 36);
    avoidKick.button.setBounds (642, y, 104, 36);
    slotsLabel.setBounds (760, y, 44, 36);
    for (int i = 0; i < 8; ++i)
        slotBtns[(size_t) i].setBounds (804 + i * 31, y + 3, 29, 30);

    roll.setBounds (12, 110, getWidth() - 24, 284);

    // knob groups
    const int ky = 428, kw = 66, kh = 120;
    auto placeKnob = [&] (Knob& k, int kx) {
        k.label.setBounds (kx, ky, kw, 14);
        k.slider.setBounds (kx, ky + 14, kw, kh - 14);
    };
    int kx = 20;
    for (auto* k : { &density, &complexity, &octaveJumps, &slides, &humanize, &mutation })
    {
        placeKnob (*k, kx);
        kx += 67;
    }
    kx = 446;
    for (auto* k : { &swing, &gate, &octave })
    {
        placeKnob (*k, kx);
        kx += 68;
    }
    sound.label.setBounds (0, 0, 0, 0);
    sound.box.setBounds (760, 408, 180, 22);
    synthOn.button.setBounds (946, 408, 96, 22);
    kx = 668;
    for (auto* k : { &tone, &resonance, &drive, &glide, &decay, &level })
    {
        placeKnob (*k, kx);
        kx += 63;
    }

    // footer
    y = 584;
    preview.button.setBounds (12, y, 100, 40);
    keyFollow.button.setBounds (118, y, 108, 40);
    dragBtn.setBounds (236, y, 260, 40);
    saveBtn.setBounds (504, y, 100, 40);
    infoLabel.setBounds (612, y, getWidth() - 624, 40);
}
