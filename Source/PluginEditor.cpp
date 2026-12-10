#include "PluginEditor.h"

using namespace juce;
using APVTS = AudioProcessorValueTreeState;

//==============================================================================
// Small building blocks
//==============================================================================
namespace
{
const String dotSep = String (" ") + String::charToString ((juce_wchar) 0x00B7) + " "; // " · "
const String enDash = String::charToString ((juce_wchar) 0x2013);
const String arrow = String::charToString ((juce_wchar) 0x2192);

Label& styleLabel (Label& l, const String& text, float size = 11.f, Colour c = Theme::dim,
                   Theme::Weight w = Theme::Weight::SemiBold)
{
    l.setText (text, dontSendNotification);
    l.setFont (Theme::font (size, w));
    l.setColour (Label::textColourId, c);
    l.setInterceptsMouseClicks (false, false);
    return l;
}
} // namespace

struct Knob
{
    Slider slider;
    Label label;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
    bool big = false;
};

struct Combo
{
    ComboBox box;
    Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

struct Switch
{
    TextButton button;
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

/** -/+ stepper for the integer octave parameter. */
class OctaveStepper : public Component
{
public:
    OctaveStepper (APVTS& state) : param (*state.getParameter ("octave"))
    {
        attachment = std::make_unique<ParameterAttachment> (param, [this] (float) { repaint(); });
        attachment->sendInitialUpdate();
        down.getProperties().set ("icon", "minus");
        up.getProperties().set ("icon", "plus");
        for (auto* b : { &down, &up })
            addAndMakeVisible (*b);
        down.setTitle ("Octave down");
        up.setTitle ("Octave up");
        down.onClick = [this] { step (-1); };
        up.onClick = [this] { step (1); };
        setTitle ("Octave");
    }
    void resized() override
    {
        down.setBounds (0, 0, 28, getHeight());
        up.setBounds (getWidth() - 28, 0, 28, getHeight());
    }
    void paint (Graphics& g) override
    {
        const int v = (int) std::lround (param.convertFrom0to1 (param.getValue()));
        g.setColour (Theme::text);
        g.setFont (Theme::font (14.f, Theme::Weight::SemiBold));
        g.drawText ((v > 0 ? "+" : "") + String (v), getLocalBounds().reduced (28, 0), Justification::centred);
    }

private:
    void step (int d)
    {
        const int v = (int) std::lround (param.convertFrom0to1 (param.getValue()));
        attachment->setValueAsCompleteGesture ((float) jlimit (-2, 2, v + d));
    }
    RangedAudioParameter& param;
    std::unique_ptr<ParameterAttachment> attachment;
    TextButton down, up;
};

/** Pattern slot chip: click empty = store, click filled = recall, right-click = menu. */
class SlotChip : public Component, public SettableTooltipClient
{
public:
    SlotChip (BasslineProcessor& p, int i) : proc (p), index (i)
    {
        setTitle ("Slot " + String (i + 1));
        setTooltip ("Click: store (empty) or recall (filled). Right-click: overwrite or clear.");
        setMouseCursor (MouseCursor::PointingHandCursor);
    }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.f);
        const bool full = proc.slotUsed (index), active = proc.getActiveSlot() == index;
        if (full)
        {
            g.setColour (isMouseOver() ? Theme::controlHi.brighter (0.1f) : Theme::slotFull);
            g.fillRoundedRectangle (r, 4.f);
        }
        else
        {
            Path p;
            p.addRoundedRectangle (r.reduced (0.5f), 4.f);
            const float dash[] = { 3.f, 3.f };
            PathStrokeType (1.f).createDashedStroke (p, p, dash, 2);
            g.setColour (isMouseOver() ? Theme::dim : Theme::line.brighter (0.25f));
            g.fillPath (p);
        }
        if (active)
        {
            g.setColour (Theme::accent);
            g.drawRoundedRectangle (r.reduced (0.25f), 4.f, 1.75f);
        }
        g.setColour (full ? Theme::text : Theme::dim);
        g.setFont (Theme::font (11.5f, Theme::Weight::SemiBold));
        g.drawText (String (index + 1), getLocalBounds(), Justification::centred);
    }
    void mouseEnter (const MouseEvent&) override { repaint(); }
    void mouseExit (const MouseEvent&) override { repaint(); }
    void mouseUp (const MouseEvent& e) override
    {
        if (! getLocalBounds().contains (e.getPosition()))
            return;
        if (e.mods.isPopupMenu())
        {
            PopupMenu m;
            m.addSectionHeader ("Slot " + String (index + 1));
            m.addItem (1, proc.slotUsed (index) ? "Overwrite with current bassline" : "Store current bassline");
            m.addItem (2, "Clear slot", proc.slotUsed (index));
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [this] (int r) {
                if (r == 1) proc.storeSlot (index);
                if (r == 2) proc.clearSlot (index);
                if (auto* p = getParentComponent()) p->repaint();
            });
            return;
        }
        if (e.mods.isShiftDown() || ! proc.slotUsed (index))
            proc.storeSlot (index);
        else
            proc.recallSlot (index);
        if (auto* p = getParentComponent())
            p->repaint();
    }

