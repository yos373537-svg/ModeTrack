#include "PluginEditor.h"
using namespace juce;
using namespace mt;

namespace {
constexpr int W = 1623, H = 888, OX = 24, OY = 28;   // recorte de la imagen de referencia
const uint32 teal = 0xff17808c, purple = 0xff6a4fc4, blue = 0xff1f6fc0, wine = 0xffa12d6b, ink = 0xff2b2933, graph = 0xff1c2433;
Font font(float h, bool bold = false) { return Font(FontOptions(h, bold ? Font::bold : Font::plain)); }
void text(Graphics& g, const String& t, int x, int y, int w, int h, float size, uint32 c = ink, bool bold = false,
          Justification j = Justification::centred) {
    g.setColour(Colour(c)); g.setFont(font(size, bold)); g.drawText(t, x, y, w, h, j, false);
}
const int eqGain[] = { p_eqLow, p_eqLowMid, p_eqHighMid, p_eqHigh, p_eqAir };
const int eqFreq[] = { p_eqLowF, p_eqLowMidF, p_eqHighMidF, p_eqHighF, p_eqAirF };
const Rectangle<float> eqArea(936, 183, 322, 124);
float freqToX(float f) { return eqArea.getX() + eqArea.getWidth() * std::log(f / 20.0f) / std::log(1000.0f); }
}

ModeLook::ModeLook() {
    setColour(TextButton::textColourOffId, Colour(ink));
    setColour(TextButton::textColourOnId, Colour(purple));
    setColour(ComboBox::backgroundColourId, Colour(0xfff5f2f3));
    setColour(ComboBox::outlineColourId, Colour(0xffd5cfd8));
    setColour(ComboBox::textColourId, Colour(ink));
    setColour(ComboBox::arrowColourId, Colour(ink));
    setColour(PopupMenu::backgroundColourId, Colour(0xfff7f4f6));
    setColour(PopupMenu::textColourId, Colour(ink));
    setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xffe4dcf7));
    setColour(PopupMenu::highlightedTextColourId, Colour(ink));
}

void ModeLook::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) {
    const auto b = Rectangle<int>(x, y, w, h).toFloat().reduced(3);
    const auto c = b.getCentre(); const float r = jmin(b.getWidth(), b.getHeight()) / 2, a = a0 + pos * (a1 - a0);
    DropShadow(Colour(0x40000000), 9, { 0, 4 }).drawForRectangle(g, b.reduced(r * 0.3f).toNearestInt());
    g.setGradientFill(ColourGradient(Colours::white, c.x, b.getY(), Colour(0xffd4d0d6), c.x, b.getBottom(), false));
    g.fillEllipse(b.reduced(3));
    Path track, arc;
    track.addCentredArc(c.x, c.y, r, r, 0, a0, a1, true);
    arc.addCentredArc(c.x, c.y, r, r, 0, a0, a, true);
    g.setColour(Colour(0xffcfcad2)); g.strokePath(track, PathStrokeType(3.0f));
    g.setColour(s.findColour(Slider::rotarySliderFillColourId)); g.strokePath(arc, PathStrokeType(3.5f));
    g.setColour(Colour(0xff77727e));
    g.drawLine(Line<float>(c.getPointOnCircumference(r * 0.35f, a), c.getPointOnCircumference(r * 0.75f, a)), 2.0f);
}

void ModeLook::drawLinearSlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider&) {
    const float cy = y + h / 2.0f;
    g.setColour(Colour(0xffbdb8c1)); g.fillRoundedRectangle((float) x, cy - 3, (float) w, 6, 3);
    g.setColour(Colours::white); g.fillRoundedRectangle(pos - 6, cy - 10, 12, 20, 4);
    g.setColour(Colour(0xff99949f)); g.drawRoundedRectangle(pos - 6, cy - 10, 12, 20, 4, 1);
}

