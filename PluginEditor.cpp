#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <array>
#include <cmath>
#include <utility>

namespace
{
    // Two-Tone Classic Red & Brushed Pewter/Slate Grey Palette
    const juce::Colour kCrimsonLight  (0xffc91e2a);
    const juce::Colour kCrimsonMid    (0xff941019);
    const juce::Colour kCrimsonDark   (0xff52060b);

    const juce::Colour kGreyHighlight (0xff616772);
    const juce::Colour kGreyFaceplate (0xff434851);
    const juce::Colour kGreyShadow    (0xff26292f);
    const juce::Colour kCharcoalWell  (0xff1b1d21);

    const juce::Colour kSilverTrim    (0xffcfd4dc);
    const juce::Colour kPewterBorder  (0xff8e95a0);
    const juce::Colour kIvoryEngrave  (0xfff7f4ed);
}

ManleyRedGreyLookAndFeel::ManleyRedGreyLookAndFeel() = default;

void ManleyRedGreyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                 float sliderPos, float rotaryStartAngle,
                                                 float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).reduced (4.0f);
    const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre  = bounds.getCentre();
    const float angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    const bool isCrimsonKnob = slider.getProperties().getWithDefault ("crimsonAccent", false);
    const int  numSteps      = static_cast<int> (slider.getProperties().getWithDefault ("numSteps", 0));

    // Radial silkscreen ticks (discrete detents for stepped switches, 11 ticks for continuous pots)
    const int tickCount = (numSteps > 1) ? numSteps : 11;
    for (int i = 0; i < tickCount; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (tickCount - 1);
        const float a = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
        const bool major = (numSteps > 1) || (i % 2 == 0);
        const float rInner = radius + 1.5f;
        const float rOuter = radius + (major ? 6.0f : 3.8f);

        g.setColour (major ? kIvoryEngrave : kSilverTrim.withAlpha (0.65f));
        g.drawLine (centre.x + std::sin (a) * rInner,
                    centre.y - std::cos (a) * rInner,
                    centre.x + std::sin (a) * rOuter,
                    centre.y - std::cos (a) * rOuter,
                    major ? 1.5f : 1.0f);

        if (numSteps > 1)
        {
            g.setColour (kCrimsonLight);
            g.fillEllipse (centre.x + std::sin (a) * (rOuter + 2.0f) - 1.5f,
                           centre.y - std::cos (a) * (rOuter + 2.0f) - 1.5f, 3.0f, 3.0f);
        }
    }

    // Cast drop shadow on metal panel
    g.setColour (juce::Colours::black.withAlpha (0.52f));
    g.fillEllipse (centre.x - radius + 2.0f, centre.y - radius + 4.0f, radius * 2.0f, radius * 2.0f);

    // Classic Manley 14-flute scalloped vintage skirt
    const float knobR = radius * 0.90f;
    juce::Path skirt;
    constexpr int numFlutes = 14;
    constexpr int steps = numFlutes * 8;
    for (int s = 0; s <= steps; ++s)
    {
        const float theta = angle + (static_cast<float> (s) / static_cast<float> (steps)) * juce::MathConstants<float>::twoPi;
        const float wave  = std::cos (static_cast<float> (numFlutes) * (theta - angle));
        const float r     = knobR * (0.952f + 0.048f * wave);
        const float px    = centre.x + std::sin (theta) * r;
        const float py    = centre.y - std::cos (theta) * r;
        if (s == 0)
            skirt.startNewSubPath (px, py);
        else
            skirt.lineTo (px, py);
    }
    skirt.closeSubPath();

    const juce::Colour skirtHi = isCrimsonKnob ? juce::Colour (0xffb81824) : juce::Colour (0xff484d56);
    const juce::Colour skirtLo = isCrimsonKnob ? juce::Colour (0xff3d0509) : juce::Colour (0xff15171b);
    juce::ColourGradient skirtGrad (skirtHi, centre.x - knobR * 0.5f, centre.y - knobR * 0.6f,
                                    skirtLo, centre.x + knobR * 0.6f, centre.y + knobR * 0.7f, true);
    g.setGradientFill (skirtGrad);
    g.fillPath (skirt);

    g.setColour (kSilverTrim.withAlpha (0.70f));
    g.strokePath (skirt, juce::PathStrokeType (1.1f));

    // Machined brushed aluminum / stainless steel center cap
    const float capR = knobR * 0.60f;
    juce::ColourGradient capGrad (juce::Colour (0xffe5e8ee), centre.x - capR * 0.45f, centre.y - capR * 0.55f,
                                  juce::Colour (0xff787f8b), centre.x + capR * 0.55f, centre.y + capR * 0.65f, true);
    g.setGradientFill (capGrad);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);

    g.setColour (juce::Colour (0xff23262c));
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

    // High-contrast pointer line
    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -knobR * 0.94f, 3.6f, knobR * 0.70f, 1.4f);
    g.setColour (isCrimsonKnob ? kIvoryEngrave : juce::Colour (0xffe81e2b));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void ManleyRedGreyLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                                 bool, bool)
{
    const auto b = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool isOn = button.getToggleState();

    // Brushed dark-slate switch plate with crimson/silver rim
    g.setColour (kCharcoalWell);
    g.fillRoundedRectangle (b, 4.5f);
    g.setColour (isOn ? kCrimsonLight : kPewterBorder.withAlpha (0.65f));
    g.drawRoundedRectangle (b, 4.5f, 1.3f);

    // Chrome toggle bat + hex nut
    const float swX = b.getX() + 12.0f;
    const float swY = b.getCentreY();

    g.setColour (kSilverTrim);
    g.fillEllipse (swX - 5.2f, swY - 5.2f, 10.4f, 10.4f);
    g.setColour (juce::Colour (0xff2b2e34));
    g.drawEllipse (swX - 5.2f, swY - 5.2f, 10.4f, 10.4f, 1.0f);

    const float tipY = isOn ? (swY - 6.5f) : (swY + 6.5f);
    g.setColour (juce::Colour (0xfff4f6f9));
    g.drawLine (swX, swY, swX, tipY, 2.8f);
    g.fillEllipse (swX - 2.0f, tipY - 2.0f, 4.0f, 4.0f);

    // Ruby red status LED
    const float ledX = b.getRight() - 12.0f;
    const float ledY = swY - 3.2f;
    if (isOn)
    {
        g.setColour (juce::Colour (0xffff2e3b).withAlpha (0.45f));
        g.fillEllipse (ledX - 2.5f, ledY - 2.5f, 11.4f, 11.4f);
        g.setColour (juce::Colour (0xffff2633));
    }
    else
    {
        g.setColour (juce::Colour (0xff421619));
    }
    g.fillEllipse (ledX, ledY, 6.4f, 6.4f);

    g.setColour (isOn ? kIvoryEngrave : kSilverTrim.withAlpha (0.68f));
    g.setFont (juce::Font (juce::FontOptions (9.8f, juce::Font::bold)));
    g.drawText (button.getButtonText(),
                b.withLeft (b.getX() + 20.0f).withRight (b.getRight() - 15.0f),
                juce::Justification::centred, false);
}

