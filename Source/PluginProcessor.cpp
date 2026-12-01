#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "FactoryPresets.h"

using namespace pf;

namespace
{
    // step length per lane (note value of one step), in quarter notes
    const juce::StringArray rateNames { "1/1", "1/2", "1/2T", "1/4D", "1/4", "1/4T", "1/8D", "1/8",
                                        "1/8T", "1/16D", "1/16", "1/16T", "1/32", "1/32T", "1/64" };
    const double rateQuarters[] { 4.0, 2.0, 4.0 / 3.0, 1.5, 1.0, 2.0 / 3.0, 0.75, 0.5,
                                  1.0 / 3.0, 0.375, 0.25, 1.0 / 6.0, 0.125, 1.0 / 12.0, 0.0625 };
    constexpr int kNumRates = 15;
    constexpr int kRate16th = 10;

    // position (in quarter notes) -> step index of a lane, with global swing on step pairs
    inline int stepAt (double pos, double stepLen, int numSteps, double swing, double& phase)
    {
        const double stepsF  = pos / stepLen;
        const double pairIdx = std::floor (stepsF * 0.5);
        const double inPair  = stepsF - 2.0 * pairIdx;   // 0..2
        const double split   = 1.0 + swing;
        long long absStep;
        if (inPair < split) { absStep = (long long) pairIdx * 2;     phase = inPair / split; }
        else                { absStep = (long long) pairIdx * 2 + 1; phase = (inPair - split) / (2.0 - split); }
        return (int) (((absStep % numSteps) + numSteps) % numSteps);
    }

    const juce::StringArray delayNames { "1/16", "1/8T", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2" };
    const double delayQuarters[]       { 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 0.75, 1.0, 1.5, 2.0 };

}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout PulseForgeProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const String& id, const String& name, NormalisableRange<float> range, float def,
                         const String& label = {})
    {
        const int decimals = range.end >= 1000.0f ? 0 : (range.end > 20.0f ? 1 : 2);
        auto toText = [decimals, label] (float v, int)
        {
            if (label == "Hz" && v >= 1000.0f)
                return String (v / 1000.0f, 2) + " kHz";
            const auto num = decimals == 0 ? String (roundToInt (v)) : String (v, decimals);
            return num + (label.isEmpty() ? String() : " " + label);
        };
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                                                           AudioParameterFloatAttributes()
                                                               .withLabel (label)
                                                               .withStringFromValueFunction (toText)));
    };
    // On/off switches as two-state choices: unlike AudioParameterBool their normalised value is
    // always exactly 0 or 1, so hosts and state save/restore round-trip without drift.
    auto addBool = [&] (const String& id, const String& name, bool def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name,
                                                            StringArray { "Off", "On" }, def ? 1 : 0));
    };
    auto addChoice = [&] (const String& id, const String& name, const StringArray& choices, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };

    // Clock
    addChoice ("syncMode", "Sync", { "Host", "Free" }, 0);
    addFloat ("freeBpm", "Free BPM", { 40.0f, 240.0f, 0.1f }, 120.0f, "BPM");
    addFloat ("swing", "Swing", { 0.0f, 0.5f }, 0.0f);

    // Sequencer: own step length (note value) and pattern length per lane
    const char* laneTitles[] { "Gate", "Filter", "Pan", "Grain" };
    for (int l = 0; l < kNumLanes; ++l)
    {
        addChoice (laneName ((Lane) l) + "Rate", String (laneTitles[l]) + " Step Length", rateNames, kRate16th);
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { laneName ((Lane) l) + "Steps", 1 },
                                                         String (laneTitles[l]) + " Steps", 1, kNumSteps, kNumSteps));
    }

    // Step values
    const float gateDefaults[kNumSteps] { 1,0,1,1, 0,1,1,0, 1,0,1,1, 0,1,0,1 };
    for (int i = 0; i < kNumSteps; ++i)
        addFloat (stepId (Lane::Gate, i), "Gate Step " + String (i + 1), { 0.0f, 1.0f }, gateDefaults[i]);
    for (int i = 0; i < kNumSteps; ++i)
        addFloat (stepId (Lane::Filter, i), "Filter Step " + String (i + 1), { 0.0f, 1.0f }, 0.5f);
    for (int i = 0; i < kNumSteps; ++i)
        addFloat (stepId (Lane::Pan, i), "Pan Step " + String (i + 1), { 0.0f, 1.0f }, 0.5f);
    for (int i = 0; i < kNumSteps; ++i)
        addFloat (stepId (Lane::Grain, i), "Grain Step " + String (i + 1), { 0.0f, 1.0f }, 1.0f);

    // Gate
    addBool ("gateOn", "Gate On", false);
    addFloat ("gateDepth", "Gate Depth", { 0.0f, 1.0f }, 1.0f);
    addFloat ("gateLen", "Gate Length", { 0.05f, 1.0f }, 0.75f);
    addFloat ("gateSmooth", "Gate Smooth", { 0.2f, 50.0f, 0.0f, 0.4f }, 3.0f, "ms");

    // Filter
    addBool ("filtOn", "Filter On", false);
    addChoice ("filtType", "Filter Type", { "Lowpass", "Bandpass", "Highpass" }, 0);
    addFloat ("cutoff", "Cutoff", { 20.0f, 20000.0f, 0.0f, 0.25f }, 800.0f, "Hz");
    addFloat ("reso", "Resonance", { 0.0f, 1.0f }, 0.4f);
    addFloat ("filtDepth", "Filter Seq Depth", { -6.0f, 6.0f }, 3.0f, "oct");
    addFloat ("filtGlide", "Filter Glide", { 0.5f, 200.0f, 0.0f, 0.4f }, 10.0f, "ms");

    // Pan
    addBool ("panOn", "Pan On", false);
    addFloat ("panDepth", "Pan Depth", { 0.0f, 1.0f }, 1.0f);

    // Granular
    addBool ("grainOn", "Granular On", false);
    addFloat ("grainSize", "Grain Size", { 10.0f, 500.0f, 0.0f, 0.4f }, 80.0f, "ms");
    addFloat ("grainDensity", "Grain Density", { 1.0f, 60.0f, 0.0f, 0.45f }, 12.0f, "Hz");
    addFloat ("grainPitch", "Grain Pitch", { -24.0f, 24.0f, 1.0f }, 0.0f, "st");
    addFloat ("grainJitter", "Grain Detune", { 0.0f, 12.0f, 0.0f, 0.4f }, 0.0f, "st");
    addFloat ("grainSpray", "Grain Spray", { 0.0f, 1.0f }, 0.2f);
    addFloat ("grainPos", "Grain Position", { 0.0f, 2000.0f, 0.0f, 0.35f }, 50.0f, "ms");
    addFloat ("grainReverse", "Grain Reverse", { 0.0f, 1.0f }, 0.0f);
    addFloat ("grainSpread", "Grain Spread", { 0.0f, 1.0f }, 0.5f);
    addBool ("grainFreeze", "Grain Freeze", false);
    addFloat ("grainMix", "Grain Mix", { 0.0f, 1.0f }, 0.5f);

    // Character
    addFloat ("drive", "Drive", { 0.0f, 1.0f }, 0.0f);
    addFloat ("bits", "Bit Depth", { 2.0f, 16.0f }, 16.0f, "bit");
    addFloat ("downsample", "Downsample", { 1.0f, 32.0f, 0.0f, 0.5f }, 1.0f, "x");

    // Delay
    addBool ("delayOn", "Delay On", false);
    addChoice ("delayTime", "Delay Time", delayNames, 4);
    addFloat ("delayFb", "Delay Feedback", { 0.0f, 0.95f }, 0.4f);
    addBool ("delayPing", "Ping Pong", true);
    addFloat ("delayMix", "Delay Mix", { 0.0f, 1.0f }, 0.3f);

    // Reverb
    addBool ("revOn", "Reverb On", false);
    addFloat ("revSize", "Reverb Size", { 0.0f, 1.0f }, 0.6f);
    addFloat ("revDamp", "Reverb Damping", { 0.0f, 1.0f }, 0.5f);
    addFloat ("revMix", "Reverb Mix", { 0.0f, 1.0f }, 0.2f);

    // Master
    addFloat ("mix", "Dry/Wet", { 0.0f, 1.0f }, 1.0f);
    addFloat ("out", "Output", { -24.0f, 12.0f }, 0.0f, "dB");

    return layout;
}