private:
    BasslineProcessor& proc;
    int index;
};

/** Drag this onto a clip slot / the arrangement to drop the bassline as a MIDI clip. */
/** Right-click menu shared by DRAG TO CLIP and SAVE: how slides are written to the file. */
void showSlideExportMenu (BasslineProcessor& proc, Component* target)
{
    auto* prm = proc.apvts.getParameter ("slideExport");
    const int current = roundToInt (prm->convertFrom0to1 (prm->getValue()));
    PopupMenu m;
    m.addSectionHeader ("Slides in exported MIDI");
    for (int i = 0; i < BasslineProcessor::slideExportChoices.size(); ++i)
        m.addItem (i + 1, BasslineProcessor::slideExportChoices[i], true, i == current);
    m.addSeparator();
    m.addItem (-1, "Pitch bend: set your synth's bend range to match", false, false);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (target), [prm] (int r) {
        if (r > 0)
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (r - 1)));
    });
}

const String exportTip = ". Right-click to choose how slides are written (overlapping notes or pitch bend)";

class SaveButton : public TextButton
{
public:
    SaveButton (BasslineProcessor& p) : TextButton ("Save"), proc (p) {}
    std::function<void()> onSave;
    void clicked (const ModifierKeys& mods) override
    {
        if (mods.isPopupMenu())
            showSlideExportMenu (proc, this);
        else if (onSave)
            onSave();
    }

private:
    BasslineProcessor& proc;
};

class DragMidiButton : public Component, public SettableTooltipClient
{
public:
    explicit DragMidiButton (BasslineProcessor& p) : proc (p)
    {
        setTitle ("Drag to clip");
        setDescription ("Drag onto an Ableton clip slot or the arrangement to drop the bassline as a MIDI clip");
        setTooltip ("Drag onto a clip slot or the arrangement to drop the bassline as a MIDI clip" + exportTip);
        setMouseCursor (MouseCursor::DraggingHandCursor);
    }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (isMouseOver() ? Theme::accent.withAlpha (0.12f) : Colours::transparentBlack);
        g.fillRoundedRectangle (r, Theme::radius);
        g.setColour (Theme::accentLine);
        g.drawRoundedRectangle (r, Theme::radius, 1.f);

        // file icon
        const float s = 15.f / 24.f, x = 11.f, y = r.getCentreY() - 7.5f;
        auto P = [&] (float px, float py) { return Point<float> (x + px * s, y + py * s); };
        Path p;
        p.startNewSubPath (P (14, 3)); p.lineTo (P (6, 3)); p.lineTo (P (6, 21)); p.lineTo (P (19, 21)); p.lineTo (P (19, 8)); p.closeSubPath();
        p.startNewSubPath (P (14, 3)); p.lineTo (P (14, 8)); p.lineTo (P (19, 8));
        p.startNewSubPath (P (9, 15)); p.lineTo (P (12.5f, 18.5f)); p.lineTo (P (16, 15));
        p.startNewSubPath (P (12.5f, 11)); p.lineTo (P (12.5f, 18.5f));
        g.setColour (Theme::accent);
        g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setFont (Theme::font (12.f, Theme::Weight::SemiBold));
        g.drawText ("DRAG TO CLIP", getLocalBounds().withTrimmedLeft (30), Justification::centredLeft);
    }
    void mouseEnter (const MouseEvent&) override { repaint(); }
    void mouseExit (const MouseEvent&) override { repaint(); }
    void mouseDrag (const MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || dragStarted || e.getDistanceFromDragStart() < 4)
            return;
        dragStarted = true;
        const auto file = proc.exportMidiToTempFile(); // reports its own errors as a notice
        if (! file.existsAsFile())
            return;
        const String name = file.getFileName();
        const bool ok = DragAndDropContainer::performExternalDragDropOfFiles (
            { file.getFullPathName() }, false, this, [this, name] {
                dragStarted = false;
                proc.notify ("Dropped " + name);
            });
        if (! ok)
        {
            dragStarted = false;
            proc.notify ("The host didn't accept the drag. Use SAVE and import " + name + " instead.",
                         BasslineProcessor::NoticeAction::None, true);
        }
    }
    void mouseUp (const MouseEvent&) override { dragStarted = false; }
    void mouseDown (const MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
            showSlideExportMenu (proc, this);
    }

private:
    BasslineProcessor& proc;
    bool dragStarted = false;
};