VoxBoxRedGreyAudioProcessorEditor::VoxBoxRedGreyAudioProcessorEditor (VoxBoxRedGreyAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&redGreyLookAndFeel);

    addAndMakeVisible (powerButton);
    addAndMakeVisible (lowCutButton);
    addAndMakeVisible (phaseButton);
    addAndMakeVisible (compInButton);
    addAndMakeVisible (eqInButton);
    addAndMakeVisible (xfmrButton);

    // Crimson knobs for primary Gain/Threshold/Output/Mode; Brushed Steel knobs for frequency & shaping
    setupKnob (inputGainKnob,   true,  0);
    setupKnob (driveKnob,       false, 0);

    setupKnob (compThreshKnob,  true,  0);
    setupKnob (compRatioKnob,   false, 4);
    setupKnob (compAttackKnob,  false, 5);
    setupKnob (compReleaseKnob, false, 5);

    setupKnob (lowFreqKnob,     false, 5);
    setupKnob (lowBoostKnob,    true,  0);
    setupKnob (midFreqKnob,     false, 6);
    setupKnob (midGainKnob,     true,  0);
    setupKnob (highFreqKnob,    false, 5);
    setupKnob (highBoostKnob,   true,  0);

    setupKnob (deEssFreqKnob,   false, 4);
    setupKnob (deEssKnob,       true,  0);
    setupKnob (outputKnob,      true,  0);
    setupKnob (meterModeKnob,   false, 3);

    powerAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "power", powerButton);
    lowCutAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "lowCut", lowCutButton);
    phaseAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "phase", phaseButton);
    compInAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "compIn", compInButton);
    eqInAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "eqIn", eqInButton);
    xfmrAttachment        = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (audioProcessor.apvts, "xfmr", xfmrButton);

    inputGainAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "inputGain", inputGainKnob);
    driveAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "drive", driveKnob);

    compThreshAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "compThresh", compThreshKnob);
    compRatioAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "compRatio", compRatioKnob);
    compAttackAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "compAttack", compAttackKnob);
    compReleaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "compRelease", compReleaseKnob);

    lowFreqAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "lowFreq", lowFreqKnob);
    lowBoostAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "lowBoost", lowBoostKnob);
    midFreqAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "midFreq", midFreqKnob);
    midGainAttachment     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "midGain", midGainKnob);
    highFreqAttachment    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "highFreq", highFreqKnob);
    highBoostAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "highBoost", highBoostKnob);

    deEssFreqAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "deEssFreq", deEssFreqKnob);
    deEssAttachment       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "deEss", deEssKnob);
    outputAttachment      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "output", outputKnob);
    meterModeAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (audioProcessor.apvts, "meterMode", meterModeKnob);

    setSize (1040, 470);
    startTimerHz (30);
}

