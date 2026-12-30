#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr int numValues = 23;
struct Preset { const char* name; std::array<float, numValues> v; };

// Mesma ordem de v[] em todos os presets
const char* presetIds[numValues] = { "input", "gate", "pedal", "drive", "tight", "channel", "gain", "bass",
    "mid", "treble", "presence", "depth", "master", "mic", "eqlow", "eqmid", "eqhigh", "reverb", "output",
    "fit", "split", "comp", "lowlevel" };

//                        in  gate ped drv  tight ch gain  gr  md  ag  pr  dp  mst   mic  100 750 5k  rev   out fit  div  comp  vol
// Mesmos nomes e ordem do Abissal de guitarra, com os mesmos valores nos controles em comum
//                        in  gate ped drv  tight ch gain  gr  md  ag  pr  dp  mst   mic  100 750 5k  rev   out fit  div  comp  vol
const Preset presets[] = {
    { "Cripta 1990",    { 0, -52, 1, 0.25f, 0.35f, 1, 0.60f,  2,  0,  1,  2,  3, 0.45f, 0.45f, 0,  0,  0, 0.04f, 0, 0.60f, 200, 0.55f,  0 } },
    { "Motosserra",     { 0, -48, 2, 0.90f, 0.10f, 0, 0.35f,  3,  2,  0,  1,  3, 0.35f, 0.50f, 0,  0,  0, 0.03f, 2, 0.60f, 180, 0.60f,  0 } },
    { "Lamina Moderna", { 0, -46, 1, 0.15f, 0.70f, 2, 0.50f,  1, -1,  2,  3,  2, 0.30f, 0.65f, 0,  0,  0, 0.00f, 6, 0.75f, 180, 0.65f,  0 } },
    { "Vazio Cosmico",  { 0, -58, 1, 0.40f, 0.30f, 1, 0.55f,  2,  1,  0,  1,  4, 0.50f, 0.30f, 0,  0,  0, 0.20f, -2, 0.45f, 180, 0.55f,  0 } },
    { "DI Firme",       { 0, -65, 0, 0.00f, 0.20f, 0, 0.10f,  0,  0,  0,  0,  0, 0.45f, 0.70f, 0,  0,  0, 0.00f, 3, 0.20f, 200, 0.50f,  0 } },
};
constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));
}

juce::AudioProcessorValueTreeState::ParameterLayout AbissalBaixoProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto indexOf = [] (const char* id) { size_t i = 0; while (juce::String (presetIds[i]) != id) ++i; return i; };
    auto add = [&] (const char* id, float lo, float hi, float step)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, juce::String (id), juce::NormalisableRange<float> (lo, hi, step),
            presets[0].v[indexOf (id)]));
    };
    auto choice = [&] (const char* id, juce::StringArray items)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { id, 1 }, juce::String (id), items, (int) presets[0].v[indexOf (id)]));
    };
    add ("input", -18, 24, 1);      add ("gate", -80, -20, 1);
    choice ("pedal", { "Desligado", "Boost", "Serra" });
    add ("drive", 0, 1, 0.01f);     add ("tight", 0, 1, 0.01f);
    choice ("channel", { "Crunch", "Morte", "Abismo" });
    add ("gain", 0, 1, 0.01f);      add ("bass", -12, 12, 1);
    add ("mid", -12, 12, 1);        add ("treble", -12, 12, 1);
    add ("presence", -12, 12, 1);   add ("depth", -12, 12, 1);
    add ("master", 0, 1, 0.01f);    add ("mic", 0, 1, 0.01f);
    add ("eqlow", -12, 12, 1);      add ("eqmid", -12, 12, 1);
    add ("eqhigh", -12, 12, 1);       add ("reverb", 0, 1, 0.01f);
    add ("output", -36, 12, 1);     add ("fit", 0, 1, 0.01f);
    add ("split", 80, 500, 1);      add ("comp", 0, 1, 0.01f);
    add ("lowlevel", -18, 12, 1);
    return layout;
}

AbissalBaixoProcessor::AbissalBaixoProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool AbissalBaixoProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono1 = juce::AudioChannelSet::mono(), st = juce::AudioChannelSet::stereo();
    return (out == mono1 || out == st) && (in == mono1 || in == st);
}

