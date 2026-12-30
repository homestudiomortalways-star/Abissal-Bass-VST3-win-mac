#include "PluginEditor.h"

// Mesmo visual e mesma grade do Abissal de guitarra, em 960 x 620
namespace
{
const juce::Colour bg (0xff0d0e10), panel (0xff17181b), edge (0xff2a2c30), accent (0xff8cff4a),
                   cream (0xffd9d3c4), grey (0xff85878c);
constexpr int baseW = 960, baseH = 620;
struct Panel { const char* title; int x, y, w, h; };
const Panel panels[] = {
    { "ENTRADA", 20, 90, 220, 148 },  { "PEDAL", 256, 90, 340, 148 }, { "MIX", 612, 90, 102, 148 },
    { "AMBIENTE / SAIDA", 730, 90, 210, 148 },
    { "CABECOTE", 20, 248, 920, 148 },
    { "CAIXA", 20, 406, 225, 148 },   { "EQUALIZADOR", 256, 406, 300, 148 }, { "SUBGRAVE", 565, 406, 375, 148 },
};

struct Background : juce::Component
{
    void paint (juce::Graphics& g) override
    {
        g.fillAll (bg);
        g.setColour (cream);
        g.setFont (juce::Font (juce::FontOptions (44.0f, juce::Font::bold)));
        g.drawText ("ABISSAL", 30, 16, 300, 46, juce::Justification::centredLeft);
        g.setColour (accent);
        g.setFont (juce::Font (juce::FontOptions (13.0f)));
        g.drawText ("BAIXO PARA METAL EXTREMO", 32, 60, 300, 18, juce::Justification::centredLeft);
        for (const auto& p : panels)
        {
            const juce::Rectangle<float> r ((float) p.x, (float) p.y, (float) p.w, (float) p.h);
            g.setColour (panel);
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (edge);
            g.drawRoundedRectangle (r, 8.0f, 1.0f);
            g.setColour (grey);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            g.drawText (p.title, p.x + 10, p.y + 5, p.w - 16, 14, juce::Justification::centredLeft);
        }
    }
};
}

AbissalLook::AbissalLook()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxOutlineColourId, grey);
    setColour (juce::Label::textColourId, cream);
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::outlineColourId, edge);
    setColour (juce::ComboBox::textColourId, cream);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, edge);
    setColour (juce::TextButton::buttonColourId, panel);
    setColour (juce::TextButton::textColourOffId, cream);
}

void AbissalLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float a0, float a1, juce::Slider&)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 3.0f;
    const auto c = area.getCentre();
    const float angle = a0 + pos * (a1 - a0);
    auto arc = [&] (float end, juce::Colour col)
    {
        juce::Path path;
        path.addCentredArc (c.x, c.y, r, r, 0.0f, a0, end, true);
        g.setColour (col);
        g.strokePath (path, juce::PathStrokeType (3.0f));
    };
    arc (a1, edge);
    arc (angle, accent);
    const float body = r - 7.0f;
    g.setColour (juce::Colour (0xff222428));
    g.fillEllipse (c.x - body, c.y - body, body * 2.0f, body * 2.0f);
    g.setColour (cream);
    g.drawLine ({ c.getPointOnCircumference (body * 0.15f, angle), c.getPointOnCircumference (body * 0.75f, angle) }, 2.5f);
}

// x = centro do controle, y = topo do rotulo
void AbissalBaixoEditor::addControl (const char* id, const char* name, int x, int y, bool isChoice)
{
    auto* c = controls.add (new Control());
    c->label.setText (name, juce::dontSendNotification);
    c->label.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    c->label.setJustificationType (juce::Justification::centred);
    c->label.setBounds (x - 48, y, 96, 18);
    content.addAndMakeVisible (c->label);

    if (isChoice)
    {
        auto* param = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id));
        c->box.addItemList (param->choices, 1);
        c->box.setBounds (x - 54, y + 36, 108, 28);
        content.addAndMakeVisible (c->box);
        c->boxLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, c->box);
    }
    else
    {
        c->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        c->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        c->slider.setBounds (x - 36, y + 18, 72, 90);
        content.addAndMakeVisible (c->slider);
        c->sliderLink = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, c->slider);
        const bool fine = juce::approximatelyEqual (c->slider.getMaximum(), 1.0);
        c->slider.textFromValueFunction = [fine] (double v) { return fine ? juce::String (v, 2) : juce::String (juce::roundToInt (v)); };
        c->slider.updateText();
    }
}