/** "● Synced · 126 BPM" (+ the style's tempo range when Live is outside it). */
class StatusChip : public Component, public SettableTooltipClient
{
public:
    explicit StatusChip (BasslineProcessor& p) : proc (p) { setTitle ("Transport status"); }
    bool tempoOutsideStyle() const
    {
        const auto& st = bw::getStyles()[(size_t) proc.currentGenParams().style];
        const double bpm = proc.getBpm();
        return proc.isHostPlaying() && (bpm < st.bpmLow - 0.5 || bpm > st.bpmHigh + 0.5);
    }
    String text() const
    {
        String t;
        const auto bpm = String (proc.getBpm(), 0) + " BPM";
        if (proc.isHostPlaying()) t = "Synced" + dotSep + bpm;
        else if (proc.isPreviewing()) t = "Preview" + dotSep + bpm;
        else t = "Stopped" + dotSep + bpm;
        if (tempoOutsideStyle())
        {
            const auto& st = bw::getStyles()[(size_t) proc.currentGenParams().style];
            t << dotSep << "style " << st.bpmLow << enDash << st.bpmHigh;
        }
        return t;
    }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        const auto t = text();
        const auto f = Theme::font (12.f, Theme::Weight::SemiBold);
        const bool caution = tempoOutsideStyle();
        const float w = jmin ((float) getWidth(), GlyphArrangement::getStringWidth (f, t) + (caution ? 52.f : 34.f));
        r = r.removeFromRight (w);
        g.setColour (Theme::control);
        g.fillRoundedRectangle (r, Theme::radius);
        const auto dot = proc.isHostPlaying() ? Theme::live : proc.isPreviewing() ? Theme::accent : Theme::faint;
        g.setColour (dot);
        g.fillEllipse (r.getX() + 12.f, r.getCentreY() - 3.5f, 7.f, 7.f);
        g.setColour (Theme::text);
        g.setFont (f);
        g.drawText (t, r.withTrimmedLeft (26.f).withTrimmedRight (caution ? 18.f : 0.f), Justification::centredLeft);
        if (caution)
            Theme::drawCaution (g, r.removeFromRight (26.f), Theme::text);
        const auto& st = bw::getStyles()[(size_t) proc.currentGenParams().style];
        const String tip = tempoOutsideStyle()
                               ? "Live's tempo is outside this style's usual " + String (st.bpmLow) + enDash + String (st.bpmHigh) + " BPM"
                               : "Follows Live's transport. Turn on PREVIEW to loop while stopped.";
        if (tip != getTooltip())
            setTooltip (tip);
        setDescription (t);
    }

private:
    BasslineProcessor& proc;
};

/** Transient notices with an optional Undo, shown at the right of the action row. */
class NoticeBar : public Component
{
public:
    explicit NoticeBar (BasslineProcessor& p) : proc (p)
    {
        undo.getProperties().set ("small", true);
        undo.onClick = [this] { proc.runNoticeAction(); };
        addChildComponent (undo);
        setInterceptsMouseClicks (false, true);
    }
    void update()
    {
        const auto& n = proc.getNotice();
        if (n.id != lastId)
        {
            lastId = n.id;
            shownAt = Time::getMillisecondCounter();
            visibleText = n.text;
            isError = n.error;
            undo.setVisible (n.action != BasslineProcessor::NoticeAction::None);
            resized();
            repaint();
        }
        else if (n.action == BasslineProcessor::NoticeAction::None && undo.isVisible())
        {
            undo.setVisible (false);
        }
        const uint32 life = isError ? 9000u : 5000u;
        if (visibleText.isNotEmpty() && Time::getMillisecondCounter() - shownAt > life)
        {
            visibleText = {};
            undo.setVisible (false);
            repaint();
        }
    }
    void resized() override { undo.setBounds (getWidth() - 58, 3, 58, getHeight() - 6); }
    void paint (Graphics& g) override
    {
        if (visibleText.isEmpty())
            return;
        g.setColour (isError ? Theme::error : Theme::dim);
        g.setFont (Theme::font (12.f, Theme::Weight::Medium));
        g.drawFittedText (visibleText, getLocalBounds().withTrimmedRight (undo.isVisible() ? 66 : 0),
                          Justification::centredRight, 2);
    }

private:
    BasslineProcessor& proc;
    TextButton undo { "Undo" };
    int lastId = -1;
    uint32 shownAt = 0;
    String visibleText;
    bool isError = false;
};