void ModeLook::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool) {
    const auto r = b.getLocalBounds().toFloat().reduced(0.5f);
    if (b.getName() == "power") {
        const auto col = b.findColour(TextButton::textColourOnId).withAlpha(b.getToggleState() ? 1.0f : 0.3f);
        const auto c = r.getCentre(); const float rad = r.getWidth() * 0.33f;
        Path p; p.addCentredArc(c.x, c.y, rad, rad, 0, 0.6f, MathConstants<float>::twoPi - 0.6f, true);
        p.startNewSubPath(c.x, c.y - rad - 2); p.lineTo(c.x, c.y - 2);
        g.setColour(col); g.strokePath(p, PathStrokeType(2.4f, PathStrokeType::curved, PathStrokeType::rounded));
        return;
    }
    if (b.getName() == "flat") { if (over) { g.setColour(Colour(0x14000000)); g.fillRoundedRectangle(r, 5); } return; }
    g.setColour(Colour(b.getToggleState() ? 0xffe0d7f6 : over ? 0xffffffff : 0xfff5f2f3)); g.fillRoundedRectangle(r, 5);
    g.setColour(Colour(b.getToggleState() ? 0xffa996e0 : 0xffd5cfd8)); g.drawRoundedRectangle(r, 5, 1);
}

void ModeLook::drawButtonText(Graphics& g, TextButton& b, bool, bool) {
    if (b.getName() == "power") return;
    g.setColour(b.findColour(b.getToggleState() ? TextButton::textColourOnId : TextButton::textColourOffId));
    g.setFont(font(13.0f, b.getToggleState()));
    g.drawFittedText(b.getButtonText(), b.getLocalBounds().reduced(3), Justification::centred, 1);
}

void Panel::knob(int id, int cx, int cy, int size, uint32 colour) {
    auto s = std::make_unique<Slider>(Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox);
    s->setColour(Slider::rotarySliderFillColourId, Colour(colour));
    s->setBounds(cx - OX - size / 2, cy - OY - size / 2, size, size);
    addAndMakeVisible(*s);
    sliderLinks.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, paramInfo[id].id, *s));
    s->setDoubleClickReturnValue(true, paramInfo[id].def);
    s->onValueChange = [this] { repaint(); };
    knobs.push_back({ std::move(s), id, { cx, cy } });
}

TextButton& Panel::button(const String& label, Rectangle<int> r, std::function<void()> fn) {
    auto* b = new TextButton(label);
    buttons.add(b); b->setBounds(r.translated(-OX, -OY)); b->onClick = std::move(fn);
    addAndMakeVisible(b); return *b;
}

void Panel::toggle(int id, const String& label, Rectangle<int> r, uint32 colour, bool power) {
    auto& b = button(label, r, nullptr);
    if (power) b.setName("power");
    b.setColour(TextButton::textColourOnId, Colour(colour));
    b.setClickingTogglesState(true);
    buttonLinks.push_back(std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, paramInfo[id].id, b));
}

void Panel::combo(int id, Rectangle<int> r) {
    auto* c = combos.add(new ComboBox());
    c->addItemList(StringArray::fromTokens(paramInfo[id].choices, "|", ""), 1);
    c->setBounds(r.translated(-OX, -OY)); c->setJustificationType(Justification::centred); addAndMakeVisible(c);
    comboLinks.push_back(std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, paramInfo[id].id, *c));
}