//==============================================================================
PulseForgeProcessor::PulseForgeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int l = 0; l < kNumLanes; ++l)
        for (int i = 0; i < kNumSteps; ++i)
            steps[(size_t) l][(size_t) i] = apvts.getRawParameterValue (stepId ((Lane) l, i));

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    pSwing = get ("swing");         pSyncMode = get ("syncMode");    pFreeBpm = get ("freeBpm");
    for (int l = 0; l < kNumLanes; ++l)
    {
        pLaneRate[(size_t) l]  = apvts.getRawParameterValue (laneName ((Lane) l) + "Rate");
        pLaneSteps[(size_t) l] = apvts.getRawParameterValue (laneName ((Lane) l) + "Steps");
    }
    pGateOn = get ("gateOn");       pGateDepth = get ("gateDepth");  pGateLen = get ("gateLen");
    pGateSmooth = get ("gateSmooth");
    pFiltOn = get ("filtOn");       pFiltType = get ("filtType");    pCutoff = get ("cutoff");
    pReso = get ("reso");           pFiltDepth = get ("filtDepth");  pFiltGlide = get ("filtGlide");
    pPanOn = get ("panOn");         pPanDepth = get ("panDepth");
    pGrainOn = get ("grainOn");           pGrainSize = get ("grainSize");     pGrainDensity = get ("grainDensity");
    pGrainPitch = get ("grainPitch");     pGrainJitter = get ("grainJitter"); pGrainSpray = get ("grainSpray");
    pGrainPos = get ("grainPos");         pGrainReverse = get ("grainReverse");
    pGrainSpread = get ("grainSpread");   pGrainFreeze = get ("grainFreeze"); pGrainMix = get ("grainMix");
    pDrive = get ("drive");         pBits = get ("bits");            pDownsample = get ("downsample");
    pDelayOn = get ("delayOn");     pDelayTime = get ("delayTime");  pDelayFb = get ("delayFb");
    pDelayPing = get ("delayPing"); pDelayMix = get ("delayMix");
    pRevOn = get ("revOn");         pRevSize = get ("revSize");      pRevDamp = get ("revDamp");
    pRevMix = get ("revMix");
    pMix = get ("mix");             pOut = get ("out");

    // a fresh instance starts with an audible rhythm instead of a silent pass-through
    for (int i = 0; i < kNumFactoryPresets; ++i)
        if (juce::String (factoryPresets[i].name) == "Trance Gate")
        {
            applyPreset (i);
            break;
        }

    for (auto* prm : getParameters())
        prm->addListener (this);
}

