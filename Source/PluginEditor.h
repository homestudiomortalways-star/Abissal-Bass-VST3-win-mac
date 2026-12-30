#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AbissalLook : public juce::LookAndFeel_V4
{
public:
    AbissalLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};

class AbissalBaixoEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit AbissalBaixoEditor (AbissalBaixoProcessor&);
    ~AbissalBaixoEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Control
    {
        juce::Label label;
        juce::Slider slider;
        juce::ComboBox box;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderLink;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> boxLink;
    };
    void addControl (const char* id, const char* name, int x, int y, bool isChoice = false);
    void timerCallback() override;

    AbissalBaixoProcessor& proc;
    AbissalLook look;
    std::unique_ptr<juce::Component> background;
    juce::Component content;
    juce::OwnedArray<Control> controls;
    juce::ComboBox presetBox;
    juce::TextButton loadButton { "Carregar IR" }, clearButton { "Caixa interna" };
    juce::Label irLabel;
    std::unique_ptr<juce::FileChooser> chooser;
};