Panel::Panel(ModeTrackProcessor& p) : proc(p) {
    setLookAndFeel(&look);
    setSize(W, H);

    // MSVC no resuelve bien "this" en capturas de lambdas anidadas: se crea aquí.
    const SafePointer<Panel> self(this);

    // barra superior
    auto step = [this](int d) {
        const int n = (int) factoryPresets().size();
        currentPreset = (currentPreset + d + n) % n; proc.applyPreset(currentPreset); refreshPresets();
    };
    button("<", { 585, 55, 38, 33 }, [step] { step(-1); }).setName("flat");
    button("v", { 982, 55, 38, 33 }, [this, self] {
        PopupMenu m;
        for (int i = 0; i < (int) factoryPresets().size(); ++i) m.addItem(i + 1, factoryPresets()[(size_t) i].name);
        m.addSeparator(); m.addItem(1000, "Cargar preset...");
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [safe = self](int r) {
            if (safe == nullptr || r == 0) return;
            if (r < 1000) { safe->currentPreset = r - 1; safe->proc.applyPreset(r - 1); safe->refreshPresets(); return; }
            safe->chooser = std::make_unique<FileChooser>("Cargar preset", ModeTrackProcessor::presetFolder(), "*.modetrack");
            safe->chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe](const FileChooser& fc) {
                if (safe != nullptr && fc.getResult().existsAsFile()) { safe->proc.loadPreset(fc.getResult()); safe->repaint(); }
            });
        });
    }).setName("flat");
    button("SAVE", { 1024, 55, 42, 33 }, [this, self] {
        chooser = std::make_unique<FileChooser>("Guardar preset", ModeTrackProcessor::presetFolder().getChildFile("Mi preset.modetrack"), "*.modetrack");
        chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [safe = self](const FileChooser& fc) {
            if (safe != nullptr && fc.getResult() != File()) { safe->proc.savePreset(fc.getResult().withFileExtension("modetrack")); safe->repaint(); }
        });
    }).setName("flat");
    abButton = &button("A / B", { 1205, 56, 70, 32 }, [this] { proc.toggleAB(); abButton->setButtonText(proc.slot == 0 ? "A / B" : "B / A"); });
    abButton->setName("flat");
    button("COPY",  { 1280, 56, 68, 32 }, [this] { proc.copyState(); }).setName("flat");
    button("PASTE", { 1351, 56, 68, 32 }, [this] { proc.pasteState(); }).setName("flat");
    button("UNDO",  { 1422, 56, 68, 32 }, [this] { proc.undo.undo(); }).setName("flat");
    button("REDO",  { 1489, 56, 68, 32 }, [this] { proc.undo.redo(); }).setName("flat");
    // el parámetro es "bypass": encendido = plugin activo
    auto& pw = button("", { 1582, 51, 38, 38 }, nullptr);
    pw.setName("power"); pw.setColour(TextButton::textColourOnId, Colour(purple));
    pw.onClick = [this] { proc.setValue(p_bypass, proc.value(p_bypass) > 0.5f ? 0.0f : 1.0f); };
    pw.setComponentID("master");

    const int powers[][3] = { {p_gateOn,54,139}, {p_tuneOn,336,138}, {p_compOn,621,139}, {p_eqOn,937,139}, {p_deOn,1297,139},
                              {p_stOn,54,570}, {p_revOn,399,570}, {p_dlyOn,815,570}, {p_outOn,1230,570} };
    const uint32 pc[] = { teal, purple, purple, blue, purple, wine, teal, purple, teal };
    for (int i = 0; i < 9; ++i) toggle(powers[i][0], "", { powers[i][1], powers[i][2], 30, 30 }, pc[i], true);

    knob(p_gateThresh, 106, 424, 62, teal);   knob(p_gateRange, 239, 424, 62, teal);
    knob(p_tuneRetune, 366, 412, 62, purple); knob(p_tuneHumanize, 456, 412, 62, purple);
    combo(p_tuneKey, { 503, 390, 77, 40 });   combo(p_tuneScale, { 503, 480, 77, 39 });
    knob(p_compThresh, 649, 376, 54, purple); knob(p_compRatio, 737, 376, 54, purple);  knob(p_compAttack, 834, 376, 54, purple);
    knob(p_compRelease, 649, 489, 54, purple); knob(p_compMakeup, 748, 489, 54, purple); knob(p_compMix, 845, 489, 54, purple);
    knob(p_eqLow, 964, 376, 54, blue); knob(p_eqLowMid, 1051, 376, 54, blue); knob(p_eqHighMid, 1141, 376, 54, blue);
    knob(p_eqHigh, 966, 489, 54, blue); knob(p_eqAir, 1053, 489, 54, blue);
    knob(p_deFreq, 1347, 424, 62, purple); knob(p_deThresh, 1458, 424, 62, purple); knob(p_deRatio, 1564, 424, 62, purple);

    knob(p_stWidth, 214, 648, 76, wine);
    toggle(p_stMS, "L / R", { 73, 669, 59, 26 }, wine);
    toggle(p_stMono, "MONO", { 290, 669, 59, 26 }, wine);
    auto bal = std::make_unique<Slider>(Slider::LinearHorizontal, Slider::NoTextBox);
    bal->setBounds(120 - OX, 725 - OY, 175, 28); addAndMakeVisible(*bal);
    sliderLinks.push_back(std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, "stBalance", *bal));
    bal->setDoubleClickReturnValue(true, 0.0); bal->onValueChange = [this] { repaint(); };
    knobs.push_back({ std::move(bal), p_stBalance, { 0, 0 } });

    combo(p_revType, { 502, 591, 193, 28 });
    knob(p_revPre, 463, 736, 46, teal); knob(p_revDecay, 591, 736, 46, teal); knob(p_revMix, 716, 736, 46, teal);
    combo(p_dlyMode, { 899, 595, 214, 29 });
    knob(p_dlyDiv, 870, 692, 58, purple); knob(p_dlyTime, 870, 692, 58, purple);  // se muestra uno según SYNC
    knob(p_dlyFeedback, 999, 692, 58, purple); knob(p_dlyMix, 1124, 692, 58, purple);
    toggle(p_dlySync, "SYNC", { 830, 751, 74, 25 }, purple);
    knob(p_outGain, 1427, 647, 102, teal);
    toggle(p_limiterOn, "LIMITER", { 1374, 741, 104, 27 }, teal);

    // navegador de presets
    button("PRESETS", { 48, 798, 90, 24 }, [this, self] {
        static const StringArray cats { "TODOS", "TOP", "VOCAL", "RAP", "TRAP", "REGGAETON", "POP", "R&B", "MALE VOCAL", "FEMALE VOCAL" };
        PopupMenu m; for (int i = 0; i < cats.size(); ++i) m.addItem(i + 1, cats[i]);
        m.showMenuAsync(PopupMenu::Options().withTargetComponent(this), [safe = self](int r) {
            if (safe == nullptr || r == 0) return;
            safe->category = r == 1 ? String() : cats[r - 1]; safe->page = 0; safe->refreshPresets();
        });
    }).setName("flat");
    search.setBounds(249 - OX, 798 - OY, 197, 24);
    search.setTextToShowWhenEmpty("Buscar preset...", Colours::grey);
    search.setColour(TextEditor::backgroundColourId, Colour(0xfff5f2f3));
    search.setColour(TextEditor::textColourId, Colour(ink));
    search.setColour(TextEditor::outlineColourId, Colour(0xffd5cfd8));
    search.onTextChange = [this] { page = 0; refreshPresets(); };
    addAndMakeVisible(search);
    const int px[] = { 50, 251, 456, 647, 839, 1056, 1189, 1377 }, pw2[] = { 194, 197, 184, 184, 210, 125, 181, 174 };
    for (int i = 0; i < 8; ++i) {
        auto* b = presetButtons.add(new TextButton());
        b->setBounds(px[i] - OX, 825 - OY, pw2[i], 31); addAndMakeVisible(b);
        b->onClick = [this, b] { currentPreset = (int) b->getProperties()["index"]; proc.applyPreset(currentPreset); refreshPresets(); };
    }
    button("<", { 1558, 825, 26, 31 }, [this] { page = jmax(0, page - 1); refreshPresets(); });
    button(">", { 1590, 825, 26, 31 }, [this] { ++page; refreshPresets(); });
    button("i", { 1540, 882, 28, 26 }, [] {
        AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon, "ModeTrack 1.0.0",
            "Cadena: Gate > AutoTune > Compresor > EQ > De-Esser > Stereo > Delay > Reverb > Salida.\nDoble clic en una perilla: valor por defecto.\nArrastra los puntos del EQ.");
    }).setName("flat");

    refreshPresets();
    startTimerHz(30);
}

