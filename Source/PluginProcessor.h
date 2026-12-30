#pragma once
#include <JuceHeader.h>

class AbissalBaixoProcessor : public juce::AudioProcessor
{
public:
    AbissalBaixoProcessor();

    void prepareToPlay (double sampleRate, int maxBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Abissal Baixo"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadIR (const juce::File&);
    void clearIR();
    juce::String irName() const;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float p (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void updateFilters();
    void processChunk (float* data, int n);

    using Filter = juce::dsp::IIR::Filter<float>;
    double sr = 48000.0;
    int maxBlockSize = 512, program = 0;

    Filter lowCut, preHp, preHump, dcBlock;
    Filter cabHp, cabBody, cabScoop, cabBite, cabLp1, cabLp2;
    Filter toneMid, toneTreble, tonePresence, sawLow, sawMid;
    std::array<Filter, 2> toneBass, toneDepth, eqLow, eqMid, eqHigh;
    Filter fitMud, fitGrind, fitFizz;
    juce::Reverb reverb;
    juce::dsp::LinkwitzRileyFilter<float> crossover;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> lowDelay { 4096 };
    juce::dsp::Convolution convolution;
    std::atomic<bool> hasIR { false };

    juce::AudioBuffer<float> mono, highBuf, lowBuf, rightBuf;
    juce::SmoothedValue<float> inGain, outGain, lowGain, driveGain;
    float gateEnv = 0.0f, gateGain = 1.0f, compEnv = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AbissalBaixoProcessor)
};