PulseForgeProcessor::~PulseForgeProcessor()
{
    for (auto* prm : getParameters())
        prm->removeListener (this);
}

const juce::StringArray& PulseForgeProcessor::rateChoices() { return rateNames; }

bool PulseForgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    const auto in = layouts.getMainInputChannelSet();
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void PulseForgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (auto& f : filters) f.reset();
    gateEnv = 1.0f; filtMod = 0.5f; panMod = 0.5f; grainMod = 1.0f;
    ppqFree = 0.0;
    granular.prepare (sampleRate);
    granularWasOn = false;
    crushHold = { 0.0f, 0.0f }; crushCounter = 0.0f;

    delayBuf.setSize (2, (int) (sampleRate * 4.5) + 4);
    delayBuf.clear();
    delayWrite = 0;
    delayLP = { 0.0f, 0.0f };
    delayTimeSmoothed.reset (sampleRate, 0.08);
    delayTimeSmoothed.setCurrentAndTargetValue ((float) (sampleRate * 0.375));

    reverb.setSampleRate (sampleRate);
    reverb.reset();

    dryBuf.setSize (2, samplesPerBlock);
    wetTmp.setSize (2, samplesPerBlock);
}

//==============================================================================
void PulseForgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0 || buffer.getNumChannels() < 2)
        return;

    // Mono input -> duplicate to right channel
    if (getTotalNumInputChannels() == 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    if (dryBuf.getNumSamples() < numSamples)
    {
        dryBuf.setSize (2, numSamples, false, false, true);
        wetTmp.setSize (2, numSamples, false, false, true);
    }
    dryBuf.copyFrom (0, 0, buffer, 0, 0, numSamples);
    dryBuf.copyFrom (1, 0, buffer, 1, 0, numSamples);

    // ---- Transport / clock -------------------------------------------------
    // Host: follow the DAW's tempo and song position while it plays (step 1 = bar start),
    //       keep running at the host tempo from the last position while it is stopped.
    // Free: own tempo (Free BPM), ignores the DAW transport.
    const bool freeMode = pSyncMode->load() > 0.5f;
    double bpm = lastBpm;
    double ppq = ppqFree;
    bool hostPlaying = false, hasHost = false;
    int  timeSigNum = 4;

    if (freeMode)
    {
        bpm = pFreeBpm->load();
    }
    else if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())
            {
                bpm = juce::jlimit (20.0, 999.0, *b);
                hasHost = true;
            }
            if (auto ts = pos->getTimeSignature())
                timeSigNum = juce::jmax (1, ts->numerator);
            hostPlaying = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition())
            {
                // playing: follow the song position; stopped: sit on the step under the cursor
                ppq = *q;
                hasHost = true;
            }
        }
    }
    // Host mode with a DAW clock: the sequencer only moves while the DAW plays.
    const bool waitingForHost = ! freeMode && hasHost && ! hostPlaying;
    if (! freeMode && ! hasHost)
        bpm = pFreeBpm->load();      // e.g. standalone app: no host clock -> use the Free BPM value
    lastBpm = bpm;

    uiBpm = bpm;
    uiPpq = ppq;
    uiHostPlaying = hostPlaying;
    uiHasHost = hasHost;
    uiFreeMode = freeMode;
    uiTimeSigNum = timeSigNum;

    const double ppqPerSample = waitingForHost ? 0.0 : bpm / 60.0 / sr;
    const double swing = pSwing->load();
    std::array<double, kNumLanes> laneLen {};
    std::array<int, kNumLanes>    laneN {};
    for (int l = 0; l < kNumLanes; ++l)
    {
        laneLen[(size_t) l] = rateQuarters[juce::jlimit (0, kNumRates - 1, (int) pLaneRate[(size_t) l]->load())];
        laneN[(size_t) l]   = juce::jlimit (1, kNumSteps, (int) pLaneSteps[(size_t) l]->load());
    }

    const bool  gateOn    = pGateOn->load() > 0.5f;
    const float gateDepth = pGateDepth->load();
    const float gateLen   = pGateLen->load();
    const float gateCoef  = 1.0f - std::exp (-1.0f / (0.001f * pGateSmooth->load() * (float) sr));

    const bool  filtOn    = pFiltOn->load() > 0.5f;
    const int   filtType  = (int) pFiltType->load();
    const float cutoff    = pCutoff->load();
    const float k         = 2.0f * (1.0f - 0.97f * pReso->load());
    const float filtDepth = pFiltDepth->load();
    const float filtCoef  = 1.0f - std::exp (-1.0f / (0.001f * pFiltGlide->load() * (float) sr));
    const float nyq       = (float) sr * 0.45f;

    const bool  panOn     = pPanOn->load() > 0.5f;
    const float panDepth  = pPanDepth->load();
    const float panCoef   = 1.0f - std::exp (-1.0f / (0.004f * (float) sr));

    const float drive     = pDrive->load();
    const float driveGain = 1.0f + drive * drive * 30.0f;
    const float driveComp = 1.0f / std::tanh (std::min (driveGain, 3.0f));
    const float bits      = pBits->load();
    const bool  crushOn   = bits < 15.9f;
    const float levels    = std::pow (2.0f, bits - 1.0f);
    const float dsFactor  = pDownsample->load();
    const bool  dsOn      = dsFactor > 1.01f;

    const bool  grainOn   = pGrainOn->load() > 0.5f;
    const float grainMix  = pGrainMix->load();
    const float grainCoef = 1.0f - std::exp (-1.0f / (0.005f * (float) sr));
    if (grainOn)
    {
        if (! granularWasOn) granular.reset();
        GranularEngine::Params gp;
        gp.sizeMs     = pGrainSize->load();
        gp.density    = pGrainDensity->load();
        gp.pitch      = pGrainPitch->load();
        gp.jitter     = pGrainJitter->load();
        gp.spray      = pGrainSpray->load();
        gp.positionMs = pGrainPos->load();
        gp.reverse    = pGrainReverse->load();
        gp.spread     = pGrainSpread->load();
        gp.freeze     = pGrainFreeze->load() > 0.5f;
        granular.setParams (gp);
    }
    granularWasOn = grainOn;

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);

    std::array<int, kNumLanes> idx {};

    for (int n = 0; n < numSamples; ++n)
    {
        // ---- step position of every lane (own length + rate, shared swing) ----
        const double pos = ppq + n * ppqPerSample;
        double phase = 0.0, unused = 0.0;
        idx[0] = stepAt (pos, laneLen[0], laneN[0], swing, phase);     // gate needs the phase
        for (int l = 1; l < kNumLanes; ++l)
            idx[(size_t) l] = stepAt (pos, laneLen[(size_t) l], laneN[(size_t) l], swing, unused);

        float l = L[n], r = R[n];

        // ---- drive ----
        if (drive > 0.001f)
        {
            l = std::tanh (l * driveGain) * driveComp / (1.0f + drive * 1.5f);
            r = std::tanh (r * driveGain) * driveComp / (1.0f + drive * 1.5f);
        }

        // ---- bitcrush / downsample ----
        if (dsOn)
        {
            crushCounter += 1.0f;
            if (crushCounter >= dsFactor)
            {
                crushCounter -= dsFactor;
                crushHold = { l, r };
            }
            l = crushHold[0];
            r = crushHold[1];
        }
        if (crushOn)
        {
            l = std::round (l * levels) / levels;
            r = std::round (r * levels) / levels;
        }

        // ---- step filter ----
        if (filtOn)
        {
            const float target = steps[1][(size_t) idx[1]]->load();
            filtMod += filtCoef * (target - filtMod);
            const float fc = juce::jlimit (20.0f, nyq, cutoff * std::exp2 ((filtMod - 0.5f) * 2.0f * filtDepth));
            const float g  = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
            l = filters[0].process (l, g, k, filtType);
            r = filters[1].process (r, g, k, filtType);
        }

        // ---- step gate ----
        if (gateOn)
        {
            const float stepVal = steps[0][(size_t) idx[0]]->load();
            const float target  = (phase < gateLen) ? stepVal : 0.0f;
            const float level   = 1.0f - gateDepth * (1.0f - target);
            gateEnv += gateCoef * (level - gateEnv);
            l *= gateEnv;
            r *= gateEnv;
        }

        // ---- step pan ----
        if (panOn)
        {
            const float target = steps[2][(size_t) idx[2]]->load();
            panMod += panCoef * (target - panMod);
            const float p = (panMod * 2.0f - 1.0f) * panDepth; // -1..1
            const float half = juce::MathConstants<float>::halfPi;
            const float gl = p > 0.0f ? std::cos (p * half) : 1.0f;
            const float gr = p < 0.0f ? std::cos (-p * half) : 1.0f;
            // fold opposite channel in so hard pans keep energy
            const float nl = l * gl + (p < 0.0f ? r * (1.0f - gr) : 0.0f);
            const float nr = r * gr + (p > 0.0f ? l * (1.0f - gl) : 0.0f);
            l = nl; r = nr;
        }

        // ---- granular (per-step amount from the GRAIN lane) ----
        if (grainOn)
        {
            const float target = steps[3][(size_t) idx[3]]->load();
            grainMod += grainCoef * (target - grainMod);
            float gl, gr;
            granular.process (l, r, gl, gr);
            const float m = grainMix * grainMod;
            l = l * (1.0f - m) + gl * m;
            r = r * (1.0f - m) + gr * m;
        }

        L[n] = l;
        R[n] = r;
    }

    for (int l = 0; l < kNumLanes; ++l)
        laneStep[(size_t) l].store (idx[(size_t) l]);

    // ---- delay ----
    if (pDelayOn->load() > 0.5f)
    {
        const int   dIdx = juce::jlimit (0, 7, (int) pDelayTime->load());
        const float dSamples = (float) juce::jlimit (1.0, (double) delayBuf.getNumSamples() - 3.0,
                                                     delayQuarters[dIdx] * 60.0 / bpm * sr);
        delayTimeSmoothed.setTargetValue (dSamples);
        const float fb   = pDelayFb->load();
        const bool  ping = pDelayPing->load() > 0.5f;
        const float dmix = pDelayMix->load();
        const int   size = delayBuf.getNumSamples();
        auto* dl = delayBuf.getWritePointer (0);
        auto* dr = delayBuf.getWritePointer (1);
        const float lpCoef = 0.35f;

        for (int n = 0; n < numSamples; ++n)
        {
            const float d = delayTimeSmoothed.getNextValue();
            float readPos = (float) delayWrite - d;
            if (readPos < 0.0f) readPos += (float) size;
            const int   i0 = (int) readPos;
            const int   i1 = (i0 + 1) % size;
            const float fr = readPos - (float) i0;
            float yl = dl[i0] + fr * (dl[i1] - dl[i0]);
            float yr = dr[i0] + fr * (dr[i1] - dr[i0]);

            delayLP[0] += lpCoef * (yl - delayLP[0]);
            delayLP[1] += lpCoef * (yr - delayLP[1]);
            const float fl = delayLP[0], frr = delayLP[1];

            const float inL = L[n], inR = R[n];
            if (ping)
            {
                dl[delayWrite] = std::tanh (0.5f * (inL + inR) + fb * frr);
                dr[delayWrite] = std::tanh (fb * fl);
            }
            else
            {
                dl[delayWrite] = std::tanh (inL + fb * fl);
                dr[delayWrite] = std::tanh (inR + fb * frr);
            }
            if (++delayWrite >= size) delayWrite = 0;

            L[n] = inL + dmix * yl;
            R[n] = inR + dmix * yr;
        }
    }
    else
    {
        delayBuf.clear();
    }

    // ---- reverb ----
    if (pRevOn->load() > 0.5f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize   = pRevSize->load();
        rp.damping    = pRevDamp->load();
        rp.wetLevel   = 1.0f;
        rp.dryLevel   = 0.0f;
        rp.width      = 1.0f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);

        wetTmp.copyFrom (0, 0, buffer, 0, 0, numSamples);
        wetTmp.copyFrom (1, 0, buffer, 1, 0, numSamples);
        reverb.processStereo (wetTmp.getWritePointer (0), wetTmp.getWritePointer (1), numSamples);

        const float rmix = pRevMix->load();
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* o = buffer.getWritePointer (ch);
            auto* w = wetTmp.getReadPointer (ch);
            for (int n = 0; n < numSamples; ++n)
                o[n] = o[n] * (1.0f - 0.5f * rmix) + w[n] * rmix;
        }
    }

    // ---- dry/wet + output ----
    const float mix = pMix->load();
    const float outGain = juce::Decibels::decibelsToGain (pOut->load());
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* o = buffer.getWritePointer (ch);
        auto* d = dryBuf.getReadPointer (ch);
        for (int n = 0; n < numSamples; ++n)
            o[n] = (d[n] * (1.0f - mix) + o[n] * mix) * outGain;
    }

    // advance free-running clock
    ppqFree = ppq + numSamples * ppqPerSample;
    if (ppqFree > 1.0e6) ppqFree = 0.0;
}