Panel::~Panel() { sliderLinks.clear(); buttonLinks.clear(); comboLinks.clear(); setLookAndFeel(nullptr); }

void Panel::refreshPresets() {
    std::vector<int> found;
    const auto& all = factoryPresets();
    for (int i = 0; i < (int) all.size(); ++i) {
        const auto tags = StringArray::fromTokens(all[(size_t) i].tags, "|", "");
        if ((category.isEmpty() || tags.contains(category)) && String(all[(size_t) i].name).containsIgnoreCase(search.getText()))
            found.push_back(i);
    }
    page = jlimit(0, jmax(0, ((int) found.size() - 1) / 8), page);
    for (int i = 0; i < 8; ++i) {
        auto* b = presetButtons[i]; const int k = page * 8 + i;
        b->setVisible(k < (int) found.size());
        if (! b->isVisible()) continue;
        const String name = all[(size_t) found[(size_t) k]].name;
        b->getProperties().set("index", found[(size_t) k]);
        b->setButtonText(name);
        b->setToggleState(name == proc.presetName, dontSendNotification);
    }
    repaint();
}

String Panel::valueText(int id) const {
    const float v = proc.value(id);
    switch (id) {
        case p_gateThresh: case p_gateRange: case p_compThresh: case p_compMakeup: case p_eqLow: case p_eqLowMid:
        case p_eqHighMid: case p_eqHigh: case p_eqAir: case p_deThresh: case p_outGain: return String(v, 1) + " dB";
        case p_compRatio: case p_deRatio: return String(v, 1) + ":1";
        case p_compAttack: case p_compRelease: case p_revPre: case p_dlyTime: return String(roundToInt(v)) + " ms";
        case p_compMix: case p_stWidth: case p_revMix: case p_dlyFeedback: case p_dlyMix: return String(roundToInt(v)) + "%";
        case p_revDecay: return String(v, 2) + " s";
        case p_deFreq: return String(v / 1000.0f, 1) + " kHz";
        case p_dlyDiv: return StringArray::fromTokens(paramInfo[id].choices, "|", "")[(int) v];
        default: return String(roundToInt(v));
    }
}