void AbissalBaixoProcessor::prepareToPlay (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    maxBlockSize = juce::jmax (1, maxBlock);
    const juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlockSize, 1 };

    // FIR de fase linear + latência inteira: o grave limpo fica alinhado com o grind
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        1, 3, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampler->initProcessing ((size_t) maxBlockSize);
    const int latency = juce::roundToInt (oversampler->getLatencyInSamples());
    setLatencySamples (latency);

    lowDelay.prepare (spec);
    lowDelay.setDelay ((float) latency);
    crossover.prepare (spec);
    convolution.prepare (spec);

    mono.setSize (1, maxBlockSize);
    highBuf.setSize (1, maxBlockSize);
    rightBuf.setSize (1, maxBlockSize);
    lowBuf.setSize (1, maxBlockSize);

    for (auto* s : { &inGain, &outGain, &lowGain, &driveGain })
        s->reset (sr, 0.02);

    reverb.setSampleRate (sr);
    reverb.reset();
    updateFilters();
    for (auto* f : { &lowCut, &preHp, &preHump, &dcBlock, &cabHp, &cabBody, &cabScoop, &cabBite, &cabLp1, &cabLp2,
                     &toneMid, &toneTreble, &tonePresence, &sawLow, &sawMid, &fitMud, &fitGrind, &fitFizz })
        f->reset();
    for (auto* pair : { &toneBass, &toneDepth, &eqLow, &eqMid, &eqHigh })
        for (auto& f : *pair) f.reset();

    inGain.setCurrentAndTargetValue (inGain.getTargetValue());
    outGain.setCurrentAndTargetValue (outGain.getTargetValue());
    lowGain.setCurrentAndTargetValue (lowGain.getTargetValue());
    driveGain.setCurrentAndTargetValue (driveGain.getTargetValue());
    gateEnv = compEnv = 0.0f;
    gateGain = 1.0f;
}

void AbissalBaixoProcessor::updateFilters()
{
    using C = juce::dsp::IIR::ArrayCoefficients<float>;
    const auto db = [] (float d) { return juce::Decibels::decibelsToGain (d); };
    const auto safe = [this] (float f) { return juce::jmin (f, (float) sr * 0.45f); };
    const float fit = p ("fit"), mic = p ("mic"), tight = p ("tight");
    const bool boost = (int) p ("pedal") == 1;

    *lowCut.coefficients  = C::makeHighPass (sr, 28.0f, 0.707f);
    *preHp.coefficients   = C::makeFirstOrderHighPass (sr, 100.0f + 500.0f * tight);
    *preHump.coefficients = C::makePeakFilter (sr, 900.0f, 0.7f, db (boost ? 6.0f : 0.0f));
    *dcBlock.coefficients = C::makeFirstOrderHighPass (sr, 25.0f);

    const float lp = safe (3200.0f + 4000.0f * mic);
    *cabHp.coefficients    = C::makeHighPass (sr, 90.0f, 0.707f);
    *cabBody.coefficients  = C::makePeakFilter (sr, 160.0f, 0.9f, db (2.0f));
    *cabScoop.coefficients = C::makePeakFilter (sr, 550.0f, 0.8f, db (-3.0f));
    *cabBite.coefficients  = C::makePeakFilter (sr, safe (2200.0f), 1.0f, db (1.0f + 5.0f * mic));
    *cabLp1.coefficients   = C::makeLowPass (sr, lp, 0.54f);
    *cabLp2.coefficients   = C::makeLowPass (sr, lp, 1.31f);

    // Cabecote
    *toneMid.coefficients      = C::makePeakFilter (sr, 700.0f, 0.8f, db (p ("mid")));
    *toneTreble.coefficients   = C::makeHighShelf (sr, safe (2200.0f), 0.707f, db (p ("treble")));
    *tonePresence.coefficients = C::makePeakFilter (sr, safe (3200.0f), 0.8f, db (p ("presence")));
    *toneBass[0].coefficients = C::makeLowShelf (sr, 140.0f, 0.707f, db (p ("bass")));
    toneBass[1].coefficients = toneBass[0].coefficients;
    *toneDepth[0].coefficients = C::makePeakFilter (sr, 65.0f, 1.0f, db (p ("depth")));
    toneDepth[1].coefficients = toneDepth[0].coefficients;

    // Encaixe: tira a lama onde a guitarra pesa, realca o rosnado, limpa o chiado
    *fitMud.coefficients   = C::makePeakFilter (sr, 320.0f, 1.1f, db (-7.0f * fit));
    *fitGrind.coefficients = C::makePeakFilter (sr, 1100.0f, 1.0f, db (4.0f * fit));
    *fitFizz.coefficients  = C::makePeakFilter (sr, safe (3800.0f), 1.2f, db (-5.0f * fit));

    *eqLow[0].coefficients = C::makeLowShelf (sr, 100.0f, 0.7f, db (p ("eqlow")));
    eqLow[1].coefficients = eqLow[0].coefficients;
    *eqMid[0].coefficients = C::makePeakFilter (sr, 750.0f, 0.9f, db (p ("eqmid")));
    eqMid[1].coefficients = eqMid[0].coefficients;
    *eqHigh[0].coefficients = C::makeHighShelf (sr, safe (5000.0f), 0.7f, db (p ("eqhigh")));
    eqHigh[1].coefficients = eqHigh[0].coefficients;

    // Pedal Serra: corpo em 110 Hz e rosnado de motosserra em 950 Hz
    const bool saw = (int) p ("pedal") == 2;
    *sawLow.coefficients = C::makePeakFilter (sr, 110.0f, 0.9f, db (saw ? 4.0f : 0.0f));
    *sawMid.coefficients = C::makePeakFilter (sr, 950.0f, 1.1f, db (saw ? 9.0f : 0.0f));

    juce::Reverb::Parameters rv;
    rv.roomSize = 0.82f; rv.damping = 0.55f; rv.width = 1.0f;
    rv.dryLevel = 0.5f;  rv.wetLevel = 0.25f * p ("reverb");
    reverb.setParameters (rv);

    const float gain = p ("gain");
    const int channel = (int) p ("channel");
    const float range = channel == 0 ? 24.0f : (channel == 1 ? 34.0f : 42.0f);

    crossover.setCutoffFrequency (p ("split"));
    inGain.setTargetValue (db (p ("input")));
    outGain.setTargetValue (db (p ("output") + 30.0f * (p ("master") - 0.45f)));
    lowGain.setTargetValue (db (p ("lowlevel")));
    driveGain.setTargetValue (db (gain * range));
}

void AbissalBaixoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (total == 0 || oversampler == nullptr) return;

    updateFilters();

    // Baixo é mono: usa o canal 1 da entrada e devolve igual nos dois lados
    for (int start = 0; start < total; start += maxBlockSize)
    {
        const int n = juce::jmin (maxBlockSize, total - start);
        mono.copyFrom (0, 0, buffer, 0, start, n);
        processChunk (mono.getWritePointer (0), n);
        for (int ch = 0; ch < getTotalNumOutputChannels(); ++ch)
            buffer.copyFrom (ch, start, ch == 0 ? mono : rightBuf, 0, 0, n);
    }
}

void AbissalBaixoProcessor::processChunk (float* data, int n)
{
    auto* low = lowBuf.getWritePointer (0);
    auto* high = highBuf.getWritePointer (0);

    const auto coef = [this] (float ms) { return std::exp (-1.0f / (0.001f * ms * (float) sr)); };
    const float envRel = coef (40.0f), gateOpen = coef (1.0f), gateClose = coef (60.0f);
    const float compAtt = coef (12.0f), compRel = coef (120.0f);
    const float threshold = juce::Decibels::decibelsToGain (p ("gate"));
    const float comp = p ("comp");
    const float compThresh = -12.0f - 18.0f * comp, ratio = 1.0f + 7.0f * comp;
    const float makeup = -compThresh * (1.0f - 1.0f / ratio) * 0.5f;

    for (int i = 0; i < n; ++i)
    {
        float x = lowCut.processSample (data[i] * inGain.getNextValue());

        // Gate com histerese (fecha 6 dB abaixo do ponto de abertura)
        gateEnv = juce::jmax (std::abs (x), gateEnv * envRel);
        const bool open = gateEnv > threshold * (gateGain > 0.5f ? 0.5f : 1.0f);
        const float target = open ? 1.0f : 0.0f;
        const float g = open ? gateOpen : gateClose;
        gateGain = target + (gateGain - target) * g;
        x *= gateGain;

        float lo, hi;
        crossover.processSample (0, x, lo, hi);

        // Compressor só no grave
        const float level = std::abs (lo);
        const float c = level > compEnv ? compAtt : compRel;
        compEnv = level + (compEnv - level) * c;
        const float over = juce::Decibels::gainToDecibels (compEnv, -100.0f) - compThresh;
        const float reduction = over > 0.0f ? over * (1.0f / ratio - 1.0f) : 0.0f;

        lowDelay.pushSample (0, lo * juce::Decibels::decibelsToGain (reduction + makeup));
        low[i] = lowDelay.popSample (0) * lowGain.getNextValue();

        high[i] = preHump.processSample (preHp.processSample (hi));
    }

    // Distorção em 8x para não gerar aliasing
    float* channels[] = { high };
    juce::dsp::AudioBlock<float> block (channels, 1, (size_t) n);
    auto up = oversampler->processSamplesUp (block);
    auto* u = up.getChannelPointer (0);
    const float startDrive = driveGain.getCurrentValue();
    const float endDrive = driveGain.skip (n);
    const float drive = p ("drive");
    const int pedal = (int) p ("pedal"), channel = (int) p ("channel");
    const float pedalGain = juce::Decibels::decibelsToGain ((pedal == 2 ? 40.0f : 18.0f) * drive);
    const int upN = (int) up.getNumSamples();
    const auto soft = [] (float v) { v = juce::jlimit (-1.0f, 1.0f, v); return 1.5f * v - 0.5f * v * v * v; };

    for (int i = 0; i < upN; ++i)
    {
        const float d = startDrive + (endDrive - startDrive) * (float) i / (float) upN;
        float v = u[i];

        if (pedal == 1)      v = std::tanh (v * pedalGain);
        else if (pedal == 2) v = juce::jlimit (-0.7f, 0.9f, v * pedalGain);

        if (channel == 0)        v = std::tanh (v * d);
        else                     v = std::tanh (v * d * 2.0f + 0.25f) - std::tanh (0.25f); // valvula assimetrica
        if (channel == 2)        v = soft (v * 2.5f);                                      // segundo estagio

        u[i] = v * (channel == 0 ? (d < 2.0f ? 0.5f : 0.35f) : 0.3f);
    }
    oversampler->processSamplesDown (block);

    for (int i = 0; i < n; ++i)
        high[i] = dcBlock.processSample (high[i]);

    if (hasIR.load())
    {
        juce::dsp::ProcessContextReplacing<float> context (block);
        convolution.process (context);
    }
    else
    {
        for (int i = 0; i < n; ++i)
            high[i] = cabLp2.processSample (cabLp1.processSample (cabBite.processSample (
                      cabScoop.processSample (cabBody.processSample (cabHp.processSample (high[i]))))));
    }

    for (int i = 0; i < n; ++i)
    {
        float v = tonePresence.processSample (toneTreble.processSample (toneMid.processSample (high[i])));
        v = sawMid.processSample (sawLow.processSample (v));
        high[i] = fitFizz.processSample (fitGrind.processSample (fitMud.processSample (v)));
    }
    // reverb so no grind; o grave fica seco e no centro
    auto* right = rightBuf.getWritePointer (0);
    juce::FloatVectorOperations::copy (right, high, n);
    reverb.processStereo (high, right, n);

    for (int i = 0; i < n; ++i)
    {
        const float gain = outGain.getNextValue();
        for (int ch = 0; ch < 2; ++ch)
        {
            float y = low[i] + (ch == 0 ? high[i] : right[i]);
            y = toneDepth[(size_t) ch].processSample (toneBass[(size_t) ch].processSample (y));
            y = eqHigh[(size_t) ch].processSample (eqMid[(size_t) ch].processSample (eqLow[(size_t) ch].processSample (y)));
            y *= gain;

            // Protecao: transparente ate -3 dBFS, depois arredonda
            const float a = std::abs (y);
            if (a > 0.707f)
                y = std::copysign (0.707f + 0.29f * std::tanh ((a - 0.707f) / 0.29f), y);
            (ch == 0 ? data : right)[i] = y * 0.5f; // mesmo -6 dB final da guitarra
        }
    }
}

