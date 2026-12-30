#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    int failures = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        AbissalBaixoProcessor p;
        p.prepareToPlay (sr, 256);
        for (int preset = 0; preset < p.getNumPrograms(); ++preset)
        {
            p.setCurrentProgram (preset);
            p.prepareToPlay (sr, 256);
            juce::AudioBuffer<float> b (2, 512); // bloco maior que o anunciado
            juce::MidiBuffer midi;
            double phase = 0, sum = 0; float peak = 0, tail = 0; bool finite = true; long count = 0;
            for (int block = 0; block < 400; ++block)
            {
                const bool silent = block >= 200;
                for (int i = 0; i < b.getNumSamples(); ++i)
                {
                    const float s = silent ? 0.0f : 0.35f * (float) std::sin (phase);
                    phase += juce::MathConstants<double>::twoPi * 41.2 / sr;
                    b.setSample (0, i, s); b.setSample (1, i, s);
                }
                p.processBlock (b, midi);
                for (int i = 0; i < b.getNumSamples(); ++i)
                {
                    const float v = b.getSample (0, i);
                    finite = finite && std::isfinite (v);
                    peak = juce::jmax (peak, std::abs (v));
                    if (block > 50 && block < 200) { sum += (double) v * v; ++count; }
                    if (block > 390) tail = juce::jmax (tail, std::abs (v));
                }
            }
            const double rms = juce::Decibels::gainToDecibels (std::sqrt (sum / (double) count));
            std::printf ("sr=%.0f %-20s pico=%.2f rms=%.1f dB silencio=%.6f latencia=%d\n", sr,
                         p.getProgramName (preset).toRawUTF8(), peak, rms, tail, p.getLatencySamples());
            if (! finite || peak > 1.0f || tail > 0.01f || rms < -40) ++failures;
        }
    }
    AbissalBaixoProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    auto image = editor->createComponentSnapshot (editor->getLocalBounds());
    juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile ("interface.png");
    out.deleteFile();
    juce::FileOutputStream stream (out);
    juce::PNGImageFormat().writeImageToStream (image, stream);
    std::printf ("falhas=%d\n", failures);
    return failures;
}