Point<float> Panel::eqPoint(int b) const {
    return { freqToX(proc.value(eqFreq[b])), eqArea.getCentreY() - proc.value(eqGain[b]) / 18.0f * eqArea.getHeight() * 0.45f };
}

void Panel::mouseDown(const MouseEvent& e) {
    const auto pos = e.position + Point<float>(OX, OY);
    for (int b = 0; b < 5; ++b)
        if (pos.getDistanceFrom(eqPoint(b)) < 12) {
            dragBand = b; proc.undo.beginNewTransaction();
            for (int id : { eqGain[b], eqFreq[b] }) proc.apvts.getParameter(paramInfo[id].id)->beginChangeGesture();
            return;
        }
}
void Panel::mouseDrag(const MouseEvent& e) {
    if (dragBand < 0) return;
    const auto pos = e.position + Point<float>(OX, OY);
    const float f = 20.0f * std::pow(1000.0f, jlimit(0.0f, 1.0f, (pos.x - eqArea.getX()) / eqArea.getWidth()));
    const float db = (eqArea.getCentreY() - pos.y) / (eqArea.getHeight() * 0.45f) * 18.0f;
    auto set = [this](int id, float v) {
        auto* p = proc.apvts.getParameter(paramInfo[id].id);
        p->setValueNotifyingHost(p->convertTo0to1(jlimit(paramInfo[id].min, paramInfo[id].max, v)));
    };
    set(eqFreq[dragBand], f); set(eqGain[dragBand], db);
}
void Panel::mouseUp(const MouseEvent&) {
    if (dragBand >= 0)
        for (int id : { eqGain[dragBand], eqFreq[dragBand] }) proc.apvts.getParameter(paramInfo[id].id)->endChangeGesture();
    dragBand = -1;
}

void Panel::timerCallback() {
    for (auto* b : buttons) if (b->getComponentID() == "master") b->setToggleState(proc.value(p_bypass) < 0.5f, dontSendNotification);
    const bool sync = proc.value(p_dlySync) > 0.5f;
    for (auto& k : knobs) { if (k.id == p_dlyDiv) k.s->setVisible(sync); if (k.id == p_dlyTime) k.s->setVisible(! sync); }
    for (auto* b : buttons) {
        if (b->getButtonText() == "L / R" && proc.value(p_stMS) > 0.5f) b->setButtonText("M / S");
        else if (b->getButtonText() == "M / S" && proc.value(p_stMS) < 0.5f) b->setButtonText("L / R");
    }
    repaint();
}

