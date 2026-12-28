#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "dsp/Chain.h"
#include "Presets.h"

class ModeTrackProcessor : public juce::AudioProcessor {
public:
    ModeTrackProcessor();
    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ModeTrack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }

    float value(int id) const { return raw[id]->load(); }
    void setValue(int id, float v);
    void applyPreset(int index);
    bool savePreset(const juce::File&);
    bool loadPreset(const juce::File&);
    static juce::File presetFolder();
    void toggleAB();
    void copyState()  { clipboard = apvts.copyState(); }
    void pasteState() { if (clipboard.isValid()) { undo.beginNewTransaction(); apvts.replaceState(clipboard.createCopy()); } }

    juce::UndoManager undo;
    juce::AudioProcessorValueTreeState apvts;
    mt::Chain chain;
    juce::AudioProcessLoadMeasurer load;
    juce::String presetName { "TOP VOCAL - MODERN" };
    int slot = 0;
    static constexpr int scopeSize = 4096;
    std::atomic<float> scope[scopeSize] {};   // entrada mono, para las gráficas
    std::atomic<int> scopePos { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::atomic<float>* raw[mt::numParams] {};
    juce::ValueTree slots[2], clipboard;
    juce::AudioBuffer<float> monoScratch;
};