AbissalBaixoEditor::AbissalBaixoEditor (AbissalBaixoProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);

    auto* backdrop = new Background();
    backdrop->setBounds (0, 0, baseW, baseH);
    content.addAndMakeVisible (backdrop);
    background.reset (backdrop);

    addControl ("input", "ENTRADA", 75, 112);    addControl ("gate", "GATE", 170, 112);
    addControl ("pedal", "PEDAL", 325, 112, true);
    addControl ("drive", "DRIVE", 440, 112);     addControl ("tight", "TIGHT", 535, 112);
    addControl ("fit", "ENCAIXE", 663, 112);
    addControl ("reverb", "REVERB", 787, 112);   addControl ("output", "SAIDA", 885, 112);

    addControl ("channel", "CANAL", 85, 270, true);
    const char* ids[]   = { "gain", "bass", "mid", "treble", "presence", "depth", "master" };
    const char* names[] = { "GANHO", "GRAVES", "MEDIOS", "AGUDOS", "PRESENCA", "DEPTH", "MASTER" };
    for (int i = 0; i < 7; ++i)
        addControl (ids[i], names[i], 215 + i * 108, 270);

    addControl ("mic", "MICROFONE", 75, 428);
    addControl ("eqlow", "100 Hz", 315, 428);    addControl ("eqmid", "750 Hz", 410, 428);
    addControl ("eqhigh", "5 kHz", 505, 428);
    addControl ("split", "DIVISAO", 635, 428);   addControl ("comp", "COMPRESSAO", 752, 428);
    addControl ("lowlevel", "VOLUME", 869, 428);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    presetBox.setBounds (700, 28, 230, 32);

    loadButton.onClick = [this]
    {
        // criado aqui fora: o MSVC erra o "this" quando isso fica na captura da lambda interna
        juce::Component::SafePointer<AbissalBaixoEditor> safe (this);
        chooser = std::make_unique<juce::FileChooser> ("Escolha um IR de caixa", juce::File(), "*.wav;*.aif;*.aiff");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  if (safe != nullptr && fc.getResult().existsAsFile())
                                  {
                                      safe->proc.loadIR (fc.getResult());
                                      safe->timerCallback();
                                  }
                              });
    };
    clearButton.onClick = [this] { proc.clearIR(); timerCallback(); };
    loadButton.setBounds (30, 564, 110, 28);
    clearButton.setBounds (148, 564, 110, 28);
    irLabel.setBounds (268, 564, 500, 28);

    for (auto* c : std::initializer_list<juce::Component*> { &presetBox, &loadButton, &clearButton, &irLabel })
        content.addAndMakeVisible (c);
    content.setSize (baseW, baseH);
    addAndMakeVisible (content);

    setResizable (true, true);
    setResizeLimits (baseW * 3 / 4, baseH * 3 / 4, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / baseH);
    setSize (baseW, baseH);
    timerCallback();
    startTimerHz (4);
}

AbissalBaixoEditor::~AbissalBaixoEditor() { setLookAndFeel (nullptr); }

void AbissalBaixoEditor::timerCallback()
{
    const auto name = proc.irName();
    irLabel.setText (name.isEmpty() ? juce::String ("Caixa 4x10 interna") : "IR: " + name, juce::dontSendNotification);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void AbissalBaixoEditor::paint (juce::Graphics& g) { g.fillAll (bg); }

void AbissalBaixoEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
}
