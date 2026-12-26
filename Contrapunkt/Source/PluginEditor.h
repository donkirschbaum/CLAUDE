#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace cpui
{
    const juce::Colour bg        { 0xff15171c };
    const juce::Colour panel     { 0xff1e2128 };
    const juce::Colour panelHi   { 0xff272b34 };
    const juce::Colour text      { 0xffd9dce3 };
    const juce::Colour dimText   { 0xff8a909c };
    const juce::Colour headColours[4] = { juce::Colour (0xffffb547), juce::Colour (0xff3fd0c9),
                                          juce::Colour (0xffe15ab4), juce::Colour (0xff9ad94a) };
}

//==============================================================================
class PianoRoll : public juce::Component, private juce::Timer
{
public:
    explicit PianoRoll (ContrapunktProcessor&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    void shiftOctave (int delta) { lowNote = juce::jlimit (0, 127 - numRows, lowNote + 12 * delta); repaint(); }
    void clear();
    void generate();
    void rotate (int steps);
    void transposePattern (int semis);

private:
    void timerCallback() override;
    void commit();
    int  noteAt (int step, int pitch) const;
    int  stepAtX (float x) const;
    int  pitchAtY (float y) const;
    juce::Rectangle<float> gridArea() const;
    float stepWidth() const;
    float rowHeight() const;

    ContrapunktProcessor& proc;
    cp::Pattern pattern;
    int seenVersion = -1;

    int lowNote = 48;
    static constexpr int numRows = 36;
    static constexpr int keyWidth = 38;

    enum class Drag { None, Move, Resize } drag = Drag::None;
    int dragIndex = -1, dragStepOffset = 0, lastLength = 2;
    juce::Random rng;
};

//==============================================================================
/** Drag this into the DAW to drop the rendered sequence as MIDI clip(s); click to save the file. */
class MidiDragButton : public juce::Component, public juce::SettableTooltipClient
{
public:
    MidiDragButton (ContrapunktProcessor& p, int playheadIndex, juce::String text, juce::Colour c)
        : proc (p), index (playheadIndex), label (std::move (text)), colour (c)
    {
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setTooltip (index < 0 ? "Ziehen: alle aktiven Playheads als MIDI-Spuren in die DAW. Klicken: .mid speichern."
                              : "Ziehen: diesen Playhead als MIDI-Clip in die DAW. Klicken: .mid speichern.");
    }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragStarted = false; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    ContrapunktProcessor& proc;
    int index;
    juce::String label;
    juce::Colour colour;
    bool dragStarted = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

//==============================================================================
class PlayheadStrip : public juce::Component
{
public:
    PlayheadStrip (ContrapunktProcessor&, int index);
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    ContrapunktProcessor& proc;
    juce::TextButton random { "Rnd" };
    int index;
    juce::Colour colour;
    juce::ToggleButton onButton;
    MidiDragButton dragOut;
    juce::ComboBox rate, dir;
    juce::Slider transpose, velocity, channel, pan;
    juce::Label lRate, lDir, lTr, lVel, lCh, lPan;
    std::unique_ptr<BA> onAtt;
    std::unique_ptr<CA> rateAtt, dirAtt;
    std::unique_ptr<SA> trAtt, velAtt, chAtt, panAtt;
};

//==============================================================================
/** One cell of the modulation matrix: drag up/down, bipolar, double-click = 0. */
class MatrixCell : public juce::Slider
{
public:
    MatrixCell()
    {
        setSliderStyle (juce::Slider::LinearBarVertical);
        setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    }
    void paint (juce::Graphics&) override;
    juce::Colour colour;
};

//==============================================================================
/** The four LFOs and their amounts for every playhead parameter. */
class LfoPanel : public juce::Component
{
public:
    explicit LfoPanel (ContrapunktProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Row
    {
        juce::TextButton sync { "Sync" };
        juce::Slider hz, offset, phase;
        juce::ComboBox div, shape;
        std::unique_ptr<BA> syncAtt;
        std::unique_ptr<SA> hzAtt, offAtt, phaseAtt;
        std::unique_ptr<CA> divAtt, shapeAtt;
        juce::Rectangle<int> meter, name;
    };

    ContrapunktProcessor& proc;
    std::array<Row, cp::kNumLfos> rows;
    MatrixCell cells[cp::kNumLfos][cp::kNumPlayheads][cp::kNumTargets];
    std::vector<std::unique_ptr<SA>> cellAtts;
};

//==============================================================================
/** Bank and slot buttons: click = jump, "Speichern" + click = store, right-click = menu. */
class SlotBar : public juce::Component
{
public:
    explicit SlotBar (ContrapunktProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    struct SlotButton : public juce::TextButton
    {
        std::function<void()> onMenu;
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) { if (onMenu) onMenu(); return; }
            juce::TextButton::mouseDown (e);
        }
    };