VoxBoxRedGreyAudioProcessorEditor::~VoxBoxRedGreyAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VoxBoxRedGreyAudioProcessorEditor::setupKnob (juce::Slider& slider, bool isCrimsonAccent, int numSteps)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.getProperties().set ("crimsonAccent", isCrimsonAccent);
    slider.getProperties().set ("numSteps", numSteps);
    addAndMakeVisible (slider);
}

void VoxBoxRedGreyAudioProcessorEditor::timerCallback()
{
    const int mode = static_cast<int> (audioProcessor.apvts.getRawParameterValue ("meterMode")->load());
    float targetDb = 0.0f;

    if (mode == 0)
    {
        const float gr = audioProcessor.meterCompGrDb.load (std::memory_order_relaxed);
        targetDb = juce::jlimit (-20.0f, 0.0f, -gr);
    }
    else if (mode == 1)
    {
        targetDb = audioProcessor.meterOutVuDb.load (std::memory_order_relaxed);
    }
    else
    {
        const float deGr = audioProcessor.meterDeEsGrDb.load (std::memory_order_relaxed);
        targetDb = juce::jlimit (-20.0f, 0.0f, -deGr);
    }

    displayedNeedleDb += (targetDb - displayedNeedleDb) * 0.28f;
    repaint();
}

