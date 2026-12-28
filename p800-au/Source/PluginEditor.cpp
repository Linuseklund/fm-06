#include "PluginEditor.h"

namespace {
const juce::Colour cBg (0xff1f2022), cPanel (0xff26272a), cCell (0xff323438), cLine (0xff45474c),
                   cLeg (0xffebe8df), cDim (0xff9a9ca1), cLed (0xffff4130), cRed (0xffd8352b), cAmber (0xffe8a33a), cBlue (0xff3d7fd6);
const char* kRowNames[7] = { "DCO 1", "DCO 2", "Noise / VCF", "DEG 1  DCO1 amp", "DEG 2  DCO2 amp", "DEG 3  VCF", "MG / Bend / Chorus" };
}

P800Editor::P800Editor(P800Processor& p)
    : AudioProcessorEditor(&p), proc(p), keyboard(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard) {
    auto styleBtn = [](juce::TextButton& b, juce::Colour c) {
        b.setColour(juce::TextButton::buttonColourId, c);
        b.setColour(juce::TextButton::buttonOnColourId, c.brighter(0.2f));
        b.setColour(juce::TextButton::textColourOffId, cLeg);
        b.setColour(juce::TextButton::textColourOnId, cLeg);
    };
    for (auto* b : { &bProg, &bParam, &bDown, &bUp }) { styleBtn(*b, juce::Colour(0xff4a4c51)); addAndMakeVisible(*b); }
    bProg.onClick = [this] { progMode = true; pending = -1; };
    bParam.onClick = [this] { progMode = false; pending = -1; };
    bDown.onClick = [this] { step(-1); };
    bUp.onClick = [this] { step(1); };
    for (int i = 0; i < 8; ++i) {
        keys[i].setButtonText(juce::String(i + 1));
        styleBtn(keys[i], juce::Colour(0xff4a4c51));
        keys[i].onClick = [this, i] { digit(i + 1); };
        addAndMakeVisible(keys[i]);
    }
    valueSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    valueSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    valueSlider.setColour(juce::Slider::trackColourId, cLed.withAlpha(0.6f));
    valueSlider.setColour(juce::Slider::thumbColourId, cLeg);
    valueSlider.onValueChange = [this] { if (!updatingSlider) proc.setValue(par, (int) valueSlider.getValue()); };
    addAndMakeVisible(valueSlider);
    volSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volSlider.setColour(juce::Slider::thumbColourId, cLeg);
    volAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "volume", volSlider);
    addAndMakeVisible(volSlider);
    for (auto* l : { &valueLbl, &volLbl }) { l->setColour(juce::Label::textColourId, cDim); l->setFont(juce::FontOptions(13.0f)); addAndMakeVisible(*l); }
    valueLbl.setText("Value", juce::dontSendNotification);
    volLbl.setText("Volume", juce::dontSendNotification);
    // reverse-coloured keys like the original
    keyboard.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(0xff1a1a1a));
    keyboard.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour(0xffe8e5dc));
    keyboard.setColour(juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colours::black);
    keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, cLed.withAlpha(0.55f));
    keyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, cLed.withAlpha(0.2f));
    keyboard.setColour(juce::MidiKeyboardComponent::textLabelColourId, cDim);
    keyboard.setAvailableRange(36, 84);
    keyboard.setOctaveForMiddleC(4);
    addAndMakeVisible(keyboard);
    setSize(980, 640);
    selectParam(33);
    startTimerHz(24);
}

P800Editor::~P800Editor() { stopTimer(); }

const ParamInfo* P800Editor::info(int id) const {
    for (int i = 0; i < kNumParamInfo; ++i) if (kParamInfo[i].id == id) return &kParamInfo[i];
    return nullptr;
}

juce::String P800Editor::valueText(int id) {
    const auto* p = info(id); if (!p) return {};
    const int v = proc.value(id);
    if (p->labels) { juce::StringArray a; a.addTokens(p->labels, "|", ""); if (v < a.size()) return a[v]; }
    return juce::String(v);
}

void P800Editor::selectParam(int id) {
    if (!info(id)) return;
    par = id;
    updatingSlider = true;
    valueSlider.setRange(0, info(id)->max, 1);
    valueSlider.setValue(proc.value(id), juce::dontSendNotification);
    updatingSlider = false;
    repaint();
}

