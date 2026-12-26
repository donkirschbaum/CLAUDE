#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Dsp.h"

namespace
{
struct Def { const char* id; const char* name; float min, max, def, step, skewMid; const char* unit; };

const Def defs[] = {
    { "gain",      "Gain",       0.0f,    24.0f,    0.0f,     0.1f,  0.0f,    " dB" },
    { "cutoff",    "Cutoff",     40.0f,   18000.0f, 12000.0f, 1.0f,  1200.0f, " Hz" },
    { "reso",      "Resonance",  0.0f,    1.0f,     0.15f,    0.01f, 0.0f,    "" },
    { "note",      "Shift",      24.0f,   72.0f,    36.0f,    1.0f,  0.0f,    "" },
    { "pitch1",    "Pitch 1",    -24.0f,  24.0f,    7.0f,     1.0f,  0.0f,    " st" },
    { "pitch2",    "Pitch 2",    -24.0f,  24.0f,    12.0f,    1.0f,  0.0f,    " st" },
    { "pitch3",    "Pitch 3",    -24.0f,  24.0f,    16.0f,    1.0f,  0.0f,    " st" },
    { "pitch4",    "Pitch 4",    -24.0f,  24.0f,    19.0f,    1.0f,  0.0f,    " st" },
    { "decay",     "Decay",      0.05f,   10.0f,    1.5f,     0.01f, 1.2f,    " s" },
    { "damp",      "Damping",    0.0f,    1.0f,     0.3f,     0.01f, 0.0f,    "" },
    { "spread",    "Spread",     0.0f,    50.0f,    6.0f,     0.1f,  0.0f,    " ct" },
    { "envamt",    "Env > Pitch",-24.0f,  24.0f,    0.0f,     0.1f,  0.0f,    " st" },
    { "envatt",    "Attack",     0.5f,    200.0f,   10.0f,    0.1f,  20.0f,   " ms" },
    { "envrel",    "Release",    10.0f,   2000.0f,  200.0f,   1.0f,  250.0f,  " ms" },
    { "comp",      "Comp",       0.0f,    1.0f,     0.4f,     0.01f, 0.0f,    "" },
    { "mix",       "Mix",        0.0f,    1.0f,     0.5f,     0.01f, 0.0f,    "" },
    { "low",       "Low",        -15.0f,  15.0f,    0.0f,     0.1f,  0.0f,    " dB" },
    { "mid",       "Mid",        -15.0f,  15.0f,    0.0f,     0.1f,  0.0f,    " dB" },
    { "high",      "High",       -15.0f,  15.0f,    0.0f,     0.1f,  0.0f,    " dB" },
    { "output",    "Output",     -24.0f,  12.0f,    0.0f,     0.1f,  0.0f,    " dB" },
};
constexpr int numDefs = int (sizeof (defs) / sizeof (defs[0]));

struct Preset { const char* name; float v[numDefs]; };

const Preset presets[] = {
    { "Dur-Akkord",    { 0, 12000, .15f, 36, 7, 12, 16, 19, 1.5f, .3f, 6, 0, 10, 200, .4f, .5f, 0, 0, 0, 0 } },
    { "Moll Flaeche",  { 0, 6000, .2f, 33, 7, 12, 15, 22, 6.0f, .45f, 14, 0, 10, 200, .5f, .6f, 0, 0, 1, 0 } },
    { "Metall",        { 9, 14000, .35f, 48, 1, 6, 13, 18, 0.8f, .05f, 20, 0, 5, 150, .6f, .7f, -3, 0, 3, -2 } },
    { "Zupf-Huellkurve", { 3, 8000, .4f, 36, 12, 19, 24, -12, 0.6f, .25f, 4, 12, 3, 250, .4f, .65f, 0, 0, 0, 0 } },
    { "Bass-Drone",    { 6, 1800, .5f, 24, 0, 7, 12, -12, 8.0f, .6f, 10, 0, 20, 400, .7f, .55f, 2, 0, -2, -3 } },
};
constexpr int numPresets = int (sizeof (presets) / sizeof (presets[0]));

juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& d : defs)
    {
        juce::NormalisableRange<float> range (d.min, d.max, d.step);
        if (d.skewMid > 0) range.setSkewForCentre (d.skewMid);

        const juce::String id (d.id), unit (d.unit);
        const int decimals = d.step >= 1.0f ? 0 : (d.step >= 0.1f ? 1 : 2);
        auto attributes = juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([id, unit, decimals] (float v, int)
            {
                if (id == "note") return juce::MidiMessage::getMidiNoteName (juce::roundToInt (v), true, true, 4);
                if (decimals == 0) return juce::String (juce::roundToInt (v)) + unit;
                return juce::String (v, decimals) + unit;
            });
        if (id == "note")
            attributes = attributes.withValueFromStringFunction ([] (const juce::String& s)
            {
                for (int n = 24; n <= 72; ++n)
                    if (juce::MidiMessage::getMidiNoteName (n, true, true, 4).equalsIgnoreCase (s.trim()))
                        return float (n);
                return s.getFloatValue();
            });
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, d.name, range, d.def, attributes));
    }
    return layout;
}
} // namespace