void VoxBoxRedGreyAudioProcessorEditor::drawVuMeter (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    // Heavy crimson & brushed stainless meter bezel
    g.setColour (kCharcoalWell);
    g.fillRoundedRectangle (bounds, 7.0f);
    g.setColour (kCrimsonLight);
    g.drawRoundedRectangle (bounds, 7.0f, 2.0f);
    g.setColour (kSilverTrim.withAlpha (0.75f));
    g.drawRoundedRectangle (bounds.reduced (2.5f), 5.0f, 1.0f);

    // Classic warm tungsten-illuminated cream scale card
    const auto glass = bounds.reduced (6.0f);
    juce::ColourGradient dialGrad (juce::Colour (0xfffff5d8), glass.getCentreX(), glass.getY(),
                                   juce::Colour (0xffe5c17b), glass.getCentreX(), glass.getBottom(), false);
    g.setGradientFill (dialGrad);
    g.fillRoundedRectangle (glass, 4.0f);

    const juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (glass.toNearestInt());

    const auto pivot = juce::Point<float> (glass.getCentreX(), glass.getBottom() + 106.0f);
    const float arcR = 164.0f;
    const float startRad = -0.76f;
    const float endRad   =  0.76f;

    juce::Path scaleArc;
    scaleArc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0.0f, startRad, endRad, true);
    g.setColour (juce::Colour (0xff241c18));
    g.strokePath (scaleArc, juce::PathStrokeType (1.5f));

    // Red +0 to +3 dB overload zone
    const float zeroRad = startRad + (20.0f / 23.0f) * (endRad - startRad);
    juce::Path redArc;
    redArc.addCentredArc (pivot.x, pivot.y, arcR, arcR, 0.0f, zeroRad, endRad, true);
    g.setColour (juce::Colour (0xffc91622));
    g.strokePath (redArc, juce::PathStrokeType (3.0f));

    const std::array<std::pair<float, const char*>, 7> marks = {{
        { -20.0f, "-20" }, { -10.0f, "-10" }, { -7.0f, "-7" },
        { -5.0f, "-5" }, { -3.0f, "-3" }, { 0.0f, "0" }, { 3.0f, "+3" }
    }};

    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    for (const auto& m : marks)
    {
        const float norm = (m.first + 20.0f) / 23.0f;
        const float a = startRad + norm * (endRad - startRad);
        const float x1 = pivot.x + std::sin (a) * (arcR - 5.0f);
        const float y1 = pivot.y - std::cos (a) * (arcR - 5.0f);
        const float x2 = pivot.x + std::sin (a) * (arcR + 5.0f);
        const float y2 = pivot.y - std::cos (a) * (arcR + 5.0f);

        g.setColour (m.first >= 0.0f ? juce::Colour (0xffc91622) : juce::Colour (0xff241c18));
        g.drawLine (x1, y1, x2, y2, 1.4f);

        const float tx = pivot.x + std::sin (a) * (arcR + 13.0f) - 12.0f;
        const float ty = pivot.y - std::cos (a) * (arcR + 13.0f) - 6.0f;
        g.drawText (m.second, static_cast<int> (tx), static_cast<int> (ty), 24, 12, juce::Justification::centred, false);
    }

    g.setColour (juce::Colour (0xff3a2a1e));
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText ("VU", glass.withTrimmedTop (glass.getHeight() * 0.52f), juce::Justification::centred, false);

    const int mode = static_cast<int> (audioProcessor.apvts.getRawParameterValue ("meterMode")->load());
    const char* modeTag = (mode == 0) ? "COMP GR" : (mode == 1 ? "OUT LEVEL" : "DE-ESS GR");
    g.setFont (juce::Font (juce::FontOptions (8.8f, juce::Font::bold)));
    g.drawText (modeTag,
                static_cast<int> (glass.getX() + 8.0f),
                static_cast<int> (glass.getBottom() - 17.0f),
                74, 12, juce::Justification::left, false);

    // Needle + drop shadow
    const float normNeedle = juce::jlimit (0.0f, 1.0f, (displayedNeedleDb + 20.0f) / 23.0f);
    const float needleAngle = startRad + normNeedle * (endRad - startRad);
    const float nx = pivot.x + std::sin (needleAngle) * (arcR + 5.0f);
    const float ny = pivot.y - std::cos (needleAngle) * (arcR + 5.0f);

    g.setColour (juce::Colours::black.withAlpha (0.20f));
    g.drawLine (pivot.x + 2.0f, pivot.y, nx + 2.0f, ny + 1.0f, 2.0f);
    g.setColour (juce::Colour (0xff1a120d));
    g.drawLine (pivot.x, pivot.y, nx, ny, 2.0f);

    // Peak LED
    const bool clip = audioProcessor.peakClip.load (std::memory_order_relaxed);
    const float ledX = glass.getRight() - 16.0f;
    const float ledY = glass.getBottom() - 15.0f;
    g.setColour (clip ? juce::Colour (0xffff1e2b) : juce::Colour (0xff6b262a));
    g.fillEllipse (ledX, ledY, 8.5f, 8.5f);
    g.setColour (juce::Colour (0xff3a2a1e));
    g.setFont (juce::Font (juce::FontOptions (8.2f, juce::Font::bold)));
    g.drawText ("PEAK", static_cast<int> (ledX - 30.0f), static_cast<int> (ledY - 1.0f), 26, 11, juce::Justification::right, false);

    // Glass glare reflection
    juce::Path glare;
    glare.startNewSubPath (glass.getX(), glass.getY());
    glare.lineTo (glass.getX() + glass.getWidth() * 0.40f, glass.getY());
    glare.lineTo (glass.getX() + glass.getWidth() * 0.15f, glass.getBottom());
    glare.lineTo (glass.getX(), glass.getBottom());
    glare.closeSubPath();
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.fillPath (glare);
}

void VoxBoxRedGreyAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float W = static_cast<float> (getWidth());
    const float H = static_cast<float> (getHeight());

    // 1. Brushed Pewter / Slate Grey Main Faceplate
    juce::ColourGradient greyChassis (kGreyHighlight, W * 0.5f, 0.0f,
                                      kGreyShadow,    W * 0.5f, H, false);
    greyChassis.addColour (0.45, kGreyFaceplate);
    g.setGradientFill (greyChassis);
    g.fillAll();

    // Fine brushed metal texture across grey panel
    g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (int y = 0; y < getHeight(); y += 2)
        g.drawHorizontalLine (y, 0.0f, W);

    // 2. Anodized Crimson Red 3U Rack Ears (left & right 28px)
    const auto drawRedRackEar = [&] (float x, bool isLeft)
    {
        juce::ColourGradient redEarGrad (kCrimsonLight, x, 0.0f, kCrimsonDark, x, H, false);
        redEarGrad.addColour (0.5, kCrimsonMid);
        g.setGradientFill (redEarGrad);
        g.fillRect (x, 0.0f, 28.0f, H);

        // Brushed grain on red ears
        g.setColour (juce::Colours::white.withAlpha (0.03f));
        for (int y = 0; y < getHeight(); y += 2)
            g.drawHorizontalLine (y, x, x + 28.0f);

        g.setColour (kSilverTrim.withAlpha (0.75f));
        g.drawVerticalLine (static_cast<int> (isLeft ? x + 28.0f : x), 0.0f, H);

        // 3U Rackmount slots & slotted stainless screws
        const std::array<float, 2> slotYs = { 34.0f, H - 34.0f };
        for (float sy : slotYs)
        {
            g.setColour (kCharcoalWell);
            g.fillRoundedRectangle (x + 6.0f, sy - 6.0f, 16.0f, 12.0f, 5.0f);

            const float cx = x + 14.0f;
            juce::ColourGradient screwGrad (juce::Colour (0xffeef1f6), cx - 4.0f, sy - 4.0f,
                                            juce::Colour (0xff6e7582), cx + 4.0f, sy + 4.0f, true);
            g.setGradientFill (screwGrad);
            g.fillEllipse (cx - 6.5f, sy - 6.5f, 13.0f, 13.0f);
            g.setColour (kCharcoalWell);
            g.drawEllipse (cx - 6.5f, sy - 6.5f, 13.0f, 13.0f, 1.0f);
            g.drawLine (cx - 4.0f, sy - 3.0f, cx + 4.0f, sy + 3.0f, 1.4f);
        }
    };
    drawRedRackEar (0.0f, true);
    drawRedRackEar (W - 28.0f, false);

    // 3. Crimson Red Top Header Bar with Brushed Silver & Ivory Typography
    juce::ColourGradient headerRed (kCrimsonLight, W * 0.5f, 0.0f,
                                    kCrimsonDark,  W * 0.5f, 62.0f, false);
    headerRed.addColour (0.55, kCrimsonMid);
    g.setGradientFill (headerRed);
    g.fillRect (28.0f, 0.0f, W - 56.0f, 62.0f);

    g.setColour (kSilverTrim.withAlpha (0.80f));
    g.drawHorizontalLine (62, 28.0f, W - 28.0f);

    // Outer silver & crimson pinstripe frame on grey body
    g.setColour (kSilverTrim.withAlpha (0.45f));
    g.drawRoundedRectangle (36.0f, 70.0f, W - 72.0f, H - 78.0f, 6.0f, 1.2f);

    // Ruby Power Jewel Lamp
    const bool powerOn = powerButton.getToggleState();
    if (powerOn)
    {
        g.setColour (juce::Colour (0xffff3344).withAlpha (0.48f));
        g.fillEllipse (42.0f, 16.0f, 30.0f, 30.0f);
        g.setColour (juce::Colour (0xffff293b));
    }
    else
    {
        g.setColour (juce::Colour (0xff40080c));
    }
    g.fillEllipse (48.0f, 22.0f, 18.0f, 18.0f);
    g.setColour (kSilverTrim);
    g.drawEllipse (48.0f, 22.0f, 18.0f, 18.0f, 1.5f);

    // Brand & Model Nameplate: VOXBOX RED-GREY + TAKASHI.G
    g.setColour (kIvoryEngrave);
    g.setFont (juce::Font (juce::FontOptions (23.0f, juce::Font::bold)));
    g.drawText ("VOXBOX", 76, 11, 115, 26, juce::Justification::left, false);

    // Metallic Grey-and-Crimson Badge for "RED-GREY"
    const juce::Rectangle<float> editionBadge (188.0f, 13.0f, 94.0f, 22.0f);
    g.setColour (kCharcoalWell);
    g.fillRoundedRectangle (editionBadge, 4.0f);
    g.setColour (kSilverTrim);
    g.drawRoundedRectangle (editionBadge, 4.0f, 1.2f);
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.drawText ("RED-GREY", editionBadge, juce::Justification::centred, false);

    // TAKASHI.G signature nameplate
    const juce::Rectangle<float> brandBadge (290.0f, 13.0f, 118.0f, 22.0f);
    g.setColour (kCrimsonDark);
    g.fillRoundedRectangle (brandBadge, 4.0f);
    g.setColour (kIvoryEngrave);
    g.drawRoundedRectangle (brandBadge, 4.0f, 1.2f);
    g.drawText ("TAKASHI.G", brandBadge, juce::Justification::centred, false);

    g.setColour (kSilverTrim);
    g.setFont (juce::Font (juce::FontOptions (9.8f, juce::Font::bold)));
    g.drawText ("ALL-TUBE REFERENCE VOCAL CHANNEL  ·  CLASS-A OPTO & PASSIVE EQ", 76, 39, 390, 14, juce::Justification::left, false);

    // 4. Four Authentic Manley VOXBOX Hardware Modules
    const auto drawModule = [&] (int x, int y, int w, int h, const juce::String& title, bool redHeaderBar)
    {
        const auto box = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                 static_cast<float> (w), static_cast<float> (h));
        g.setColour (kCharcoalWell.withAlpha (0.45f));
        g.fillRoundedRectangle (box, 6.0f);

        // Module header strip (alternating Crimson Red & Slate Grey)
        const auto hdr = box.withHeight (22.0f);
        g.setColour (redHeaderBar ? kCrimsonMid : juce::Colour (0xff2d3138));
        g.fillRoundedRectangle (hdr, 5.0f);

        g.setColour (redHeaderBar ? kCrimsonLight : kPewterBorder.withAlpha (0.75f));
        g.drawRoundedRectangle (box, 6.0f, 1.3f);

        g.setColour (kIvoryEngrave);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (title, x + 8, y + 2, w - 16, 18, juce::Justification::centred, false);
    };

    // Left Column: Preamp (top) + Optical Compressor (bottom)
    drawModule (44,  78, 326, 180, "1. ALL-TUBE PREAMP",          true);
    drawModule (44,  268, 326, 186, "2. ELECTRO-OPTICAL LIMITER",  false);

    // Middle Column: 3-Band Pultec-Style Passive EQ (full height 2x3 matrix)
    drawModule (382, 78, 314, 376, "3. PASSIVE PULTEC-STYLE EQ",  true);

    // Right Column: VU Meter & Output (top) + 4-Freq De-Esser (bottom)
    drawModule (708, 78, 288, 206, "4. VU METER & MASTER OUTPUT", false);
    drawModule (708, 294, 288, 160, "5. SIBILANCE DE-ESSER",      true);

    // VU Meter on top-right
    drawVuMeter (g, juce::Rectangle<float> (720.0f, 106.0f, 264.0f, 82.0f));

    // 5. Engraved Captions & Readout Pills for All 16 Knobs
    const auto drawCaption = [&] (const juce::Slider& knob, const juce::String& label, const juce::String& valText)
    {
        const auto kb = knob.getBounds();
        g.setColour (kIvoryEngrave);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (label, kb.getX() - 10, kb.getY() - 16, kb.getWidth() + 20, 14, juce::Justification::centred, false);

        const auto pill = juce::Rectangle<float> (static_cast<float> (kb.getCentreX() - 31),
                                                  static_cast<float> (kb.getBottom() + 3), 62.0f, 15.0f);
        g.setColour (kCharcoalWell);
        g.fillRoundedRectangle (pill, 3.0f);
        g.setColour (kPewterBorder.withAlpha (0.65f));
        g.drawRoundedRectangle (pill, 3.0f, 0.9f);

        g.setColour (kSilverTrim);
        g.setFont (juce::Font (juce::FontOptions (9.4f, juce::Font::bold)));
        g.drawText (valText, pill, juce::Justification::centred, false);
    };

    // Preamp captions
    const double inG = inputGainKnob.getValue();
    drawCaption (inputGainKnob, "INPUT GAIN", (inG >= 0.0 ? "+" : "") + juce::String (inG, 1) + " dB");
    drawCaption (driveKnob,     "TUBE DRIVE", juce::String (driveKnob.getValue(), 1));

    // Compressor captions
    static constexpr std::array<const char*, 4> kRatioLabels   = { "2:1", "3:1", "5:1", "10:1" };
    static constexpr std::array<const char*, 5> kAttackLabels  = { "FAST", "M.FAST", "MED", "M.SLOW", "SLOW" };
    static constexpr std::array<const char*, 5> kReleaseLabels = { "0.10 s", "0.25 s", "0.50 s", "1.20 s", "2.50 s" };

    drawCaption (compThreshKnob,  "THRESHOLD", juce::String (compThreshKnob.getValue(), 1) + " dB");
    drawCaption (compRatioKnob,   "RATIO",     kRatioLabels[static_cast<size_t> (juce::jlimit (0, 3, static_cast<int> (compRatioKnob.getValue())))]);
    drawCaption (compAttackKnob,  "ATTACK",    kAttackLabels[static_cast<size_t> (juce::jlimit (0, 4, static_cast<int> (compAttackKnob.getValue())))]);
    drawCaption (compReleaseKnob, "RELEASE",   kReleaseLabels[static_cast<size_t> (juce::jlimit (0, 4, static_cast<int> (compReleaseKnob.getValue())))]);

    // Passive EQ captions
    static constexpr std::array<const char*, 5> kLowFLabels  = { "30 Hz", "60 Hz", "100 Hz", "150 Hz", "200 Hz" };
    static constexpr std::array<const char*, 6> kMidFLabels  = { "250 Hz", "400 Hz", "700 Hz", "1.5 kHz", "3.0 kHz", "5.0 kHz" };
    static constexpr std::array<const char*, 5> kHighFLabels = { "5 kHz", "8 kHz", "10 kHz", "12 kHz", "16 kHz" };

    drawCaption (lowFreqKnob,   "LOW FREQ",   kLowFLabels[static_cast<size_t> (juce::jlimit (0, 4, static_cast<int> (lowFreqKnob.getValue())))]);
    drawCaption (lowBoostKnob,  "LOW BOOST",  "+" + juce::String (lowBoostKnob.getValue(), 1) + " dB");

    drawCaption (midFreqKnob,   "MID FREQ",   kMidFLabels[static_cast<size_t> (juce::jlimit (0, 5, static_cast<int> (midFreqKnob.getValue())))]);
    const double midG = midGainKnob.getValue();
    drawCaption (midGainKnob,   "MID DIP/PK", (midG >= 0.0 ? "+" : "") + juce::String (midG, 1) + " dB");

    drawCaption (highFreqKnob,  "HIGH FREQ",  kHighFLabels[static_cast<size_t> (juce::jlimit (0, 4, static_cast<int> (highFreqKnob.getValue())))]);
    drawCaption (highBoostKnob, "HIGH AIR",   "+" + juce::String (highBoostKnob.getValue(), 1) + " dB");

    // Output & De-Esser captions
    static constexpr std::array<const char*, 3> kMeterLabels = { "COMP GR", "OUT VU", "DE-ESS" };
    static constexpr std::array<const char*, 4> kDeEssLabels = { "3 kHz", "5 kHz", "7 kHz", "10 kHz" };

    drawCaption (meterModeKnob, "METER",      kMeterLabels[static_cast<size_t> (juce::jlimit (0, 2, static_cast<int> (meterModeKnob.getValue())))]);
    const double outG = outputKnob.getValue();
    drawCaption (outputKnob,    "OUTPUT",     (outG >= 0.0 ? "+" : "") + juce::String (outG, 1) + " dB");

    drawCaption (deEssFreqKnob, "SIB FREQ",   kDeEssLabels[static_cast<size_t> (juce::jlimit (0, 3, static_cast<int> (deEssFreqKnob.getValue())))]);
    drawCaption (deEssKnob,     "DE-ESSER",   juce::String (deEssKnob.getValue(), 1));
}