void Panel::paintGraphs(Graphics& g) {
    const int size = ModeTrackProcessor::scopeSize, w = proc.scopePos.load();
    auto sample = [&](int i) { return proc.scope[(w + i) % size].load(std::memory_order_relaxed); };
    for (auto r : { Rectangle<float>(54, 183, 242, 157), Rectangle<float>(619, 183, 277, 122), eqArea, Rectangle<float>(1296, 183, 318, 157) }) {
        g.setColour(Colour(graph)); g.fillRoundedRectangle(r, 8);
    }
    // Noise gate: forma de onda y umbral
    g.setColour(Colour(0xff4aa6b4));
    for (int x = 0; x < 236; ++x) {
        float pk = 0; for (int i = x * size / 236; i < (x + 1) * size / 236; ++i) pk = jmax(pk, std::abs(sample(i)));
        const float h = jmin(70.0f, std::sqrt(pk) * 75.0f);
        g.drawVerticalLine(57 + x, 261 - h, 262 + h);
    }
    const float ty = 183 + 157 * (-proc.value(p_gateThresh) / 80.0f);
    g.setColour(Colour(0xff57e0d8)); g.drawHorizontalLine((int) ty, 54.0f, 296.0f);

    // Compresor: curva de transferencia y punto de entrada
    auto cx = [](float db) { return 619 + (db + 60) / 60 * 277; };
    auto cy = [](float db) { return 305 - jlimit(0.0f, 1.0f, (db + 60) / 66) * 122; };
    const float th = proc.value(p_compThresh), ra = proc.value(p_compRatio);
    Path c;
    for (int db = -60; db <= 0; ++db) {
        const float y = cy(Compressor::curve((float) db, th, ra));
        if (db == -60) c.startNewSubPath(cx((float) db), y); else c.lineTo(cx((float) db), y);
    }
    g.setColour(Colour(0xffc58cf0)); g.strokePath(c, PathStrokeType(2));
    const float in = jlimit(-60.0f, 0.0f, gainToDb(jmax(proc.chain.inPeak[0].load(), proc.chain.inPeak[1].load())));
    g.fillEllipse(cx(in) - 4, cy(Compressor::curve(in, th, ra)) - 4, 8, 8);
    text(g, "GR -" + String(proc.chain.compReduction.load(), 1) + " dB", 800, 280, 90, 18, 12, 0xffc58cf0);

    // Equalizer: respuesta real calculada con los mismos coeficientes del DSP
    float p[numParams]; for (int i = 0; i < numParams; ++i) p[i] = proc.value(i);
    const float sr = proc.getSampleRate() > 0 ? (float) proc.getSampleRate() : 48000.0f;
    Coefs k[6]; Chain::eqCoefs(p, sr, k);
    Path eq;
    for (int i = 0; i <= 160; ++i) {
        const float f = 20.0f * std::pow(1000.0f, (float) i / 160.0f);
        float m = 1; for (auto& band : k) m *= band.magnitude(sr, f);
        const float y = jlimit(eqArea.getY(), eqArea.getBottom(), eqArea.getCentreY() - gainToDb(m) / 18.0f * eqArea.getHeight() * 0.45f);
        if (i == 0) eq.startNewSubPath(freqToX(f), y); else eq.lineTo(freqToX(f), y);
    }
    g.setColour(Colour(0xff5cd3e8)); g.strokePath(eq, PathStrokeType(2));
    const uint32 dots[] = { 0xffe0567f, 0xfff4b73d, 0xff2fc59b, 0xff3d8ff0, 0xffa88cf0 };
    for (int b = 0; b < 5; ++b) {
        const auto pt = eqPoint(b);
        g.setColour(Colour(dots[b])); g.fillEllipse(pt.x - 7, pt.y - 7, 14, 14);
        g.setColour(Colours::white); g.drawEllipse(pt.x - 7, pt.y - 7, 14, 14, 1.5f);
    }
    const std::pair<float, const char*> marks[] = { {30,"20"}, {100,"100"}, {500,"500"}, {1000,"1k"}, {5000,"5k"}, {10000,"10k"}, {17000,"20k"} };
    for (auto& m : marks) text(g, m.second, (int) freqToX(m.first) - 18, 287, 36, 16, 11, 0xffb9c0cc);

    // De-esser: espectro FFT y banda
    std::fill(spectrum.begin(), spectrum.end(), 0.0f);
    for (int i = 0; i < 2048; ++i)
        spectrum[(size_t) i] = sample(size - 2048 + i) * (0.5f - 0.5f * std::cos(MathConstants<float>::twoPi * (float) i / 2047.0f));
    fft.performFrequencyOnlyForwardTransform(spectrum.data());
    Path s; s.startNewSubPath(1296, 340);
    for (int x = 0; x <= 318; x += 2) {
        const float f = 100.0f * std::pow(200.0f, (float) x / 318.0f);
        const int bin = jlimit(0, 1023, (int) (f * 2048.0f / sr));
        const float db = gainToDb(spectrum[(size_t) bin] / 512.0f);
        s.lineTo(1296.0f + x, 340 - jlimit(0.0f, 1.0f, (db + 80) / 80) * 150);
    }
    s.lineTo(1614, 340); s.closeSubPath();
    g.setColour(Colour(0x668c93a8)); g.fillPath(s);
    const float fx = 1296 + 318 * std::log(proc.value(p_deFreq) / 100.0f) / std::log(200.0f);
    g.setColour(Colour(0x558b62d9)); g.fillRect(fx - 26, 206.0f, 52.0f, 134.0f);
    g.setColour(Colour(0xffb08cf5)); g.drawRect(fx - 26, 206.0f, 52.0f, 134.0f, 1.5f);
}

