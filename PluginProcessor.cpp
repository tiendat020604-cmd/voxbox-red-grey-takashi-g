#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <array>
#include <memory>
#include <vector>

VoxBoxRedGreyAudioProcessor::VoxBoxRedGreyAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
#endif
{
}

VoxBoxRedGreyAudioProcessor::~VoxBoxRedGreyAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout VoxBoxRedGreyAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Master & Preamp switches
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "power", 1 }, "Power Active", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "lowCut", 1 }, "Low Cut 80Hz", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "phase", 1 }, "Phase 180", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "compIn", 1 }, "Comp In", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "eqIn", 1 }, "EQ In", true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "xfmr", 1 }, "Output XFMR", true));

    // Preamp & Tube Drive
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "inputGain", 1 }, "Input Gain",
        juce::NormalisableRange<float> (-6.0f, 24.0f, 0.1f), 4.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "drive", 1 }, "Tube Drive",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 2.5f));

    // Manley Opto Compressor (Threshold, Ratio, 5-step Attack, 5-step Release)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "compThresh", 1 }, "Comp Threshold",
        juce::NormalisableRange<float> (-36.0f, 0.0f, 0.1f), -14.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "compRatio", 1 }, "Comp Ratio",
        juce::StringArray { "2:1", "3:1", "5:1", "10:1" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "compAttack", 1 }, "Comp Attack",
        juce::StringArray { "FAST", "M.FAST", "MED", "M.SLOW", "SLOW" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "compRelease", 1 }, "Comp Release",
        juce::StringArray { "0.1s", "0.25s", "0.5s", "1.2s", "2.5s" }, 2));

    // Pultec-Style 3-Band Passive EQ
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "lowFreq", 1 }, "Low Freq",
        juce::StringArray { "30 Hz", "60 Hz", "100 Hz", "150 Hz", "200 Hz" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "lowBoost", 1 }, "Low Boost",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "midFreq", 1 }, "Mid Freq",
        juce::StringArray { "250 Hz", "400 Hz", "700 Hz", "1.5 kHz", "3.0 kHz", "5.0 kHz" }, 1));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "midGain", 1 }, "Mid Dip/Peak",
        juce::NormalisableRange<float> (-10.0f, 10.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "highFreq", 1 }, "High Freq",
        juce::StringArray { "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "highBoost", 1 }, "High Boost",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 0.0f));

    // 4-Freq De-Esser & Output & VU Meter Mode
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "deEssFreq", 1 }, "De-Ess Freq",
        juce::StringArray { "3 kHz", "5 kHz", "7 kHz", "10 kHz" }, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "deEss", 1 }, "De-Esser",
        juce::NormalisableRange<float> (0.0f, 10.0f, 0.05f), 2.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "Output Gain",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.05f), 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "meterMode", 1 }, "Meter Mode",
        juce::StringArray { "GR", "OUT", "DE-ESS" }, 0));

    return { params.begin(), params.end() };
}

const juce::String VoxBoxRedGreyAudioProcessor::getName() const { return JucePlugin_Name; }
bool VoxBoxRedGreyAudioProcessor::acceptsMidi() const { return false; }
bool VoxBoxRedGreyAudioProcessor::producesMidi() const { return false; }
bool VoxBoxRedGreyAudioProcessor::isMidiEffect() const { return false; }
double VoxBoxRedGreyAudioProcessor::getTailLengthSeconds() const { return 0.0; }
int VoxBoxRedGreyAudioProcessor::getNumPrograms() { return 1; }
int VoxBoxRedGreyAudioProcessor::getCurrentProgram() { return 0; }
void VoxBoxRedGreyAudioProcessor::setCurrentProgram (int) {}
const juce::String VoxBoxRedGreyAudioProcessor::getProgramName (int) { return {}; }
void VoxBoxRedGreyAudioProcessor::changeProgramName (int, const juce::String&) {}

void VoxBoxRedGreyAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = (sampleRate > 0.0) ? sampleRate : 44100.0;

    for (size_t ch = 0; ch < 2; ++ch)
    {
        hpfFilters[ch].reset();
        dcBlockFilters[ch].reset();
        lowEqFilters[ch].reset();
        midEqFilters[ch].reset();
        highEqFilters[ch].reset();
        deEssBandFilters[ch].reset();
        xfmrBumpFilters[ch].reset();
        xfmrAirFilters[ch].reset();

        hpfFilters[ch].setButterworthHPF (currentSampleRate, 80.0);
        dcBlockFilters[ch].setOnePoleHPF (currentSampleRate, 7.0);
        deEssBandFilters[ch].setBandPass (currentSampleRate, 7000.0, 1.6);
        xfmrBumpFilters[ch].setPeak (currentSampleRate, 46.0, 0.72, 0.90);
        xfmrAirFilters[ch].setOnePoleLPF (currentSampleRate, 19500.0);
    }

    optoEnvFast = 0.0;
    optoEnvSlow = 0.0;
    deEssEnv    = 0.0;
    vuRmsSmooth = 0.0;
    peakHoldSamples = 0;
}

void VoxBoxRedGreyAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool VoxBoxRedGreyAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}
#endif

void VoxBoxRedGreyAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, numSamples);

    if (totalNumInputChannels == 0 || numSamples == 0)
        return;

    const bool powerOn  = apvts.getRawParameterValue ("power")->load() > 0.5f;
    if (! powerOn)
    {
        meterCompGrDb.store (0.0f, std::memory_order_relaxed);
        meterDeEsGrDb.store (0.0f, std::memory_order_relaxed);
        peakClip.store (false, std::memory_order_relaxed);

        const int numCh = std::min (2, totalNumInputChannels);
        const float* c0 = buffer.getReadPointer (0);
        const float* c1 = (numCh > 1) ? buffer.getReadPointer (1) : nullptr;
        const double vuCoeff = std::exp (-1.0 / (currentSampleRate * 0.25));
        for (int i = 0; i < numSamples; ++i)
        {
            const double s0 = static_cast<double> (c0[i]);
            const double s1 = (c1 != nullptr) ? static_cast<double> (c1[i]) : s0;
            const double outSq = (numCh > 1) ? 0.5 * (s0 * s0 + s1 * s1) : (s0 * s0);
            vuRmsSmooth = vuCoeff * vuRmsSmooth + (1.0 - vuCoeff) * outSq;
        }
        const float rmsDb = static_cast<float> (10.0 * std::log10 (vuRmsSmooth + 1.0e-12)) + 14.0f;
        meterOutVuDb.store (juce::jlimit (-20.0f, 3.0f, rmsDb), std::memory_order_relaxed);
        return;
    }

    const bool  lowCutOn     = apvts.getRawParameterValue ("lowCut")->load() > 0.5f;
    const bool  phaseInv     = apvts.getRawParameterValue ("phase")->load() > 0.5f;
    const bool  compIn       = apvts.getRawParameterValue ("compIn")->load() > 0.5f;
    const bool  eqIn         = apvts.getRawParameterValue ("eqIn")->load() > 0.5f;
    const bool  xfmrOn       = apvts.getRawParameterValue ("xfmr")->load() > 0.5f;

    const float inGainDb     = apvts.getRawParameterValue ("inputGain")->load();
    const float driveVal     = apvts.getRawParameterValue ("drive")->load();

    const float compThreshDb = apvts.getRawParameterValue ("compThresh")->load();
    const int   ratioIdx     = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("compRatio")->load()));
    const int   attIdx       = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("compAttack")->load()));
    const int   relIdx       = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("compRelease")->load()));

    const int   lowFIdx      = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("lowFreq")->load()));
    const float lowBoostDb   = apvts.getRawParameterValue ("lowBoost")->load();
    const int   midFIdx      = juce::jlimit (0, 5, static_cast<int> (apvts.getRawParameterValue ("midFreq")->load()));
    const float midGainDb    = apvts.getRawParameterValue ("midGain")->load();
    const int   highFIdx     = juce::jlimit (0, 4, static_cast<int> (apvts.getRawParameterValue ("highFreq")->load()));
    const float highBoostDb  = apvts.getRawParameterValue ("highBoost")->load();

    const int   deEssFIdx    = juce::jlimit (0, 3, static_cast<int> (apvts.getRawParameterValue ("deEssFreq")->load()));
    const float deEssVal     = apvts.getRawParameterValue ("deEss")->load();
    const float outputDb     = apvts.getRawParameterValue ("output")->load();

    static constexpr std::array<double, 4> kRatios      = { 2.0, 3.0, 5.0, 10.0 };
    static constexpr std::array<double, 5> kAttackSecs  = { 0.005, 0.012, 0.025, 0.045, 0.070 };
    static constexpr std::array<double, 5> kReleaseSecs = { 0.10, 0.25, 0.50, 1.20, 2.50 };
    static constexpr std::array<double, 5> kLowFreqs    = { 30.0, 60.0, 100.0, 150.0, 200.0 };
    static constexpr std::array<double, 6> kMidFreqs    = { 250.0, 400.0, 700.0, 1500.0, 3000.0, 5000.0 };
    static constexpr std::array<double, 5> kHighFreqs   = { 5000.0, 8000.0, 10000.0, 12000.0, 16000.0 };
    static constexpr std::array<double, 4> kDeEssFreqs  = { 3000.0, 5000.0, 7000.0, 10000.0 };

    const double compRatio  = kRatios[static_cast<size_t> (ratioIdx)];
    const double attackSec  = kAttackSecs[static_cast<size_t> (attIdx)];
    const double releaseSec = kReleaseSecs[static_cast<size_t> (relIdx)];

    const double lowHz      = kLowFreqs[static_cast<size_t> (lowFIdx)];
    const double midHz      = kMidFreqs[static_cast<size_t> (midFIdx)];
    const double highHz     = kHighFreqs[static_cast<size_t> (highFIdx)];
    const double deEssHz    = kDeEssFreqs[static_cast<size_t> (deEssFIdx)];

    for (size_t ch = 0; ch < 2; ++ch)
    {
        lowEqFilters[ch].setPeak       (currentSampleRate, lowHz, 0.65, lowBoostDb);
        midEqFilters[ch].setPeak       (currentSampleRate, midHz, 0.85, midGainDb);
        highEqFilters[ch].setHighShelf (currentSampleRate, highHz, highBoostDb);
        deEssBandFilters[ch].setBandPass (currentSampleRate, deEssHz, 1.6);
    }

    const double inGainLin  = std::pow (10.0, static_cast<double> (inGainDb) / 20.0) * (phaseInv ? -1.0 : 1.0);
    const double tubeDrive  = 1.0 + static_cast<double> (driveVal) * 0.26;
    const double tubeMakeup = 1.0 / (1.0 + static_cast<double> (driveVal) * 0.13);

    const double attCoeff     = std::exp (-1.0 / (currentSampleRate * attackSec));
    const double relFastCoeff = std::exp (-1.0 / (currentSampleRate * (releaseSec * 0.35)));
    const double relSlowCoeff = std::exp (-1.0 / (currentSampleRate * releaseSec));

    const double deEssThreshDb = -3.0 - static_cast<double> (deEssVal) * 3.5;
    const double deEssAttCoeff = std::exp (-1.0 / (currentSampleRate * 0.0010));
    const double deEssRelCoeff = std::exp (-1.0 / (currentSampleRate * 0.065));

    const double outputLin = std::pow (10.0, static_cast<double> (outputDb) / 20.0);
    const double vuCoeff   = std::exp (-1.0 / (currentSampleRate * 0.25));

    const int numCh = std::min (2, totalNumInputChannels);
    float* ch0 = buffer.getWritePointer (0);
    float* ch1 = (numCh > 1) ? buffer.getWritePointer (1) : nullptr;

    double maxCompGrBlock = 0.0;
    double maxDeEsGrBlock = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        double s[2] = {
            static_cast<double> (ch0[i]) * inGainLin,
            ((ch1 != nullptr) ? static_cast<double> (ch1[i]) : static_cast<double> (ch0[i])) * inGainLin
        };

        // 1. Preamp Low Cut (80 Hz Butterworth)
        if (lowCutOn)
        {
            for (int c = 0; c < numCh; ++c)
                s[c] = hpfFilters[static_cast<size_t> (c)].process (s[c]);
        }

        // 2. Electro-Optical Limiter / Compressor (placed early like real Manley VOXBOX)
        double compGrDb = 0.0;
        if (compIn)
        {
            const double det = (numCh > 1) ? std::max (std::abs (s[0]), std::abs (s[1])) : std::abs (s[0]);
            const double fastC = (det > optoEnvFast) ? attCoeff : relFastCoeff;
            optoEnvFast = fastC * optoEnvFast + (1.0 - fastC) * det;

            const double slowC = (optoEnvFast > optoEnvSlow) ? attCoeff : relSlowCoeff;
            optoEnvSlow = slowC * optoEnvSlow + (1.0 - slowC) * optoEnvFast;

            const double level = std::max (optoEnvFast, optoEnvSlow * 0.85);
            const double levelDb = 20.0 * std::log10 (level + 1.0e-9);

            if (levelDb > static_cast<double> (compThreshDb))
            {
                const double over = levelDb - static_cast<double> (compThreshDb);
                const double knee = 6.0;
                const double effOver = (over < knee) ? ((over * over) / (2.0 * knee)) : over;
                compGrDb = effOver * (1.0 - 1.0 / compRatio);
            }

            const double gainLin = std::pow (10.0, -compGrDb / 20.0);
            for (int c = 0; c < numCh; ++c)
                s[c] *= gainLin;
        }
        else
        {
            optoEnvFast *= 0.995;
            optoEnvSlow *= 0.995;
        }

        // 3. Class-A All-Tube Line Amp Saturation
        for (int c = 0; c < numCh; ++c)
        {
            const double driven = s[c] * tubeDrive;
            const double asym   = driven + 0.055 * driven * driven;
            const double sat    = std::tanh (asym) * tubeMakeup;
            s[c] = dcBlockFilters[static_cast<size_t> (c)].process (sat);
        }

        // 4. Pultec-Style 3-Band Passive EQ
        if (eqIn)
        {
            for (int c = 0; c < numCh; ++c)
            {
                const size_t idx = static_cast<size_t> (c);
                if (lowBoostDb > 0.02f)
                    s[c] = lowEqFilters[idx].process (s[c]);
                if (std::abs (midGainDb) > 0.02f)
                    s[c] = midEqFilters[idx].process (s[c]);
                if (highBoostDb > 0.02f)
                    s[c] = highEqFilters[idx].process (s[c]);
            }
        }

        // 5. 4-Frequency Sibilance De-Esser
        double deEssGrDb = 0.0;
        if (deEssVal > 0.05f)
        {
            double band[2] = { 0.0, 0.0 };
            for (int c = 0; c < numCh; ++c)
                band[c] = deEssBandFilters[static_cast<size_t> (c)].process (s[c]);

            const double scDet = (numCh > 1) ? std::max (std::abs (band[0]), std::abs (band[1])) : std::abs (band[0]);
            const double cEnv  = (scDet > deEssEnv) ? deEssAttCoeff : deEssRelCoeff;
            deEssEnv = cEnv * deEssEnv + (1.0 - cEnv) * scDet;

            const double scDb = 20.0 * std::log10 (deEssEnv + 1.0e-9);
            if (scDb > deEssThreshDb)
            {
                const double over = scDb - deEssThreshDb;
                deEssGrDb = std::min (15.0, over * 0.82);
                const double atten = 1.0 - std::pow (10.0, -deEssGrDb / 20.0);
                for (int c = 0; c < numCh; ++c)
                    s[c] -= atten * band[c];
            }
        }
        else
        {
            deEssEnv *= 0.99;
        }

        // 6. Custom Iron Output Transformer & Master Output
        for (int c = 0; c < numCh; ++c)
        {
            if (xfmrOn)
            {
                const size_t idx = static_cast<size_t> (c);
                s[c] = xfmrBumpFilters[idx].process (s[c]);
                s[c] = std::tanh (s[c] * 1.07) / 1.07;
                s[c] = xfmrAirFilters[idx].process (s[c]);
            }
            s[c] *= outputLin;
        }

        ch0[i] = static_cast<float> (s[0]);
        if (ch1 != nullptr)
            ch1[i] = static_cast<float> (s[1]);

        if (compGrDb > maxCompGrBlock)
            maxCompGrBlock = compGrDb;
        if (deEssGrDb > maxDeEsGrBlock)
            maxDeEsGrBlock = deEssGrDb;

        const double outSq = (numCh > 1) ? 0.5 * (s[0] * s[0] + s[1] * s[1]) : (s[0] * s[0]);
        vuRmsSmooth = vuCoeff * vuRmsSmooth + (1.0 - vuCoeff) * outSq;

        const double absPeak = (numCh > 1) ? std::max (std::abs (s[0]), std::abs (s[1])) : std::abs (s[0]);
        if (absPeak >= 0.99)
            peakHoldSamples = static_cast<int> (currentSampleRate * 0.6);
        else if (peakHoldSamples > 0)
            --peakHoldSamples;
    }

    const float rmsDb = static_cast<float> (10.0 * std::log10 (vuRmsSmooth + 1.0e-12)) + 14.0f;
    meterOutVuDb.store  (juce::jlimit (-20.0f, 3.0f, rmsDb), std::memory_order_relaxed);
    meterCompGrDb.store (static_cast<float> (juce::jlimit (0.0, 20.0, maxCompGrBlock)), std::memory_order_relaxed);
    meterDeEsGrDb.store (static_cast<float> (juce::jlimit (0.0, 20.0, maxDeEsGrBlock)), std::memory_order_relaxed);
    peakClip.store      (peakHoldSamples > 0, std::memory_order_relaxed);
}

bool VoxBoxRedGreyAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* VoxBoxRedGreyAudioProcessor::createEditor()
{
    return new VoxBoxRedGreyAudioProcessorEditor (*this);
}

void VoxBoxRedGreyAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VoxBoxRedGreyAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxBoxRedGreyAudioProcessor();
}
