#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "P800Engine.h"
#include "ParamInfo.h"
#include "Presets.h"

class P800Processor : public juce::AudioProcessor {
public:
    P800Processor();
    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "P-800"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return kNumFactory; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter* param(int id) { return id >= 0 && id < 100 ? pp[id] : nullptr; }
    int value(int id) { auto* p = param(id); return p ? (int) std::round(p->convertFrom0to1(p->getValue())) : 0; }
    void setValue(int id, int v);
    std::atomic<int> currentProgram { 0 };
    juce::MidiKeyboardState keyboardState;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    p800::Engine engine;
    juce::RangedAudioParameter* pp[100] = {};
    int lastDouble = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(P800Processor)
};