void Panel::paint(Graphics& g) {
    g.fillAll(Colour(0xfff1edee));
    g.addTransform(AffineTransform::translation(-OX, -OY));
    g.setColour(Colour(0xffd9d4da));
    g.drawHorizontalLine(109, 24, 1647); g.drawHorizontalLine(873, 24, 1647);

    const Rectangle<float> panels[] = { {40,125,270,424}, {319,125,276,424}, {604,125,305,424}, {919,125,352,424}, {1280,125,347,424},
        {40,560,337,223}, {386,560,407,223}, {802,560,405,223}, {1216,560,411,223}, {40,793,1587,73} };
    for (auto r : panels) {
        g.setColour(Colour(0xfff3f0f1)); g.fillRoundedRectangle(r, 12);
        g.setColour(Colour(0xffddd8de)); g.drawRoundedRectangle(r, 12, 1);
    }
    // logotipo y barra superior
    Path m; m.startNewSubPath(70, 90); m.lineTo(70, 53); m.lineTo(88, 74); m.lineTo(106, 53); m.lineTo(106, 90);
    g.setGradientFill(ColourGradient(Colour(0xffb9a3f0), 70, 50, Colour(0xff6a4fc4), 110, 92, false));
    g.strokePath(m, PathStrokeType(10, PathStrokeType::curved, PathStrokeType::rounded));
    text(g, "ModeTrack", 145, 42, 220, 36, 32, ink, true, Justification::centredLeft);
    text(g, "v1.0.0", 145, 78, 90, 18, 13, ink, false, Justification::centredLeft);
    g.setColour(Colour(0xffd5cfd8));
    g.drawRoundedRectangle(578, 50, 494, 43, 6, 1); g.drawRoundedRectangle(1196, 50, 365, 43, 6, 1);
    text(g, proc.presetName.toUpperCase(), 630, 55, 340, 33, 15);

    const struct { const char* t; int x, y; uint32 c; } titles[] = { {"NOISE GATE",93,143,teal}, {"AUTOTUNE",375,142,purple},
        {"COMPRESSOR",661,143,purple}, {"EQUALIZER",977,143,blue}, {"DE-ESSER",1336,143,purple}, {"STEREO",93,574,wine},
        {"REVERB",438,574,teal}, {"DELAY",854,574,purple}, {"OUTPUT",1266,574,teal} };
    for (auto& t : titles) text(g, t.t, t.x, t.y, 160, 22, 15, t.c, true, Justification::centredLeft);

    // nombres y valores bajo cada perilla
    const std::pair<int, const char*> names[] = { {p_gateThresh,"THRESHOLD"}, {p_gateRange,"RANGE"}, {p_tuneRetune,"RETUNE"},
        {p_tuneHumanize,"HUMANIZE"}, {p_compThresh,"THRESH"}, {p_compRatio,"RATIO"}, {p_compAttack,"ATTACK"}, {p_compRelease,"RELEASE"},
        {p_compMakeup,"MAKEUP"}, {p_compMix,"MIX"}, {p_eqLow,"LOW"}, {p_eqLowMid,"LOW MID"}, {p_eqHighMid,"HIGH MID"}, {p_eqHigh,"HIGH"},
        {p_eqAir,"AIR"}, {p_deFreq,"FREQUENCY"}, {p_deThresh,"THRESHOLD"}, {p_deRatio,"RATIO"}, {p_stWidth,"WIDTH"},
        {p_revPre,"PRE-DELAY"}, {p_revDecay,"DECAY"}, {p_revMix,"MIX"}, {p_dlyDiv,"TIME"}, {p_dlyFeedback,"FEEDBACK"},
        {p_dlyMix,"MIX"}, {p_outGain,""} };
    for (auto& k : knobs)
        for (auto& n : names) {
            const int id = k.id == p_dlyTime ? p_dlyDiv : k.id;
            if (n.first != id || ! k.s->isVisible()) continue;
            const int half = k.s->getHeight() / 2;
            text(g, n.second, k.c.x - 50, k.c.y - half - 22, 100, 16, 11.5f, ink, true);
            text(g, valueText(k.id), k.c.x - 50, k.c.y + half + 6, 100, 18, 12.5f);
        }
    text(g, "KEY", 503, 361, 77, 16, 11.5f, ink, true);
    text(g, "SCALE", 503, 453, 77, 16, 11.5f, ink, true);
    text(g, "BALANCE", 164, 709, 100, 16, 11.5f, ink, true);
    text(g, "L", 90, 731, 18, 16, 12); text(g, "R", 306, 731, 18, 16, 12);
    text(g, String(roundToInt(proc.value(p_stBalance))), 184, 752, 60, 16, 12);

    paintGraphs(g);

    // Dial del afinador: el arco muestra la corrección real en cents
    const Point<float> d(455, 260);
    g.setColour(Colour(0xffcac6cf)); g.fillEllipse(d.x - 75, d.y - 75, 150, 150);
    g.setColour(Colour(0xff171b28)); g.fillEllipse(d.x - 66, d.y - 66, 132, 132);
    const float cents = jlimit(-100.0f, 100.0f, proc.chain.tune.correctionCents.load());
    Path arc; arc.addCentredArc(d.x, d.y, 61, 61, 0, 0, cents / 100.0f * 2.4f, true);
    g.setColour(Colour(0xff9b7ff0)); g.strokePath(arc, PathStrokeType(6));
    const auto keys = StringArray::fromTokens(paramInfo[p_tuneKey].choices, "|", "");
    const int live = proc.chain.tune.noteClass.load();
    text(g, keys[live >= 0 && proc.value(p_tuneOn) > 0.5f ? live : (int) proc.value(p_tuneKey)], 405, 224, 100, 46, 40, 0xffffffff, true);
    text(g, keys[(int) proc.value(p_tuneKey)] + " " + StringArray::fromTokens(paramInfo[p_tuneScale].choices, "|", "")[(int) proc.value(p_tuneScale)],
         405, 271, 100, 18, 13, 0xffffffff);
    text(g, "-100", 345, 302, 46, 16, 12.5f, ink, true); text(g, "+100", 520, 302, 46, 16, 12.5f, ink, true);

    // cubo de la reverb
    const float grow = 0.8f + 0.2f * jmin(1.0f, proc.value(p_revDecay) / 4.0f);
    Path cube; cube.addPolygon({ 590, 660 }, 6, 44 * grow, 0);
    g.setColour(Colour(0x557d86d8)); g.fillPath(cube); g.setColour(Colour(0x997d86d8)); g.strokePath(cube, PathStrokeType(1));
    for (float a : { 0.0f, 2.094f, 4.189f }) g.drawLine(590, 660, 590 + 44 * grow * std::sin(a + 1.047f), 660 - 44 * grow * std::cos(a + 1.047f));

    // medidores: entrada (izquierda) y salida (derecha)
    for (int side = 0; side < 2; ++side) {
        const int x = side == 0 ? 1275 : 1551;
        text(g, side == 0 ? "IN" : "OUT", x - 8, 768, 40, 14, 10);
        for (int ch = 0; ch < 2; ++ch) {
            const float db = gainToDb((side == 0 ? proc.chain.inPeak : proc.chain.outPeak)[ch].load());
            const float h = jlimit(0.0f, 1.0f, (db + 60) / 60) * 145;
            g.setColour(Colour(0xffd3ced6)); g.fillRoundedRectangle(x + ch * 12.0f, 610, 7, 145, 3);
            g.setColour(Colour(db > -1 ? 0xffd9534f : 0xff1fa98c)); g.fillRoundedRectangle(x + ch * 12.0f, 755 - h, 7, h, 3);
        }
        for (int db = 0; db >= -60; db -= 12)
            text(g, String(db), side == 0 ? x - 30 : x + 24, 604 - db * 145 / 60, 24, 12, 10);
    }
    const float cpu = (float) proc.load.getLoadAsProportion();
    text(g, "CPU: " + String(roundToInt(cpu * 100)) + "%", 48, 886, 70, 18, 12, ink, false, Justification::centredLeft);
    g.setColour(Colour(0xffd3ced6)); g.fillRoundedRectangle(116, 891, 96, 9, 4);
    g.setColour(Colour(teal)); g.fillRoundedRectangle(116, 891, 96 * jlimit(0.0f, 1.0f, cpu), 9, 4);
    text(g, "Designed for FL Studio & Cubase", 648, 886, 300, 18, 13);
}

ModeTrackEditor::ModeTrackEditor(ModeTrackProcessor& p) : AudioProcessorEditor(&p), panel(p) {
    addAndMakeVisible(panel);
    setResizable(true, true);
    setResizeLimits(W * 6 / 10, H * 6 / 10, W, H);
    getConstrainer()->setFixedAspectRatio((double) W / H);
    setSize(1200, 1200 * H / W);
}
void ModeTrackEditor::resized() { panel.setTransform(AffineTransform::scale((float) getWidth() / W)); }
