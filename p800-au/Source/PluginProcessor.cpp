#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::StringArray labelsOf(const ParamInfo& p) {
    juce::StringArray a; if (p.labels) a.addTokens(p.labels, "|", ""); return a;
}

juce::AudioProcessorValueTreeState::ParameterLayout P800Processor::createLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> ps;
    for (int i = 0; i < kNumParamInfo; ++i) {
        const auto& p = kParamInfo[i];
        int def = 0; for (int k = 0; k < kNumParams; ++k) if (kParamIds[k] == p.id) def = kFactory[kNumFactory - 1].v[k];
        const juce::String name = juce::String(p.id) + " " + p.group + " " + p.name;
        auto labels = labelsOf(p);
        if (labels.size() == p.max + 1)
            ps.push_back(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { "p" + juce::String(p.id), 1 }, name, labels, def));
        else
            ps.push_back(std::make_unique<juce::AudioParameterInt>(juce::ParameterID { "p" + juce::String(p.id), 1 }, name, 0, p.max, def));
    }
    ps.push_back(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { "volume", 1 }, "Volume", 0.0f, 1.0f, 0.8f));
    return { ps.begin(), ps.end() };
}

P800Processor::P800Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "P800", createLayout()) {
    for (int i = 0; i < kNumParamInfo; ++i) pp[kParamInfo[i].id] = apvts.getParameter("p" + juce::String(kParamInfo[i].id));
    setCurrentProgram(0);
}

void P800Processor::setValue(int id, int v) {
    if (auto* p = param(id)) p->setValueNotifyingHost(p->convertTo0to1((float) v));
}

void P800Processor::setCurrentProgram(int index) {
    if (index < 0 || index >= kNumFactory) return;
    currentProgram = index;
    for (int k = 0; k < kNumParams; ++k) setValue(kParamIds[k], kFactory[index].v[k]);
}

const juce::String P800Processor::getProgramName(int index) {
    return index >= 0 && index < kNumFactory ? juce::String(kFactory[index].name) : juce::String();
}

void P800Processor::prepareToPlay(double sampleRate, int) {
    engine.prepare(sampleRate);
    lastDouble = -1;
}

void P800Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    keyboardState.processNextMidiBuffer(midi, 0, buffer.getNumSamples(), true);
    for (int i = 0; i < kNumParamInfo; ++i) engine.P[kParamInfo[i].id] = value(kParamInfo[i].id);
    engine.volume = apvts.getRawParameterValue("volume")->load();
    if (lastDouble != engine.P[18]) { if (lastDouble >= 0) engine.doubleChanged(); lastDouble = engine.P[18]; }

    float* L = buffer.getWritePointer(0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : L;
    int pos = 0;
    const int n = buffer.getNumSamples();
    for (const auto meta : midi) {
        const int t = juce::jlimit(0, n, meta.samplePosition);
        if (t > pos) { engine.render(L + pos, R + pos, t - pos); pos = t; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isPitchWheel()) engine.setPitchBend((m.getPitchWheelValue() - 8192) / 8192.0);
        else if (m.isControllerOfType(1)) engine.setModWheel(m.getControllerValue() / 127.0);
        else if (m.isSustainPedalOn()) engine.setSustain(true);
        else if (m.isSustainPedalOff()) engine.setSustain(false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    if (pos < n) engine.render(L + pos, R + pos, n - pos);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear(ch, 0, n);
}

void P800Processor::getStateInformation(juce::MemoryBlock& dest) {
    auto state = apvts.copyState();
    state.setProperty("program", currentProgram.load(), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void P800Processor::setStateInformation(const void* data, int size) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(apvts.state.getType())) {
        auto vt = juce::ValueTree::fromXml(*xml);
        currentProgram = (int) vt.getProperty("program", 0);
        apvts.replaceState(vt);
    }
}

juce::AudioProcessorEditor* P800Processor::createEditor() { return new P800Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new P800Processor(); }