class FuenfklangProcessor : public juce::AudioProcessor
{
public:
    FuenfklangProcessor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "STATE", makeLayout())
    {
        for (int i = 0; i < numDefs; ++i)
            values[i] = state.getRawParameterValue (defs[i].id);
    }

    const juce::String getName() const override { return "Fuenfklang"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
        return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
    }

    void prepareToPlay (double sampleRate, int) override { engine.prepare (sampleRate); }
    void releaseResources() override {}
    void reset() override { engine.reset(); }

    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        float v[numDefs];
        for (int i = 0; i < numDefs; ++i) v[i] = values[i]->load();

        fk::Params p;
        p.gainDb = v[0]; p.cutoffHz = v[1]; p.resonance = v[2]; p.note = v[3];
        p.offsets = { v[4], v[5], v[6], v[7] };
        p.decaySec = v[8]; p.damping = v[9]; p.spreadCents = v[10];
        p.envSemis = v[11]; p.envAttackMs = v[12]; p.envReleaseMs = v[13];
        p.compAmount = v[14]; p.mix = v[15];
        p.lowDb = v[16]; p.midDb = v[17]; p.highDb = v[18]; p.outputDb = v[19];
        engine.setParams (p);

        engine.process (buffer.getWritePointer (0),
                        buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr,
                        buffer.getNumSamples());
    }

    int getNumPrograms() override { return numPresets; }
    int getCurrentProgram() override { return program; }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, numPresets) ? presets[i].name : ""; }
    void changeProgramName (int, const juce::String&) override {}
    void setCurrentProgram (int i) override
    {
        if (! juce::isPositiveAndBelow (i, numPresets) || i == program) return;
        loadPreset (i);
    }
    void loadPreset (int i)
    {
        program = i;
        for (int k = 0; k < numDefs; ++k)
        {
            auto* param = state.getParameter (defs[k].id);
            param->setValueNotifyingHost (param->convertTo0to1 (presets[i].v[k]));
        }
    }

    void getStateInformation (juce::MemoryBlock& data) override
    {
        auto tree = state.copyState();
        tree.setProperty ("program", program, nullptr);
        if (auto xml = tree.createXml()) copyXmlToBinary (*xml, data);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (state.state.getType()))
            {
                auto tree = juce::ValueTree::fromXml (*xml);
                program = juce::jlimit (0, numPresets - 1, int (tree.getProperty ("program", 0)));
                state.replaceState (tree);
            }
    }

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    juce::AudioProcessorValueTreeState state;

private:
    std::atomic<float>* values[numDefs] {};
    fk::Engine engine;
    int program = 0;
};

class FuenfklangEditor : public juce::AudioProcessorEditor
{
public:
    explicit FuenfklangEditor (FuenfklangProcessor& p) : AudioProcessorEditor (p), proc (p)
    {
        const juce::Colour accent (0xff4fd1c5);
        look.setColour (juce::Slider::rotarySliderFillColourId, accent);
        look.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2b3446));
        look.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        look.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        look.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1d2433));
        setLookAndFeel (&look);

        for (int i = 0; i < numDefs; ++i)
        {
            auto& s = sliders[i];
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 18);
            addAndMakeVisible (s);
            attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.state, defs[i].id, s);
            s.setDoubleClickReturnValue (true, defs[i].def);

            labels[i].setText (defs[i].name, juce::dontSendNotification);
            labels[i].setJustificationType (juce::Justification::centred);
            addAndMakeVisible (labels[i]);
        }

        for (int i = 0; i < numPresets; ++i) box.addItem (presets[i].name, i + 1);
        box.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        box.onChange = [this] { proc.loadPreset (box.getSelectedId() - 1); };
        addAndMakeVisible (box);

        setSize (5 * cellW + 24, headerH + 4 * cellH + 12);
    }
    ~FuenfklangEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff121722));
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
        g.drawText ("FUENFKLANG", 18, 0, 220, headerH, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff2b3446));
        for (int row = 0; row < 4; ++row)
            g.drawHorizontalLine (headerH + row * cellH, 12.0f, float (getWidth() - 12));
    }

    void resized() override
    {
        box.setBounds (getWidth() - 212, 14, 200, 28);
        // Zeilen: Eingang/Filter, Tonhoehen, Klang/Envelope, Ausgang
        const int order[4][5] = { { 0, 1, 2, 14, 15 }, { 3, 4, 5, 6, 7 }, { 8, 9, 10, 11, 12 }, { 13, 16, 17, 18, 19 } };
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 5; ++col)
            {
                const int i = order[row][col];
                juce::Rectangle<int> cell (12 + col * cellW, headerH + row * cellH, cellW, cellH);
                labels[i].setBounds (cell.removeFromTop (22));
                sliders[i].setBounds (cell.reduced (6, 2));
            }
    }

private:
    static constexpr int cellW = 108, cellH = 120, headerH = 56;
    FuenfklangProcessor& proc;
    juce::LookAndFeel_V4 look;
    juce::Slider sliders[numDefs];
    juce::Label labels[numDefs];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachments[numDefs];
    juce::ComboBox box;
};

juce::AudioProcessorEditor* FuenfklangProcessor::createEditor() { return new FuenfklangEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FuenfklangProcessor(); }
