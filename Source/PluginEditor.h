#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

struct ModeLook : juce::LookAndFeel_V4 {
    ModeLook();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
};

// Todo se dibuja en las coordenadas de la imagen de referencia y se escala en bloque.
class Panel : public juce::Component, private juce::Timer {
public:
    explicit Panel(ModeTrackProcessor&);
    ~Panel() override;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
private:
    struct Knob { std::unique_ptr<juce::Slider> s; int id; juce::Point<int> c; };
    void timerCallback() override;
    void knob(int id, int cx, int cy, int size, juce::uint32 colour);
    juce::TextButton& button(const juce::String&, juce::Rectangle<int>, std::function<void()>);
    void toggle(int id, const juce::String&, juce::Rectangle<int>, juce::uint32, bool power = false);
    void combo(int id, juce::Rectangle<int>);
    void refreshPresets();
    void paintGraphs(juce::Graphics&);
    juce::String valueText(int id) const;
    juce::Point<float> eqPoint(int band) const;

    ModeTrackProcessor& proc;
    ModeLook look;
    std::vector<Knob> knobs;
    juce::OwnedArray<juce::Button> buttons;
    juce::OwnedArray<juce::ComboBox> combos;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonLinks;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboLinks;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderLinks;
    juce::OwnedArray<juce::TextButton> presetButtons;
    juce::TextButton* abButton = nullptr;
    juce::TextEditor search;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String category;
    int page = 0, dragBand = -1, currentPreset = 0;
    juce::dsp::FFT fft { 11 };
    std::vector<float> spectrum = std::vector<float>(4096, 0.0f);
};

class ModeTrackEditor : public juce::AudioProcessorEditor {
public:
    explicit ModeTrackEditor(ModeTrackProcessor&);
    void resized() override;
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xfff1edee)); }
private:
    Panel panel;
};
