#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class P800Editor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit P800Editor(P800Processor&);
    ~P800Editor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void selectParam(int id);
    void digit(int d);
    void step(int dir);
    juce::String valueText(int id);
    const ParamInfo* info(int id) const;
    juce::Rectangle<int> cellBounds(int row, int col) const;

    P800Processor& proc;
    int par = 33;
    bool progMode = true;
    int pending = -1;
    juce::TextButton bProg { "PROG" }, bParam { "PARAM" }, bDown { juce::CharPointer_UTF8("\xe2\x96\xbc") }, bUp { juce::CharPointer_UTF8("\xe2\x96\xb2") };
    juce::TextButton keys[8];
    juce::Slider valueSlider, volSlider;
    juce::Label valueLbl, volLbl;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volAtt;
    juce::Rectangle<int> ledArea, tableArea;
    bool updatingSlider = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(P800Editor)
};