    void slotClicked (int slot);
    void showMenu (int slot);

    ContrapunktProcessor& proc;
    juce::TextButton banks[ContrapunktProcessor::kBanks];
    SlotButton slotButtons[ContrapunktProcessor::kSlots];
    juce::TextButton save { "Speichern" };
    juce::Rectangle<int> bankLabel, slotLabel;
};

//==============================================================================
/** Overlay page: choose where the generated MIDI goes. */
class SettingsPage : public juce::Component
{
public:
    explicit SettingsPage (ContrapunktProcessor&);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onClose;

private:
    void select (int itemId);
    void updateStatus();

    ContrapunktProcessor& proc;
    juce::Label title, outLabel, status, help;
    juce::ComboBox outputs;
    juce::TextButton rescan { "Neu suchen" }, test { "Testnote senden" }, close { "Fertig" };
    juce::Array<juce::MidiDeviceInfo> devices;
};

//==============================================================================
class ContrapunktEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ContrapunktEditor (ContrapunktProcessor&);
    ~ContrapunktEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct LabeledSlider
    {
        juce::Slider slider;
        juce::Label  label;
    };

    void setupSlider (LabeledSlider&, const juce::String& name, const juce::String& paramId);
    void setupCombo (juce::ComboBox&, juce::Label&, const juce::String& name, const juce::String& paramId);

    ContrapunktProcessor& proc;
    juce::LookAndFeel_V4 lnf;

    juce::TextButton playButton { "Play" }, hostButton { "Host Sync" };
    juce::ComboBox exportBars;
    juce::Label lExport;
    std::unique_ptr<MidiDragButton> dragAll;
    juce::TooltipWindow tooltips { this, 600 };
    juce::ToggleButton keyFollow { "MIDI keys transpose" }, synthOn { "Synth" };
    LabeledSlider bpm, length, master, volume, bright, release;
    juce::ComboBox root, scale, tmode;
    juce::Label lRoot, lScale, lTmode;

    juce::TextButton octUp { "Oct +" }, octDown { "Oct -" }, viewUp { "View +" }, viewDown { "View -" }, clearBtn { "Clear" }, genBtn { "Generate" },
                     rotL { "<" }, rotR { ">" }, trUp { "Notes +1" }, trDown { "Notes -1" };

    PianoRoll roll;
    juce::String tempoReadout;
    SlotBar slotBar;
    LfoPanel lfoPanel;
    juce::TextButton tabHeads { "Playheads" }, tabLfo { "LFO + Matrix" };
    bool showLfo = false;
    void showPage (bool lfo);
    juce::TextButton setupBtn { "Setup" };
    SettingsPage settings;
    std::unique_ptr<PlayheadStrip> strips[cp::kNumPlayheads];

    std::unique_ptr<BA> playAtt, hostAtt, keyAtt, synthAtt;
    std::vector<std::unique_ptr<SA>> sliderAtts;
    std::vector<std::unique_ptr<CA>> comboAtts;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContrapunktEditor)
};