//==============================================================================
void PulseForgeProcessor::setPlain (const juce::String& id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

//==============================================================================
// Randomisation
namespace
{
    // Euclidean rhythm: k hits spread over n steps, rotated
    std::array<float, kNumSteps> euclid (int k, int n, int rot)
    {
        std::array<float, kNumSteps> out {};
        for (int i = 0; i < kNumSteps; ++i)
        {
            const int j = ((i + rot) % n + n) % n;
            out[(size_t) i] = ((j * k) % n) < k ? 1.0f : 0.0f;
        }
        return out;
    }

    std::array<float, kNumSteps> shapeLane (juce::Random& r, int kind, int period)
    {
        std::array<float, kNumSteps> out {};
        std::array<float, 5> pts {};
        for (auto& p : pts) p = r.nextFloat();
        for (int i = 0; i < kNumSteps; ++i)
        {
            const float ph = (float) (i % period) / (float) period;
            float v = 0.0f;
            switch (kind)
            {
                case 0:  v = ph; break;                                                   // ramp up
                case 1:  v = 1.0f - ph; break;                                            // ramp down
                case 2:  v = 1.0f - std::abs (2.0f * ph - 1.0f); break;                   // triangle
                case 3:  v = 0.5f + 0.5f * std::sin (juce::MathConstants<float>::twoPi * ph); break;
                case 4:  v = std::floor (ph * 4.0f) / 3.0f; break;                        // stairs
                case 5:  { const float x = (float) i / kNumSteps * 4.0f; const int a = (int) x;
                           v = pts[(size_t) a] + (x - (float) a) * (pts[(size_t) a + 1] - pts[(size_t) a]); break; }
                default: v = r.nextFloat(); break;                                        // random
            }
            out[(size_t) i] = juce::jlimit (0.0f, 1.0f, v);
        }
        return out;
    }

    int pickRate (juce::Random& r)
    {
        // weighted towards 1/16, the musical "home" of a step sequencer
        const int   rates[]   { 10, 7, 11, 12, 8, 9, 4, 6 };
        const float weights[] { 40, 20, 10, 10, 7, 6, 4, 3 };
        float total = 0; for (auto w : weights) total += w;
        float x = r.nextFloat() * total;
        for (int i = 0; i < 8; ++i) { x -= weights[i]; if (x <= 0) return rates[i]; }
        return kRate16th;
    }

    int pickSteps (juce::Random& r)
    {
        if (r.nextFloat() < 0.6f) return 16;
        const int options[] { 8, 12, 4, 6, 5, 7, 3, 9, 11, 13, 10, 15, 14 };
        return options[r.nextInt (13)];
    }
}

void PulseForgeProcessor::randomiseLane (Lane lane)
{
    pushUndo();
    juce::Random rnd;
    for (int i = 0; i < kNumSteps; ++i)
    {
        if (auto* p = apvts.getParameter (stepId (lane, i)))
        {
            float v = rnd.nextFloat();
            if (lane == Lane::Gate || lane == Lane::Grain) v = v > 0.4f ? 1.0f : 0.0f;
            p->setValueNotifyingHost (v);
        }
    }
    presetDisplayName = "Random";
}

void PulseForgeProcessor::randomiseAll (juce::int64 seed)
{
    pushUndo();
    juce::Random r;
    if (seed != 0) r.setSeed (seed);
    auto rnd = [&r] (float lo, float hi) { return lo + r.nextFloat() * (hi - lo); };
    auto chance = [&r] (float p) { return r.nextFloat() < p; };

    // ---- which modules play (at least one rhythmic lane)
    bool gate = chance (0.75f), filt = chance (0.55f), pan = chance (0.35f), grain = chance (0.4f);
    if (! (gate || filt || pan || grain)) gate = true;

    // ---- clock per lane: often shared, sometimes polymetric
    const bool sameRate = chance (0.6f), sameSteps = chance (0.55f);
    const int  baseRate = pickRate (r), baseSteps = pickSteps (r);
    for (int l = 0; l < kNumLanes; ++l)
    {
        setPlain (laneName ((Lane) l) + "Rate",  (float) (sameRate  ? baseRate  : pickRate (r)));
        setPlain (laneName ((Lane) l) + "Steps", (float) (sameSteps ? baseSteps : pickSteps (r)));
    }
    setPlain ("swing", chance (0.7f) ? 0.0f : rnd (0.05f, 0.25f));

    // ---- patterns
    auto setLane = [this] (Lane lane, const std::array<float, kNumSteps>& v)
    {
        for (int i = 0; i < kNumSteps; ++i) setPlain (stepId (lane, i), v[(size_t) i]);
    };
    {
        const int n = 16, k = 5 + r.nextInt (8);   // 5..12 hits
        auto g = euclid (k, n, r.nextInt (n));
        if (chance (0.3f)) for (auto& v : g) if (v < 0.5f && chance (0.4f)) v = 0.35f;   // ghost steps
        setLane (Lane::Gate, g);
    }
    setLane (Lane::Filter, shapeLane (r, r.nextInt (7), chance (0.5f) ? 16 : (chance (0.5f) ? 8 : 4)));
    {
        std::array<float, kNumSteps> p {};
        const int kind = r.nextInt (4);
        for (int i = 0; i < kNumSteps; ++i)
            p[(size_t) i] = kind == 0 ? (float) (i % 2)
                          : kind == 1 ? std::array<float, 4> { 0.0f, 0.5f, 1.0f, 0.5f }[(size_t) (i % 4)]
                          : kind == 2 ? 0.5f + 0.5f * std::sin (juce::MathConstants<float>::twoPi * (float) i / 16.0f)
                                      : r.nextFloat();
        setLane (Lane::Pan, p);
    }
    {
        auto g = chance (0.35f) ? std::array<float, kNumSteps> {} : euclid (3 + r.nextInt (8), 16, r.nextInt (16));
        if (g == std::array<float, kNumSteps> {}) g.fill (1.0f);
        setLane (Lane::Grain, g);
    }

    // ---- modules
    setPlain ("gateOn", gate ? 1.0f : 0.0f);
    setPlain ("gateDepth", rnd (0.6f, 1.0f));
    setPlain ("gateLen", rnd (0.35f, 0.95f));
    setPlain ("gateSmooth", rnd (0.8f, 8.0f));

    setPlain ("filtOn", filt ? 1.0f : 0.0f);
    const int ftype = chance (0.6f) ? 0 : 1 + r.nextInt (2);       // LP mostly, sometimes BP / HP
    setPlain ("filtType", (float) ftype);
    const float fLo = ftype == 2 ? 80.0f : 200.0f, fHi = ftype == 2 ? 700.0f : 2500.0f;
    setPlain ("cutoff", std::exp (rnd (std::log (fLo), std::log (fHi))));
    const float reso = rnd (0.15f, 0.7f);
    setPlain ("reso", reso);
    setPlain ("filtDepth", rnd (1.5f, ftype == 1 ? 3.0f : 5.0f) * (chance (0.8f) ? 1.0f : -1.0f));
    setPlain ("filtGlide", rnd (2.0f, 60.0f));

    setPlain ("panOn", pan ? 1.0f : 0.0f);
    setPlain ("panDepth", rnd (0.5f, 1.0f));

    const bool glitchy = chance (0.5f);
    setPlain ("grainOn", grain ? 1.0f : 0.0f);
    setPlain ("grainSize", glitchy ? rnd (15.0f, 80.0f) : rnd (80.0f, 350.0f));
    setPlain ("grainDensity", glitchy ? rnd (15.0f, 50.0f) : rnd (8.0f, 30.0f));
    {
        const float pitches[] { 0, 0, 0, 12, -12, 7, -5, 24 };
        setPlain ("grainPitch", pitches[r.nextInt (8)]);
    }
    setPlain ("grainJitter", chance (0.6f) ? rnd (0.0f, 0.3f) : rnd (0.5f, 5.0f));
    setPlain ("grainSpray", rnd (0.05f, 0.7f));
    setPlain ("grainPos", rnd (10.0f, 600.0f));
    setPlain ("grainReverse", chance (0.5f) ? 0.0f : rnd (0.2f, 0.7f));
    setPlain ("grainSpread", rnd (0.3f, 1.0f));
    setPlain ("grainFreeze", 0.0f);
    setPlain ("grainMix", rnd (0.35f, 0.8f));

    const float drive = chance (0.3f) ? rnd (0.1f, 0.55f) : 0.0f;
    setPlain ("drive", drive);
    const bool crush = chance (0.22f);
    setPlain ("bits", crush ? std::round (rnd (6.0f, 12.0f)) : 16.0f);
    setPlain ("downsample", crush && chance (0.6f) ? std::round (rnd (2.0f, 8.0f)) : 1.0f);

    setPlain ("delayOn", chance (0.45f) ? 1.0f : 0.0f);
    setPlain ("delayTime", (float) r.nextInt (8));
    setPlain ("delayFb", rnd (0.2f, 0.6f));
    setPlain ("delayPing", chance (0.7f) ? 1.0f : 0.0f);
    setPlain ("delayMix", rnd (0.12f, 0.4f));

    setPlain ("revOn", chance (0.5f) ? 1.0f : 0.0f);
    setPlain ("revSize", rnd (0.35f, 0.9f));
    setPlain ("revDamp", rnd (0.3f, 0.7f));
    setPlain ("revMix", rnd (0.1f, 0.3f));

    setPlain ("mix", 1.0f);
    // rough loudness compensation for the parts that add level
    // (a band-pass removes a lot of energy, so it gets a boost instead of a cut)
    const float filtComp = ! filt ? 0.0f : (ftype == 1 ? 5.0f : -reso * reso * 6.0f);
    setPlain ("out", -drive * 5.0f + filtComp - (grain ? 1.0f : 0.0f));

    presetDisplayName = "Random";
}

//==============================================================================
// Undo / redo history
PulseForgeProcessor::Snapshot PulseForgeProcessor::makeSnapshot() const
{
    Snapshot s;
    for (auto* p : getParameters())
        s.values.push_back (p->getValue());
    s.preset = currentPreset;
    s.name = presetDisplayName;
    return s;
}

bool PulseForgeProcessor::sameAsCurrent (const Snapshot& s) const
{
    const auto& params = getParameters();
    if (s.values.size() != (size_t) params.size()) return false;
    for (size_t i = 0; i < s.values.size(); ++i)
        if (std::abs (s.values[i] - params[(int) i]->getValue()) > 1.0e-6f)
            return false;
    return true;
}

void PulseForgeProcessor::restoreSnapshot (const Snapshot& s)
{
    const juce::ScopedValueSetter<bool> svs (restoring, true);
    const auto& params = getParameters();
    for (size_t i = 0; i < s.values.size() && i < (size_t) params.size(); ++i)
        if (std::abs (params[(int) i]->getValue() - s.values[i]) > 1.0e-7f)
            params[(int) i]->setValueNotifyingHost (s.values[i]);
    currentPreset = s.preset;
    presetDisplayName = s.name;
}

void PulseForgeProcessor::pushUndo()
{
    if (restoring) return;
    if (! undoStack.empty() && sameAsCurrent (undoStack.back())) return;
    undoStack.push_back (makeSnapshot());
    if (undoStack.size() > 200) undoStack.erase (undoStack.begin());
    redoStack.clear();
}

bool PulseForgeProcessor::undo()
{
    while (! undoStack.empty() && sameAsCurrent (undoStack.back()))   // skip no-op entries
        undoStack.pop_back();
    if (undoStack.empty()) return false;
    redoStack.push_back (makeSnapshot());
    restoreSnapshot (undoStack.back());
    undoStack.pop_back();
    return true;
}

bool PulseForgeProcessor::redo()
{
    while (! redoStack.empty() && sameAsCurrent (redoStack.back()))
        redoStack.pop_back();
    if (redoStack.empty()) return false;
    undoStack.push_back (makeSnapshot());
    restoreSnapshot (redoStack.back());
    redoStack.pop_back();
    return true;
}

void PulseForgeProcessor::parameterGestureChanged (int, bool starting)
{
    // Every knob turn, switch, step edit etc. in the editor is wrapped in a gesture:
    // remember the state before the first one so "Zurück" can return to it.
    if (restoring || ! juce::MessageManager::existsAndIsCurrentThread())
        return;
    if (starting)
    {
        if (openGestures++ == 0)
            pushUndo();
    }
    else
    {
        openGestures = juce::jmax (0, openGestures - 1);
    }
}

bool PulseForgeProcessor::isPresetModified() const
{
    if (! juce::isPositiveAndBelow (currentPreset, kNumFactoryPresets)) return true;
    return presetDisplayName != juce::String (factoryPresets[currentPreset].name);
}

//==============================================================================
int PulseForgeProcessor::getNumPrograms() { return kNumFactoryPresets; }

const juce::String PulseForgeProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, kNumFactoryPresets))
        return factoryPresets[index].name;
    return {};
}