void VoxBoxRedGreyAudioProcessorEditor::resized()
{
    // Header switches
    powerButton.setBounds  (504, 18, 92, 26);
    xfmrButton.setBounds   (604, 18, 108, 26);
    compInButton.setBounds (720, 18, 96, 26);
    eqInButton.setBounds   (824, 18, 84, 26);

    // Preamp switches & knobs (x = 44..370)
    lowCutButton.setBounds (264, 122, 92, 26);
    phaseButton.setBounds  (264, 160, 92, 26);

    inputGainKnob.setBounds (64,  132, 66, 66);
    driveKnob.setBounds     (164, 132, 66, 66);

    // Compressor 4 knobs in a clean row (x = 44..370)
    constexpr int cKnob = 58;
    constexpr int cY    = 326;
    compThreshKnob.setBounds  (56,  cY, cKnob, cKnob);
    compRatioKnob.setBounds   (136, cY, cKnob, cKnob);
    compAttackKnob.setBounds  (216, cY, cKnob, cKnob);
    compReleaseKnob.setBounds (296, cY, cKnob, cKnob);

    // Passive EQ 3 rows x 2 columns (x = 382..696)
    constexpr int eqKnob = 62;
    constexpr int eqCol1 = 434;
    constexpr int eqCol2 = 578;

    lowFreqKnob.setBounds   (eqCol1, 124, eqKnob, eqKnob);
    lowBoostKnob.setBounds  (eqCol2, 124, eqKnob, eqKnob);

    midFreqKnob.setBounds   (eqCol1, 238, eqKnob, eqKnob);
    midGainKnob.setBounds   (eqCol2, 238, eqKnob, eqKnob);

    highFreqKnob.setBounds  (eqCol1, 352, eqKnob, eqKnob);
    highBoostKnob.setBounds (eqCol2, 352, eqKnob, eqKnob);

    // Right Column: Meter Mode & Output (under VU), De-Esser (bottom)
    constexpr int rKnob = 56;
    meterModeKnob.setBounds (756, 206, rKnob, rKnob);
    outputKnob.setBounds    (886, 206, rKnob, rKnob);

    deEssFreqKnob.setBounds (754, 344, 62, 62);
    deEssKnob.setBounds     (884, 344, 62, 62);
}