/** "A minor  22 notes · seed [82590]". The seed is editable. */
class RollTitle : public Component
{
public:
    explicit RollTitle (BasslineProcessor& p) : proc (p)
    {
        seedLabel.setEditable (true, true, false);
        seedLabel.setFont (Theme::font (12.f, Theme::Weight::SemiBold));
        seedLabel.setColour (Label::textColourId, Theme::text);
        seedLabel.setColour (Label::backgroundWhenEditingColourId, Theme::control);
        seedLabel.setColour (Label::outlineWhenEditingColourId, Theme::accent);
        seedLabel.setTooltip ("Click to type a seed and recall that bassline");
        seedLabel.setTitle ("Seed");
        seedLabel.setMouseCursor (MouseCursor::IBeamCursor);
        seedLabel.onTextChange = [this] {
            const auto digits = seedLabel.getText().retainCharacters ("0123456789");
            if (digits.isNotEmpty())
                proc.generateWithSeed ((uint64_t) digits.getLargeIntValue());
            refresh();
        };
        seedLabel.onEditorShow = [this] {
            if (auto* ed = seedLabel.getCurrentTextEditor())
                ed->setInputRestrictions (12, "0123456789");
        };
        addAndMakeVisible (seedLabel);
    }
    void refresh()
    {
        const auto rp = proc.currentRenderParams();
        title = String (bw::getKeyNames()[(size_t) rp.key]) + " " + bw::getScales()[(size_t) rp.scale].name;
        const int tr = proc.getTranspose();
        if (proc.apvts.getRawParameterValue ("keyFollow")->load() > 0.5f && tr != 0) // key follow transposition
            title << " " << arrow << " " << bw::getKeyNames()[(size_t) (((rp.key + tr) % 12 + 12) % 12)];
        meta = String ((int) proc.getPattern().notes.size()) + " notes " + dotSep + " seed";
        if (! seedLabel.isBeingEdited())
            seedLabel.setText (String ((int64) proc.getSeed()), dontSendNotification);
        resized();
        repaint();
    }
    void resized() override
    {
        const float x = GlyphArrangement::getStringWidth (titleFont(), title) + 12.f
                        + GlyphArrangement::getStringWidth (metaFont(), meta) + 2.f;
        const float w = GlyphArrangement::getStringWidth (seedLabel.getFont(), seedLabel.getText()) + 12.f;
        seedLabel.setBounds ((int) x, 2, (int) w, getHeight() - 4);
    }
    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setFont (titleFont());
        g.setColour (Theme::text);
        const float tw = GlyphArrangement::getStringWidth (titleFont(), title);
        g.drawText (title, r.removeFromLeft (tw + 12.f), Justification::centredLeft);
        g.setFont (metaFont());
        g.setColour (Theme::dim);
        g.drawText (meta, r, Justification::centredLeft);
    }

private:
    static Font titleFont() { return Theme::font (14.f, Theme::Weight::SemiBold); }
    static Font metaFont() { return Theme::font (12.f, Theme::Weight::Medium); }
    BasslineProcessor& proc;
    Label seedLabel;
    String title, meta;
};

//==============================================================================
// Main view (design size 1060 x 700)
//==============================================================================
class MainView : public Component, private Timer
{
public:
    explicit MainView (BasslineProcessor& p)
        : proc (p), status (p), notice (p), rollTitle (p), dragBtn (p), roll (p), octave (p.apvts)
    {
        setupCombo (style, "style", "Style", BasslineProcessor::styleNames());
        setupCombo (key, "key", "Key", BasslineProcessor::keyNames());
        setupCombo (scale, "scale", "Scale", BasslineProcessor::scaleNames());
        setupCombo (bars, "bars", "Length", BasslineProcessor::barChoices);
        setupCombo (progression, "progression", "Chord roots", BasslineProcessor::progressionNames());
        setupCombo (sound, "sound", "Sound", BasslineProcessor::soundNames());
        sound.label.setVisible (false);

        setupKnob (density, "density", "Density", "How many optional notes play", true);
        setupKnob (complexity, "complexity", "Complexity", "Pitch variety: how far the line strays from the style's classic shape", true);
        setupKnob (octaveJumps, "octaveJumps", "Octaves", "Chance of octave jumps");
        setupKnob (slides, "slides", "Slides", "Chance of glides between notes (808 / 303 slides)");
        setupKnob (humanize, "humanize", "Humanize", "Velocity variation");
        setupKnob (swing, "swing", "Swing", "16th-note swing, applied live. Tech house sits around 54-58%");
        setupKnob (gate, "gate", "Gate", "Note length, applied live");
        setupKnob (tone, "tone", "Tone", "Filter brightness");
        setupKnob (resonance, "resonance", "Reso", "Filter resonance");
        setupKnob (drive, "drive", "Drive", "Saturation");
        setupKnob (glide, "glide", "Glide", "Slide time");
        setupKnob (decay, "decay", "Decay", "Envelope decay; turn up for long 808 tails");
        setupKnob (level, "level", "Level", "Output level of the internal sound");

        mutation.setSliderStyle (Slider::LinearHorizontal);
        mutation.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        mutation.setTitle ("Mutation amount");
        mutation.setTooltip ("How much MUTATE changes the bassline");
        mutationAtt = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "mutation", mutation);
        mutation.onValueChange = [this] { repaint (mutateBox); };
        addAndMakeVisible (mutation);
        octaveLabel.setJustificationType (Justification::centred);
        addAndMakeVisible (styleLabel (octaveLabel, "Octave"));
        addAndMakeVisible (octave);