void P800Editor::digit(int d) {
    if (pending < 0) { pending = d; repaint(); return; }
    const int n = pending * 10 + d; pending = -1;
    if (progMode) { const int idx = (n / 10 - 1) * 8 + (n % 10 - 1); if (idx >= 0 && idx < kNumFactory) proc.setCurrentProgram(idx); selectParam(par); }
    else selectParam(n);
    repaint();
}

void P800Editor::step(int dir) {
    if (progMode) { proc.setCurrentProgram((proc.getCurrentProgram() + dir + kNumFactory) % kNumFactory); selectParam(par); }
    else { const int v = juce::jlimit(0, info(par)->max, proc.value(par) + dir); proc.setValue(par, v); }
    repaint();
}

juce::Rectangle<int> P800Editor::cellBounds(int row, int col) const {
    const int labelW = 132, gap = 4;
    const int cw = (tableArea.getWidth() - labelW - gap * 8) / 8;
    const int ch = (tableArea.getHeight() - 30 - gap * 6) / 7;
    return { tableArea.getX() + labelW + col * (cw + gap), tableArea.getY() + 30 + row * (ch + gap), cw, ch };
}

void P800Editor::mouseDown(const juce::MouseEvent& e) {
    for (int r = 0; r < 7; ++r) for (int c = 0; c < 8; ++c) {
        const int id = (r + 1) * 10 + c + 1;
        if (info(id) && cellBounds(r, c).contains(e.getPosition())) { progMode = false; pending = -1; selectParam(id); return; }
    }
}

void P800Editor::timerCallback() {
    if (!valueSlider.isMouseButtonDown()) {
        updatingSlider = true;
        valueSlider.setValue(proc.value(par), juce::dontSendNotification);
        updatingSlider = false;
    }
    bProg.setToggleState(progMode, juce::dontSendNotification);
    bParam.setToggleState(!progMode, juce::dontSendNotification);
    repaint(ledArea); repaint(tableArea);
}