int AbissalBaixoProcessor::getNumPrograms() { return numPresets; }
const juce::String AbissalBaixoProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, numPresets) ? juce::String (presets[i].name) : juce::String();
}

void AbissalBaixoProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, numPresets)) return;
    program = i;
    for (size_t k = 0; k < (size_t) numValues; ++k)
        if (auto* param = apvts.getParameter (presetIds[k]))
            param->setValueNotifyingHost (param->convertTo0to1 (presets[i].v[k]));
}

void AbissalBaixoProcessor::loadIR (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr) return;

    convolution.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::no,
                                     juce::dsp::Convolution::Trim::yes,
                                     (size_t) (reader->sampleRate * 0.5),
                                     juce::dsp::Convolution::Normalise::yes);
    apvts.state.setProperty ("ir", file.getFullPathName(), nullptr);
    hasIR = true;
}

void AbissalBaixoProcessor::clearIR()
{
    hasIR = false;
    apvts.state.removeProperty ("ir", nullptr);
}

juce::String AbissalBaixoProcessor::irName() const
{
    const auto path = apvts.state.getProperty ("ir").toString();
    return path.isEmpty() ? juce::String() : juce::File (path).getFileNameWithoutExtension();
}

void AbissalBaixoProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", program, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void AbissalBaixoProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    program = juce::jlimit (0, numPresets - 1, (int) apvts.state.getProperty ("program", 0));
    const juce::File ir (apvts.state.getProperty ("ir").toString());
    hasIR = false;
    if (ir.existsAsFile()) loadIR (ir);
}

juce::AudioProcessorEditor* AbissalBaixoProcessor::createEditor() { return new AbissalBaixoEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AbissalBaixoProcessor(); }