        setupSwitch (lockRhythm, "lockRhythm", "Lock rhythm", "GENERATE and MUTATE keep the current rhythm");
        setupSwitch (lockPitch, "lockPitch", "Lock notes", "GENERATE and MUTATE keep the current note sequence");
        setupSwitch (avoidKick, "avoidKick", "Avoid kick", "Keep house basslines off the 4/4 kick (sidechain friendly)");
        setupSwitch (preview, "preview", "Preview", "Loop the bassline while Live's transport is stopped");
        setupSwitch (keyFollow, "keyFollow", "Key follow", "Play a MIDI note into this track to transpose the bassline");
        setupSwitch (synthOn, "synthOn", "On", "Internal sound. Turn off to drive your own synth from the MIDI output");
        for (auto* s : { &preview, &keyFollow, &synthOn })
            s->button.getProperties().set ("small", true);

        generateBtn.getProperties().set ("primary", true);
        generateBtn.setTitle ("Generate");
        generateBtn.onClick = [this] {
            if (proc.hasStaleSettings())
                proc.applySettings();
            else
                proc.generateNew();
        };
        mutateBtn.setTooltip ("A small variation of the current bassline");
        mutateBtn.onClick = [this] { proc.mutatePattern(); };
        undoBtn.getProperties().set ("icon", "undo");
        redoBtn.getProperties().set ("icon", "redo");
        undoBtn.setTitle ("Undo");
        redoBtn.setTitle ("Redo");
        undoBtn.setTooltip ("Undo");
        redoBtn.setTooltip ("Redo");
        undoBtn.onClick = [this] { proc.undo(); };
        redoBtn.onClick = [this] { proc.redo(); };
        saveBtn.setTooltip ("Save the bassline as a .mid file" + exportTip);
        saveBtn.getProperties().set ("small", true);
        saveBtn.onSave = [this] { saveMidiFile(); };
        prevPage.getProperties().set ("icon", "prev");
        nextPage.getProperties().set ("icon", "next");
        prevPage.setTitle ("Previous bars");
        nextPage.setTitle ("Next bars");
        prevPage.onClick = [this] { roll.setPage (roll.getPage() - 1); };
        nextPage.onClick = [this] { roll.setPage (roll.getPage() + 1); };
        roll.onPageChange = [this] { updatePager(); };
        for (auto* b : std::initializer_list<Button*> { &generateBtn, &mutateBtn, &undoBtn, &redoBtn, &saveBtn, &prevPage, &nextPage })
            addAndMakeVisible (*b);
        addChildComponent (pageLabel);
        styleLabel (pageLabel, "", 11.5f, Theme::dim);
        pageLabel.setJustificationType (Justification::centred);

        addAndMakeVisible (styleLabel (slotsLabel, "SLOTS", 11.f, Theme::dim, Theme::Weight::Bold));
        for (int i = 0; i < 8; ++i)
        {
            slotChips[(size_t) i] = std::make_unique<SlotChip> (proc, i);
            addAndMakeVisible (*slotChips[(size_t) i]);
        }

        addAndMakeVisible (status);
        addAndMakeVisible (notice);
        addAndMakeVisible (rollTitle);
        addAndMakeVisible (dragBtn);
        addAndMakeVisible (roll);