void P800Editor::paint(juce::Graphics& g) {
    g.fillAll(cBg);
    auto b = getLocalBounds();
    // header
    auto head = b.removeFromTop(64);
    g.setColour(juce::Colour(0xff1c1d1f)); g.fillRect(head);
    g.setColour(cLeg); g.setFont(juce::FontOptions(40.0f, juce::Font::bold));
    g.drawText("P", head.withTrimmedLeft(20).withWidth(30), juce::Justification::centredLeft);
    g.setColour(cRed); g.drawText("-", head.withTrimmedLeft(46).withWidth(20), juce::Justification::centredLeft);
    g.setColour(cLeg); g.drawText("800", head.withTrimmedLeft(64).withWidth(90), juce::Justification::centredLeft);
    g.setColour(cDim); g.setFont(juce::FontOptions(13.0f));
    g.drawText("8-voice programmable polyphonic synthesizer  -  plugin by Linus Eklund, inspired by the Korg Poly-800",
               head.withTrimmedLeft(160).withTrimmedRight(16), juce::Justification::centredLeft);
    const int third = getWidth() / 3;
    g.setColour(cRed); g.fillRect(0, 64, third, 5);
    g.setColour(cAmber); g.fillRect(third, 64, third, 5);
    g.setColour(cBlue); g.fillRect(third * 2, 64, getWidth() - third * 2, 5);

    // panels
    g.setColour(cPanel);
    g.fillRoundedRectangle(ledArea.toFloat().expanded(12, 12).withHeight(ledArea.getHeight() + 230.0f), 10.0f);
    g.fillRoundedRectangle(tableArea.toFloat().expanded(12, 12), 10.0f);

    // LED display
    g.setColour(juce::Colour(0xff120403)); g.fillRoundedRectangle(ledArea.toFloat(), 6.0f);
    g.setColour(juce::Colours::black); g.drawRoundedRectangle(ledArea.toFloat(), 6.0f, 2.0f);
    auto led = ledArea.reduced(12, 8);
    auto digits = led.removeFromTop(56);
    const int prog = proc.getCurrentProgram();
    const juce::String progNum = juce::String((prog / 8 + 1) * 10 + prog % 8 + 1);
    const juce::String fields[3] = {
        progMode && pending >= 0 ? juce::String(pending) + "-" : progNum,
        !progMode && pending >= 0 ? juce::String(pending) + "-" : juce::String(par),
        juce::String(proc.value(par)).paddedLeft('0', 2) };
    const char* caps[3] = { "PROG", "PARAM", "VALUE" };
    for (int i = 0; i < 3; ++i) {
        auto f = digits.removeFromLeft(96);
        g.setColour(cLed); g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 44.0f, juce::Font::bold));
        g.drawText(fields[i], f.removeFromTop(44), juce::Justification::centred);
        g.setColour(juce::Colour(0xffa5524a)); g.setFont(juce::FontOptions(11.0f));
        g.drawText(caps[i], f, juce::Justification::centred);
    }
    g.setColour(juce::Colour(0xffffb3a8)); g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::plain));
    const auto* pi = info(par);
    g.drawText(progNum + " " + proc.getProgramName(prog), led.removeFromTop(22), juce::Justification::centredLeft);
    if (pi) g.drawText(juce::String(pi->group) + " " + pi->name + ": " + valueText(par), led.removeFromTop(22), juce::Justification::centredLeft);

    // parameter table
    g.setColour(cDim); g.setFont(juce::FontOptions(12.0f));
    g.drawText("Parameter table - click a cell to edit it", tableArea.withHeight(22), juce::Justification::centredLeft);
    for (int r = 0; r < 7; ++r) {
        auto lr = cellBounds(r, 0); lr.setX(tableArea.getX()); lr.setWidth(128);
        g.setColour(cDim); g.setFont(juce::FontOptions(12.0f));
        g.drawFittedText(kRowNames[r], lr, juce::Justification::centredLeft, 2);
        for (int c = 0; c < 8; ++c) {
            const int id = (r + 1) * 10 + c + 1;
            const auto* p = info(id); if (!p) continue;
            auto cb = cellBounds(r, c);
            const bool sel = id == par;
            g.setColour(sel ? juce::Colour(0xff4a1f1b) : cCell); g.fillRoundedRectangle(cb.toFloat(), 5.0f);
            g.setColour(sel ? cLed : juce::Colours::black); g.drawRoundedRectangle(cb.toFloat(), 5.0f, 1.0f);
            auto in = cb.reduced(5, 3);
            g.setColour(cDim); g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
            g.drawText(juce::String(id), in.removeFromTop(14), juce::Justification::topLeft);
            g.setColour(juce::Colour(0xffffb3a8));
            g.drawText(valueText(id), in.removeFromBottom(14), juce::Justification::bottomLeft);
            g.setColour(cLeg); g.setFont(juce::FontOptions(12.0f));
            g.drawFittedText(p->name, in, juce::Justification::centredLeft, 2);
        }
    }
}

void P800Editor::resized() {
    auto b = getLocalBounds().withTrimmedTop(69);
    keyboard.setBounds(b.removeFromBottom(120).reduced(12, 8));
    keyboard.setKeyWidth((float) keyboard.getWidth() / 29.0f);
    auto body = b.reduced(24, 20);
    auto left = body.removeFromLeft(330);
    body.removeFromLeft(36);
    tableArea = body;
    ledArea = left.removeFromTop(112);
    left.removeFromTop(12);
    auto row = left.removeFromTop(40);
    const int w = (row.getWidth() - 18) / 4;
    for (auto* btn : { &bProg, &bParam, &bDown, &bUp }) { btn->setBounds(row.removeFromLeft(w)); row.removeFromLeft(6); }
    left.removeFromTop(10);
    for (int line = 0; line < 2; ++line) {
        auto r = left.removeFromTop(40);
        for (int i = 0; i < 4; ++i) { keys[line * 4 + i].setBounds(r.removeFromLeft(w)); r.removeFromLeft(6); }
        left.removeFromTop(6);
    }
    left.removeFromTop(6);
    auto vr = left.removeFromTop(30); valueLbl.setBounds(vr.removeFromLeft(56)); valueSlider.setBounds(vr);
    auto vo = left.removeFromTop(30); volLbl.setBounds(vo.removeFromLeft(56)); volSlider.setBounds(vo);
}
