#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout ModeTrackProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& i : mt::paramInfo) {
        const juce::ParameterID id { i.id, 1 };
        if (i.kind == mt::Kind::Toggle)
            l.add(std::make_unique<juce::AudioParameterBool>(id, i.name, i.def > 0.5f));
        else if (i.kind == mt::Kind::Choice)
            l.add(std::make_unique<juce::AudioParameterChoice>(id, i.name, juce::StringArray::fromTokens(i.choices, "|", ""), (int) i.def));
        else {
            juce::NormalisableRange<float> range(i.min, i.max, 0.01f);
            if (i.centre != 0) range.setSkewForCentre(i.centre);
            l.add(std::make_unique<juce::AudioParameterFloat>(id, i.name, range, i.def));
        }
    }
    return l;
}

ModeTrackProcessor::ModeTrackProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undo, "ModeTrack", layout())
{
    for (int i = 0; i < mt::numParams; ++i) raw[i] = apvts.getRawParameterValue(mt::paramInfo[i].id);
    slots[0] = apvts.copyState(); slots[1] = apvts.copyState();
}

void ModeTrackProcessor::prepareToPlay(double sampleRate, int blockSize) {
    chain.prepare(sampleRate);
    load.reset(sampleRate, blockSize);
    monoScratch.setSize(1, juce::jmax(1, blockSize));
    setLatencySamples(chain.latency());
}

bool ModeTrackProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() && (in == out || in == juce::AudioChannelSet::mono());
}

void ModeTrackProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0 || buffer.getNumChannels() < 2) return;
    juce::AudioProcessLoadMeasurer::ScopedTimer timer(load, n);
    if (getTotalNumInputChannels() == 1) buffer.copyFrom(1, 0, buffer, 0, 0, n);

    float params[mt::numParams];
    for (int i = 0; i < mt::numParams; ++i) params[i] = raw[i]->load();
    double bpm = 120.0;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto t = pos->getBpm()) bpm = *t;

    int w = scopePos.load(std::memory_order_relaxed);
    for (int i = 0; i < n; ++i) {
        scope[w].store(0.5f * (buffer.getSample(0, i) + buffer.getSample(1, i)), std::memory_order_relaxed);
        w = (w + 1) % scopeSize;
    }
    scopePos = w;
    chain.process(buffer.getWritePointer(0), buffer.getWritePointer(1), n, params, bpm);
}

void ModeTrackProcessor::setValue(int id, float v) {
    auto* p = apvts.getParameter(mt::paramInfo[id].id);
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(v));
    p->endChangeGesture();
}

void ModeTrackProcessor::applyPreset(int index) {
    const auto& preset = mt::factoryPresets()[(size_t) index];
    float v[mt::numParams];
    for (int i = 0; i < mt::numParams; ++i) v[i] = mt::paramInfo[i].def;
    for (auto& [id, x] : preset.values) v[id] = x;
    undo.beginNewTransaction("Preset");
    for (int i = 0; i < mt::numParams; ++i)
        if (i != mt::p_bypass && i != mt::p_tuneKey && i != mt::p_tuneScale && i != mt::p_outGain)
            setValue(i, v[i]);
    presetName = preset.name;
}

juce::File ModeTrackProcessor::presetFolder() {
    auto f = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("ModeTrack/Presets");
    f.createDirectory();
    return f;
}

bool ModeTrackProcessor::savePreset(const juce::File& file) {
    presetName = file.getFileNameWithoutExtension();
    auto xml = apvts.copyState().createXml();
    return xml != nullptr && xml->writeTo(file);
}

bool ModeTrackProcessor::loadPreset(const juce::File& file) {
    auto xml = juce::parseXML(file);
    if (xml == nullptr || ! xml->hasTagName(apvts.state.getType())) return false;
    undo.beginNewTransaction("Cargar preset");
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    presetName = file.getFileNameWithoutExtension();
    return true;
}

void ModeTrackProcessor::toggleAB() {
    slots[slot] = apvts.copyState();
    slot = 1 - slot;
    apvts.replaceState(slots[slot].createCopy());
    undo.clearUndoHistory();
}

void ModeTrackProcessor::getStateInformation(juce::MemoryBlock& data) {
    auto state = apvts.copyState();
    state.setProperty("presetName", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, data);
}

void ModeTrackProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType())) {
            auto state = juce::ValueTree::fromXml(*xml);
            presetName = state.getProperty("presetName", presetName).toString();
            apvts.replaceState(state);
            undo.clearUndoHistory();
        }
}

juce::AudioProcessorEditor* ModeTrackProcessor::createEditor() { return new ModeTrackEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ModeTrackProcessor(); }
