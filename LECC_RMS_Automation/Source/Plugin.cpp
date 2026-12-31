#include "Plugin.h"

// Curva del knob de volumen: líneas "porcentaje dB" en Documentos/LECC/calibracion.txt
static std::vector<std::pair<float, float>> calibration()
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("LECC/calibracion.txt");
    if (! f.existsAsFile()) { f.create(); f.replaceWithText ("0 -24\n100 24\n"); }
    std::vector<std::pair<float, float>> c;
    for (auto& line : juce::StringArray::fromLines (f.loadFileAsString()))
    {
        auto t = juce::StringArray::fromTokens (line.trim(), " \t;", "");
        if (t.size() >= 2) c.push_back ({ t[0].getFloatValue(), t[1].getFloatValue() });
    }
    if (c.size() < 2) c = { { 0.0f, -24.0f }, { 100.0f, 24.0f } };
    return c;
}
static float percentFor (float db, const std::vector<std::pair<float, float>>& c)
{
    if (db <= c.front().second) return c.front().first;
    for (size_t i = 1; i < c.size(); ++i)
        if (db <= c[i].second)
            return c[i - 1].first + (c[i].first - c[i - 1].first) * (db - c[i - 1].second) / juce::jmax (0.001f, c[i].second - c[i - 1].second);
    return c.back().first;
}

struct LeccEditor : juce::AudioProcessorEditor, private juce::Timer
{
    explicit LeccEditor (LeccProcessor& processor) : AudioProcessorEditor (processor), p (processor)
    {
        setup (target, *p.target, targetLink); setup (sens, *p.sens, sensLink);
        for (auto* btn : { &copy, &save, &reset }) addChildComponent (btn);
        reset.setVisible (true);
        copy.onClick = [this]
        {
            const auto r = p.data.analyze (p.target->get(), p.sens->get());
            juce::String s = "tiempo_s\trms_db\tganancia_db\n";
            for (auto& v : r.vowels)
                s << juce::String (p.data.seconds (v.frame), 3) << "\t" << juce::String (v.rms, 2) << "\t" << juce::String (v.gain, 2) << "\n";
            juce::SystemClipboard::copyTextToClipboard (s);
            status = juce::String ((int) r.vowels.size()) + " vocales copiadas"; repaint();
        };
        save.onClick = [this] { choose(); };
        reset.onClick = [this] { if (! p.playing) { p.data.reset(); status = "Listo para leer"; repaint(); } };
        setSize (440, 330);
        startTimerHz (25);
    }
    void setup (juce::Slider& s, juce::RangedAudioParameter& param, std::unique_ptr<juce::SliderParameterAttachment>& link)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        addAndMakeVisible (s);
        link = std::make_unique<juce::SliderParameterAttachment> (param, s);
    }
    void choose()
    {
        chooser = std::make_unique<juce::FileChooser> ("Exportar automatización",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("LECC/voz.mid"), "*.mid");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
            [this] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) write (fc.getResult().withFileExtension ("mid")); });
    }
    void write (const juce::File& file)
    {
        const auto r = p.data.analyze (p.target->get(), p.sens->get());
        const auto cal = calibration();
        const double bpm = p.bpm;
        juce::MidiMessageSequence seq;
        seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / bpm)), 0);
        juce::String csv = "tiempo_s,ganancia_db,knob_porcentaje\n";
        int last = -1; float lastDb = 1000;
        for (int i = 0; i < (int) r.curve.size(); ++i)
        {
            const float db = r.curve[(size_t) i], pct = percentFor (db, cal);
            const int cc = juce::jlimit (0, 127, juce::roundToInt (pct * 1.27f));
            const double t = p.data.seconds (i);
            if (cc != last) { seq.addEvent (juce::MidiMessage::controllerEvent (1, 7, cc), t * bpm / 60.0 * 960.0); last = cc; }
            if (std::abs (db - lastDb) > 0.05f) { csv << juce::String (t, 3) << "," << juce::String (db, 2) << "," << juce::String (pct, 1) << "\n"; lastDb = db; }
        }
        juce::MidiFile midi; midi.setTicksPerQuarterNote (960); midi.addTrack (seq);
        file.deleteFile();
        juce::FileOutputStream out (file);
        const bool ok = out.openedOk() && midi.writeTo (out) && file.withFileExtension ("csv").replaceWithText (csv);
        status = ok ? "Guardados .mid y .csv" : "No se pudo guardar"; repaint();
    }
    void timerCallback() override
    {
        const bool ready = ! p.playing && p.data.used > 500;
        copy.setVisible (ready); save.setVisible (ready);
        repaint (0, 0, getWidth(), 110);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff14161b));
        g.setColour (juce::Colours::white);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText ("LECC RMS Automation", 16, 10, 300, 20, juce::Justification::centredLeft);
        // medidor: -20..0 dB, marcas de -1 a -15
        const float x0 = 20, w = 400, y = 48;
        auto px = [&] (float db) { return x0 + w * (juce::jlimit (-20.0f, 0.0f, db) + 20.0f) / 20.0f; };
        g.setColour (juce::Colour (0xff2a2d35)); g.fillRect (x0, y, w, 14.0f);
        g.setColour (juce::Colour (0xff35e0c2)); g.fillRect (x0, y, px (p.data.meterDb) - x0, 14.0f);
        g.setFont (juce::FontOptions (9.0f));
        g.setColour (juce::Colours::grey);
        for (int db = -15; db <= -1; ++db)
            g.drawText (juce::String (db), juce::Rectangle<float> (px ((float) db) - 10, y + 16, 20, 10), juce::Justification::centred);
        g.setColour (juce::Colours::orange); g.fillRect (px (p.target->get()) - 1, y - 4, 2.0f, 22.0f);
        g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (13.0f));
        g.drawText ("RMS " + juce::String (p.data.meterDb, 1) + " dB   " + (p.playing ? juce::String ("LEYENDO...") : status),
                    16, 82, 408, 20, juce::Justification::centred);
        g.drawText ("RMS OBJETIVO", target.getX(), 112, target.getWidth(), 16, juce::Justification::centred);
        g.drawText ("SENSIBILIDAD", sens.getX(), 112, sens.getWidth(), 16, juce::Justification::centred);
    }
    void resized() override
    {
        target.setBounds (80, 128, 100, 90); sens.setBounds (260, 128, 100, 90);
        copy.setBounds (20, 230, 400, 46); save.setBounds (20, 284, 260, 30); reset.setBounds (290, 284, 130, 30);
    }

    LeccProcessor& p;
    juce::Slider target, sens;
    std::unique_ptr<juce::SliderParameterAttachment> targetLink, sensLink;
    juce::TextButton copy { juce::String::fromUTF8 ("COPIAR AUTOMATIZACIÓN") }, save { juce::String::fromUTF8 ("EXPORTAR AUTOMATIZACIÓN") }, reset { "RESET" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String status { "Listo para leer" };
};

juce::AudioProcessorEditor* LeccProcessor::createEditor() { return new LeccEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LeccProcessor(); }