        setSize (Theme::designW, Theme::designH);
        timerCallback();
        startTimerHz (10);
    }

    ~MainView() override { stopTimer(); }

    void paint (Graphics& g) override
    {
        g.fillAll (Theme::ground);

        // rail + action row
        g.setColour (Theme::line);
        g.fillRect (0, 52, getWidth(), 1);
        g.setColour (Theme::panel2);
        g.fillRect (0, 53, getWidth(), 45);
        g.setColour (Theme::line);
        g.fillRect (0, 98, getWidth(), 1);
        g.fillRect (403, 64, 1, 22); // separator after undo/redo
        g.fillRect (850, 114, 1, 18); // separator before drag

        g.setColour (Theme::text);
        g.setFont (Theme::font (16.f, Theme::Weight::Bold));
        g.drawText ("Bassline Writer", 14, 0, 170, 52, Justification::centredLeft);

        // mutate group frame (button + amount live together)
        g.setColour (Theme::line);
        g.drawRoundedRectangle (mutateBox.toFloat().reduced (0.5f), Theme::radius, 1.f);
        g.setColour (Theme::dim);
        g.setFont (Theme::font (12.f, Theme::Weight::Medium));
        g.drawText (String (roundToInt (mutation.getValue() * 100.0)) + "%", mutateBox.withTrimmedRight (8),
                    Justification::centredRight);

        // hint strip + legend under the roll
        drawHints (g, Rectangle<int> (14, 507, getWidth() - 28, 22));

        // bottom panels
        drawPanel (g, patternPanel, "Pattern",
                   proc.isEdited() ? "Your edits are kept. Changes here wait for APPLY" : "Moving these re-rolls the bassline",
                   proc.isEdited());
        drawPanel (g, groovePanel, "Groove", "Live", false);
        drawPanel (g, soundPanel, "Sound", {}, false);
    }

    void resized() override
    {
        // header rail
        auto placeCombo = [] (Combo& c, int x, int w) {
            c.label.setBounds (x, 6, w, 14);
            c.box.setBounds (x, 21, w, 26);
        };
        placeCombo (style, 186, 204);
        placeCombo (key, 398, 56);
        placeCombo (scale, 462, 132);
        placeCombo (bars, 602, 78);
        placeCombo (progression, 688, 120);
        status.setBounds (814, 13, 232, 26);

        // action row
        generateBtn.setBounds (14, 60, 116, 30);
        mutateBox = { 138, 60, 192, 30 };
        mutateBtn.setBounds (mutateBox.getX(), 60, 76, 30);
        mutation.setBounds (mutateBox.getX() + 82, 60, 70, 30);
        undoBtn.setBounds (338, 60, 28, 30);
        redoBtn.setBounds (368, 60, 28, 30);
        lockRhythm.button.setBounds (410, 60, 124, 30);
        lockPitch.button.setBounds (540, 60, 114, 30);
        avoidKick.button.setBounds (660, 60, 114, 30);
        notice.setBounds (784, 60, 262, 30);

        // roll header
        rollTitle.setBounds (14, 109, 290, 26);
        preview.button.setBounds (306, 110, 88, 24);
        keyFollow.button.setBounds (400, 110, 100, 24);
        prevPage.setBounds (508, 110, 24, 24);
        pageLabel.setBounds (532, 110, 58, 24);
        nextPage.setBounds (590, 110, 24, 24);
        slotsLabel.setBounds (622, 110, 42, 24);
        for (int i = 0; i < 8; ++i)
            slotChips[(size_t) i]->setBounds (664 + i * 23, 111, 21, 22);
        dragBtn.setBounds (860, 109, 120, 26);
        saveBtn.setBounds (986, 109, 60, 26);

        roll.setBounds (14, 142, getWidth() - 28, 362); // notes + step lane

        // panels
        patternPanel = { 14, 536, 372, 152 };
        groovePanel = { 396, 536, 214, 152 };
        soundPanel = { 620, 536, 426, 152 };
        layoutKnobs (patternPanel, { &density, &complexity, &octaveJumps, &slides, &humanize });
        layoutKnobs (groovePanel.withTrimmedRight (82), { &swing, &gate });
        {
            // align with the small knobs: same caption row, stepper centred on the knob row
            const int y0 = groovePanel.getY() + 34 + (groovePanel.getHeight() - 40 - (16 + 18 + 56 + 20)) / 2 + 10;
            octaveLabel.setBounds (groovePanel.getRight() - 92, y0, 80, 16);
            octave.setBounds (groovePanel.getRight() - 92, y0 + 18 + 24 - 15, 80, 30);
        }
        layoutKnobs (soundPanel, { &tone, &resonance, &drive, &glide, &decay, &level });
        sound.box.setBounds (soundPanel.getRight() - 222, soundPanel.getY() + 9, 156, 26);
        synthOn.button.setBounds (soundPanel.getRight() - 60, soundPanel.getY() + 10, 48, 24);
    }