juce::String PulseForgeProcessor::getProgramCategory (int index)
{
    if (juce::isPositiveAndBelow (index, kNumFactoryPresets))
        return factoryPresets[index].category;
    return {};
}

void PulseForgeProcessor::setCurrentProgram (int index) { applyPreset (index); }

void PulseForgeProcessor::loadPresetUndoable (int index)
{
    pushUndo();
    applyPreset (index);
}

void PulseForgeProcessor::applyPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumFactoryPresets))
        return;

    currentPreset = index;
    presetDisplayName = factoryPresets[index].name;
    const auto& pr = factoryPresets[index];

    // start from defaults so every preset sounds the same no matter what came before;
    // the clock settings (Sync / Free BPM) belong to the user, not to the preset
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (rp->paramID != "syncMode" && rp->paramID != "freeBpm")
                rp->setValueNotifyingHost (rp->getDefaultValue());

    for (int i = 0; i < kNumSteps; ++i)
    {
        setPlain (stepId (Lane::Gate, i),   pr.gate[i]);
        setPlain (stepId (Lane::Filter, i), pr.filt[i]);
        setPlain (stepId (Lane::Pan, i),    pr.pan[i]);
        setPlain (stepId (Lane::Grain, i),  pr.grain[i]);
    }
    for (int i = 0; i < pr.numValues; ++i)
        setPlain (pr.values[i].id, pr.values[i].value);
}

