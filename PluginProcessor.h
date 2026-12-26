#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cmath>

class VoxBoxRedGreyAudioProcessor : public juce::AudioProcessor
{
public:
    VoxBoxRedGreyAudioProcessor();
    ~VoxBoxRedGreyAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> meterOutVuDb  { -20.0f };
    std::atomic<float> meterCompGrDb { 0.0f };
    std::atomic<float> meterDeEsGrDb { 0.0f };
    std::atomic<bool>  peakClip      { false };

private:
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0;
        double a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;

        void reset() noexcept { z1 = 0.0; z2 = 0.0; }

        void setOnePoleHPF (double sr, double freq) noexcept
        {
            const double f = juce::jlimit (5.0, sr * 0.45, freq);
            const double x = std::exp (-2.0 * juce::MathConstants<double>::pi * f / sr);
            b0 = 0.5 * (1.0 + x);
            b1 = -0.5 * (1.0 + x);
            b2 = 0.0;
            a1 = -x;
            a2 = 0.0;
        }

        void setOnePoleLPF (double sr, double freq) noexcept
        {
            const double f = juce::jlimit (10.0, sr * 0.45, freq);
            const double x = std::exp (-2.0 * juce::MathConstants<double>::pi * f / sr);
            b0 = 1.0 - x;
            b1 = 0.0;
            b2 = 0.0;
            a1 = -x;
            a2 = 0.0;
        }

        void setButterworthHPF (double sr, double freq) noexcept
        {
            const double f = juce::jlimit (15.0, sr * 0.45, freq);
            const double w0 = 2.0 * juce::MathConstants<double>::pi * f / sr;
            const double cosW0 = std::cos (w0);
            const double sinW0 = std::sin (w0);
            const double alpha = sinW0 / std::sqrt (2.0);

            const double a0 = 1.0 + alpha;
            b0 = ((1.0 + cosW0) * 0.5) / a0;
            b1 = (-(1.0 + cosW0)) / a0;
            b2 = ((1.0 + cosW0) * 0.5) / a0;
            a1 = (-2.0 * cosW0) / a0;
            a2 = (1.0 - alpha) / a0;
        }

        void setPeak (double sr, double freq, double q, double gainDb) noexcept
        {
            const double f = juce::jlimit (15.0, sr * 0.45, freq);
            const double safeQ = std::max (0.1, q);
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w0 = 2.0 * juce::MathConstants<double>::pi * f / sr;
            const double cosW0 = std::cos (w0);
            const double sinW0 = std::sin (w0);
            const double alpha = sinW0 / (2.0 * safeQ);

            const double a0 = 1.0 + alpha / A;
            b0 = (1.0 + alpha * A) / a0;
            b1 = (-2.0 * cosW0) / a0;
            b2 = (1.0 - alpha * A) / a0;
            a1 = (-2.0 * cosW0) / a0;
            a2 = (1.0 - alpha / A) / a0;
        }

        void setHighShelf (double sr, double freq, double gainDb) noexcept
        {
            const double f = juce::jlimit (200.0, sr * 0.45, freq);
            const double A = std::pow (10.0, gainDb / 40.0);
            const double w0 = 2.0 * juce::MathConstants<double>::pi * f / sr;
            const double cosW0 = std::cos (w0);
            const double sinW0 = std::sin (w0);
            const double alpha = sinW0 * 0.5 * std::sqrt (2.0);
            const double twoSqrtAAlpha = 2.0 * std::sqrt (A) * alpha;

            const double a0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
            b0 = (A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha)) / a0;
            b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0)) / a0;
            b2 = (A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha)) / a0;
            a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosW0)) / a0;
            a2 = ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha) / a0;
        }

        void setBandPass (double sr, double freq, double q) noexcept
        {
            const double f = juce::jlimit (20.0, sr * 0.45, freq);
            const double safeQ = std::max (0.2, q);
            const double w0 = 2.0 * juce::MathConstants<double>::pi * f / sr;
            const double cosW0 = std::cos (w0);
            const double sinW0 = std::sin (w0);
            const double alpha = sinW0 / (2.0 * safeQ);

            const double a0 = 1.0 + alpha;
            b0 = alpha / a0;
            b1 = 0.0;
            b2 = -alpha / a0;
            a1 = (-2.0 * cosW0) / a0;
            a2 = (1.0 - alpha) / a0;
        }

        inline double process (double in) noexcept
        {
            const double out = in * b0 + z1;
            z1 = in * b1 - out * a1 + z2;
            z2 = in * b2 - out * a2;
            return out;
        }
    };

    double currentSampleRate = 44100.0;

    std::array<Biquad, 2> hpfFilters;
    std::array<Biquad, 2> dcBlockFilters;
    std::array<Biquad, 2> lowEqFilters;
    std::array<Biquad, 2> midEqFilters;
    std::array<Biquad, 2> highEqFilters;
    std::array<Biquad, 2> deEssBandFilters;
    std::array<Biquad, 2> xfmrBumpFilters;
    std::array<Biquad, 2> xfmrAirFilters;

    double optoEnvFast = 0.0;
    double optoEnvSlow = 0.0;
    double deEssEnv    = 0.0;
    double vuRmsSmooth = 0.0;
    int    peakHoldSamples = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoxBoxRedGreyAudioProcessor)
};