private:
    void setupCombo (Combo& c, const char* id, const String& name, const StringArray& items)
    {
        c.box.addItemList (items, 1);
        c.box.setTitle (name);
        addAndMakeVisible (c.box);
        addAndMakeVisible (styleLabel (c.label, name.toUpperCase(), 11.f));
        c.attachment = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, id, c.box);
    }

    void setupKnob (Knob& k, const char* id, const String& name, const String& tip, bool big = false)
    {
        k.big = big;
        k.slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 18);
        k.slider.setTooltip (tip);
        k.slider.setTitle (name);
        k.slider.setDescription (tip);
        k.slider.getProperties().set ("big", big);
        auto* prm = proc.apvts.getParameter (id);
        k.slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        k.label.setJustificationType (Justification::centred);
        addAndMakeVisible (k.slider);
        addAndMakeVisible (styleLabel (k.label, name, big ? 12.f : 11.5f, big ? Theme::text : Theme::dim,
                                       big ? Theme::Weight::SemiBold : Theme::Weight::Medium));
        k.attachment = std::make_unique<APVTS::SliderAttachment> (proc.apvts, id, k.slider);
    }

    void setupSwitch (Switch& s, const char* id, const String& name, const String& tip)
    {
        s.button.setButtonText (name);
        s.button.setClickingTogglesState (true);
        s.button.getProperties().set ("switch", true);
        s.button.setTooltip (tip);
        s.button.setTitle (name);
        s.button.setDescription (tip);
        addAndMakeVisible (s.button);
        s.attachment = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, id, s.button);
    }

    void layoutKnobs (Rectangle<int> panelArea, std::initializer_list<Knob*> knobs)
    {
        auto area = panelArea.reduced (10, 0).withTrimmedTop (34).withTrimmedBottom (6);
        const int w = area.getWidth() / (int) knobs.size();
        const int blockH = 16 + 18 + 56 + 20; // label + gap + big knob + value
        const int y0 = area.getY() + (area.getHeight() - blockH) / 2;
        int x = area.getX();
        for (auto* k : knobs)
        {
            const int size = k->big ? 56 : 48;
            const int top = y0 + (k->big ? 0 : 10);
            k->label.setBounds (x, top, w, 16);
            k->slider.setBounds (x + (w - 70) / 2, top + 18, 70, size + 20);
            x += w;
        }
    }

    void drawPanel (Graphics& g, Rectangle<int> r, const String& title, const String& note, bool highlight)
    {
        g.setColour (Theme::panel);
        g.fillRoundedRectangle (r.toFloat(), 8.f);
        g.setColour (Theme::line);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.f, 1.f);
        g.setColour (Theme::text);
        g.setFont (Theme::font (13.f, Theme::Weight::SemiBold));
        const auto tf = Theme::font (13.f, Theme::Weight::SemiBold);
        g.drawText (title, r.getX() + 14, r.getY() + 10, 120, 22, Justification::centredLeft);
        if (note.isNotEmpty())
        {
            int nx = r.getX() + 22 + (int) GlyphArrangement::getStringWidth (tf, title);
            if (highlight)
            {
                Theme::drawCaution (g, Rectangle<float> ((float) nx, (float) r.getY() + 10.f, 14.f, 22.f), Theme::text);
                nx += 20;
            }
            g.setColour (highlight ? Theme::text : Theme::dim);
            g.setFont (Theme::font (11.5f, Theme::Weight::Medium));
            g.drawText (note, nx, r.getY() + 10, r.getRight() - nx - 10, 22, Justification::centredLeft);
        }
    }

    void drawHints (Graphics& g, Rectangle<int> r)
    {
        auto pair = [&] (const String& bold, const String& rest) {
            const auto fb = Theme::font (11.5f, Theme::Weight::SemiBold), fr = Theme::font (11.5f, Theme::Weight::Regular);
            const int wb = (int) GlyphArrangement::getStringWidth (fb, bold) + 4;
            const int wr = (int) GlyphArrangement::getStringWidth (fr, rest) + 16;
            g.setFont (fb);
            g.setColour (Theme::text);
            g.drawText (bold, r.removeFromLeft (wb), Justification::centredLeft);
            g.setFont (fr);
            g.setColour (Theme::dim);
            g.drawText (rest, r.removeFromLeft (wr), Justification::centredLeft);
        };
        pair ("Click", "add");
        pair ("Drag", "move");
        pair ("Double-click", "delete");
        pair ("Right-click", "note options");

        // legend, right aligned
        struct Item { String name; int kind; };
        const auto gp = proc.currentGenParams();
        const auto& st = bw::getStyles()[(size_t) gp.style];
        const bool fourFloor = st.genre == bw::Genre::TechHouse || st.genre == bw::Genre::House || st.genre == bw::Genre::Acid;
        std::vector<Item> items { { "note", 0 }, { "accent", 1 }, { "slide", 2 }, { "octave jump", 3 } };
        if (st.avoidKick && gp.avoidKick)
            items.push_back ({ "on the kick", 4 });
        if (! fourFloor)
            items.push_back ({ "snare", 5 });
        const auto f = Theme::font (11.5f, Theme::Weight::Regular);
        int x = r.getRight();
        for (int i = (int) items.size() - 1; i >= 0; --i)
        {
            const int tw = (int) GlyphArrangement::getStringWidth (f, items[i].name);
            x -= tw;
            g.setFont (f);
            g.setColour (Theme::dim);
            g.drawText (items[i].name, x, r.getY(), tw + 2, r.getHeight(), Justification::centredLeft);
            x -= 20;
            const auto sw = Rectangle<float> ((float) x, (float) r.getCentreY() - 3.5f, 14.f, 7.f);
            switch (items[i].kind)
            {
                case 0: g.setColour (Theme::note); g.fillRoundedRectangle (sw, 2.f); break;
                case 1:
                {
                    g.setColour (Theme::noteAccent);
                    g.fillRoundedRectangle (sw, 2.f);
                    Path tri;
                    tri.addTriangle (sw.getRight() - 5.f, sw.getY(), sw.getRight(), sw.getY(), sw.getRight(), sw.getY() + 5.f);
                    g.setColour (Theme::ground);
                    g.fillPath (tri);
                    break;
                }
                case 2: g.setColour (Theme::slide); g.fillRect (sw.withSizeKeepingCentre (14.f, 2.5f)); break;
                case 3: g.setColour (Theme::text); g.drawRoundedRectangle (sw, 2.f, 1.3f); break;
                case 4: g.setColour (Theme::error); g.fillEllipse (sw.withSizeKeepingCentre (6.f, 6.f)); break;
                case 5: g.setColour (Theme::dim); g.fillRoundedRectangle (sw.withSizeKeepingCentre (14.f, 4.f), 2.f); break;
                default: break;
            }
            x -= 16;
        }
    }

    void updatePager()
    {
        const int pages = roll.getNumPages();
        const bool show = pages > 1;
        prevPage.setVisible (show);
        nextPage.setVisible (show);
        pageLabel.setVisible (show);
        if (show)
        {
            const int per = roll.barsPerPage(), p = roll.getPage();
            pageLabel.setText ("Bars " + String (p * per + 1) + enDash + String (p * per + per), dontSendNotification);
            prevPage.setEnabled (p > 0);
            nextPage.setEnabled (p < pages - 1);
        }
    }

    void timerCallback() override
    {
        const auto gp = proc.currentGenParams();
        const bool kickAware = bw::getStyles()[(size_t) gp.style].avoidKick;
        if (kickAware != avoidKick.button.isEnabled())
        {
            avoidKick.button.setEnabled (kickAware);
            avoidKick.button.setTooltip (kickAware ? "Keep house basslines off the 4/4 kick (sidechain friendly)"
                                                   : "This style's 808 locks to the kick, so Avoid kick doesn't apply");
        }
        const String legendSig = String (gp.style) + "/" + String ((int) gp.avoidKick);
        if (legendSig != lastLegendSig)
        {
            lastLegendSig = legendSig;
            repaint (0, 447, getWidth(), 22);
        }
        undoBtn.setEnabled (proc.canUndo());
        redoBtn.setEnabled (proc.canRedo());
        const bool stale = proc.hasStaleSettings();
        generateBtn.setButtonText (stale ? "Apply" : "Generate");
        generateBtn.setTooltip (stale ? "Re-roll with the changed Pattern settings (your hand edits are replaced; Undo brings them back)"
                                      : "New bassline (respects the locks)");
        if (stale != wasStale)
        {
            wasStale = stale;
            if (stale)
                proc.notify ("Settings changed. Press APPLY to re-roll; your edits stay until then");
        }
        if (proc.isEdited() != wasEdited)
        {
            wasEdited = proc.isEdited();
            repaint (patternPanel);
        }
        notice.update();
        status.repaint();
        rollTitle.refresh();
        updatePager();
        for (auto& c : slotChips)
            c->repaint();
    }

    void saveMidiFile()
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
                                  f = f.withFileExtension ("mid");
                                  const auto bytes = proc.currentMidiBytes();
                                  if (f.replaceWithData (bytes.data(), bytes.size()))
                                      proc.notify ("Saved " + f.getFileName());
                                  else
                                      proc.notify ("Couldn't save " + f.getFileName() + ". Check the folder is writable.",
                                                   BasslineProcessor::NoticeAction::None, true);
                              });
    }

    BasslineProcessor& proc;
    Combo style, key, scale, bars, progression, sound;
    Knob density, complexity, octaveJumps, slides, humanize, swing, gate, tone, resonance, drive, glide, decay, level;
    Slider mutation;
    std::unique_ptr<APVTS::SliderAttachment> mutationAtt;
    Switch lockRhythm, lockPitch, avoidKick, preview, keyFollow, synthOn;
    TextButton generateBtn { "Generate" }, mutateBtn { "Mutate" }, undoBtn, redoBtn, prevPage, nextPage;
    SaveButton saveBtn { proc };
    Label slotsLabel, pageLabel, octaveLabel;
    std::array<std::unique_ptr<SlotChip>, 8> slotChips;
    StatusChip status;
    NoticeBar notice;
    RollTitle rollTitle;
    DragMidiButton dragBtn;
    PianoRoll roll;
    OctaveStepper octave;
    Rectangle<int> mutateBox, patternPanel, groovePanel, soundPanel;
    std::unique_ptr<FileChooser> chooser;
    bool wasStale = false, wasEdited = false;
    String lastLegendSig;
};

//==============================================================================
BasslineEditor::BasslineEditor (BasslineProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&lnf);
    LookAndFeel::setDefaultLookAndFeel (&lnf); // popup menus / tooltips outside the component tree
    view = std::make_unique<MainView> (p);
    addAndMakeVisible (*view);
    tooltips = std::make_unique<TooltipWindow> (this, 600);

    setResizable (true, true);
    setResizeLimits (Theme::designW, Theme::designH, Theme::designW * 3 / 2, Theme::designH * 3 / 2); // never below 100%: 11px captions stay readable at 1x
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) Theme::designW / (double) Theme::designH);
    const float s = proc.getUiScale();
    setSize (roundToInt (Theme::designW * s), roundToInt (Theme::designH * s));
}

BasslineEditor::~BasslineEditor()
{
    tooltips.reset();
    view.reset();
    LookAndFeel::setDefaultLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void BasslineEditor::paint (Graphics& g) { g.fillAll (Theme::ground); }

void BasslineEditor::resized()
{
    const float s = (float) getWidth() / (float) Theme::designW;
    view->setBounds (0, 0, Theme::designW, Theme::designH);
    view->setTransform (AffineTransform::scale (s));
    proc.setUiScale (s);
}