//==============================================================================
void PulseForgeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("presetName", presetDisplayName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PulseForgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = tree.getProperty ("preset", 0);
            presetDisplayName = tree.getProperty ("presetName", getProgramName (currentPreset)).toString();

            // Live sets saved with PulseForge 1.0/1.1 had one global "rate"/"length":
            // carry them over to every lane.
            const auto oldRate = tree.getChildWithProperty ("id", "rate");
            const bool isOld = oldRate.isValid() && ! tree.getChildWithProperty ("id", "gateRate").isValid();
            const auto oldLen = tree.getChildWithProperty ("id", "length");

            apvts.replaceState (tree);

            if (isOld)
            {
                const int oldToNew[] { 4, 7, 8, 10, 11, 12 };   // 1/4 1/8 1/8T 1/16 1/16T 1/32
                const int r = juce::jlimit (0, 5, (int) oldRate.getProperty ("value"));
                const float len = oldLen.isValid() ? (float) oldLen.getProperty ("value") : (float) kNumSteps;
                for (int l = 0; l < kNumLanes; ++l)
                {
                    setPlain (laneName ((Lane) l) + "Rate", (float) oldToNew[r]);
                    setPlain (laneName ((Lane) l) + "Steps", len);
                }
            }
        }
}

juce::AudioProcessorEditor* PulseForgeProcessor::createEditor() { return new PulseForgeEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PulseForgeProcessor(); }
