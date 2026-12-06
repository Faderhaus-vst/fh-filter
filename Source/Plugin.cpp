#include "PbPlugin.h"
#include "FilterDsp.h"
#include "PbDisplays.h"

using namespace juce;

/** FH Filter: ein Filter, 7 Typen, bis 48 dB/Okt, ohne Latenz. */
class FilterProcessor : public pb::Processor
{
public:
    FilterProcessor() : pb::Processor (createLayout()) {}

    static pb::Layout createLayout()
    {
        pb::Layout layout;
        layout.add (pb::choiceParam ("type", "param.type", { "choice.type.lowpass", "choice.type.highpass", "Bandpass", "Notch", "Low Shelf", "High Shelf", "Peak" }, 0));
        layout.add (pb::hzParam ("cutoff", "param.cutoff", 20.0f, 20000.0f, 1000.0f));
        layout.add (pb::floatParam ("q", "param.q", 0.1f, 18.0f, 0.71f, {}, 1.0f, 2));
        layout.add (pb::dbParam ("gain", "param.gain", -24.0f, 24.0f, 0.0f));
        layout.add (pb::choiceParam ("slope", "param.slope", { "choice.slope.12", "choice.slope.24", "choice.slope.36", "choice.slope.48" }, 1));
        return layout;
    }

    StringArray getEditorParameters() const override { return { "type", "cutoff", "q", "gain", "slope" }; }

    // 7a: Typ als Tastenfeld 4 + 3 mit Kurvensymbolen (Reihenfolge = Optionen)
    pb::ControlStyle getControlStyle (const String& id) const override
    {
        pb::ControlStyle s;
        if (id == "type")
        {
            using C = ds::alu::Curve;
            s.widget = pb::Widget::keypad;
            s.keypadColumns = 4;
            s.keys = { { pb::tr ("key.lp"), C::lowPass },  { pb::tr ("key.hp"), C::highPass }, { pb::tr ("key.bp"), C::bandPass },
                       { pb::tr ("key.notch"), C::notch }, { pb::tr ("key.ls"), C::lowShelf }, { pb::tr ("key.hs"), C::highShelf },
                       { pb::tr ("key.peak"), C::peak } };
        }
        return s;
    }
    Point<int> getEditorSize() const override { return { 600, 380 }; }

    // Werks-Presets: je Kategorie von sanft bis extrem. Nur Abweichungen vom Standard
    // (Lowpass, Cutoff 1000 Hz, Q 0,71, Gain 0, 24 dB/oct).
    // Typ: 0 Lowpass, 1 Highpass, 2 Bandpass, 3 Notch, 4 Low Shelf, 5 High Shelf, 6 Peak; Slope: 0 = 12 .. 3 = 48 dB/oct
    std::vector<pb::Preset> getFactoryPresets() const override
    {
        return {
            { "Säubern", "Rumpeln weg",             { { "type", 1 }, { "cutoff", 30 },    { "slope", 3 } } },
            { "Säubern", "Gesang: Hochpass",    { { "type", 1 }, { "cutoff", 90 },    { "slope", 1 } } },
            { "Säubern", "Höhen zähmen",        { { "type", 0 }, { "cutoff", 12000 }, { "slope", 0 } } },
            { "Säubern", "Brummen 50 Hz",           { { "type", 3 }, { "cutoff", 50 },    { "q", 8 } } },

            { "Klang", "Wärmer",                      { { "type", 5 }, { "cutoff", 6000 },  { "gain", -4 }, { "q", 0.71f } } },
            { "Klang", "Luft",                        { { "type", 5 }, { "cutoff", 10000 }, { "gain", 4 } } },
            { "Klang", "Bass dazu",                   { { "type", 4 }, { "cutoff", 120 },   { "gain", 4 } } },
            { "Klang", "Mitten weg",                  { { "type", 6 }, { "cutoff", 400 },   { "gain", -5 }, { "q", 1.2f } } },

            { "Effekt", "Telefon",                    { { "type", 2 }, { "cutoff", 1500 },  { "q", 1.5f }, { "slope", 1 } } },
            { "Effekt", "Dumpf hinter der Wand",      { { "type", 0 }, { "cutoff", 400 },   { "q", 0.9f }, { "slope", 3 } } },
            { "Effekt", "Resonanter Tiefpass",        { { "type", 0 }, { "cutoff", 800 },   { "q", 8 },    { "slope", 1 } } },
            { "Effekt", "Nur ein Band",               { { "type", 2 }, { "cutoff", 2000 },  { "q", 6 },    { "slope", 1 } } },
        };
    }

    std::unique_ptr<Component> createDisplay() override
    {
        return std::make_unique<pb::ResponseDisplay> (
            [this] { const auto s = settings(); return String (s.type) + "/" + String (s.cutoffHz) + "/" + String (s.q) + "/"
                                                       + String (s.gainDb) + "/" + String (s.slope) + "/" + String (displayRate()); },
            [this] (double hz) { return FilterDsp::responseDb (settings(), hz, displayRate()); },
            -30.0f, 30.0f, 12.0f,
            [this] { return params.getParameter ("type")->getCurrentValueAsText() + String::fromUTF8 (" · ") + params.getParameter ("slope")->getCurrentValueAsText(); },   // Statuszeile (7a)
            [this] { return std::vector<double> { param ("cutoff") }; });   // Griff an der Grenzfrequenz
    }

    void prepareDsp (double newSampleRate, int maxBlockSize, int numChannels) override
    {
        dsp.prepare (newSampleRate, maxBlockSize, numChannels);
    }

    void resetDsp() override { dsp.reset(); }

    void processDsp (AudioBuffer<float>& buffer) override { dsp.process (buffer, settings()); }

private:
    FilterDsp::Settings settings() const
    {
        FilterDsp::Settings s;
        s.type = roundToInt (param ("type"));
        s.cutoffHz = param ("cutoff");
        s.q = param ("q");
        s.gainDb = param ("gain");
        s.slope = roundToInt (param ("slope"));
        return s;
    }

    double displayRate() const { return jmax (44100.0, getProcessingSampleRate()); }

    FilterDsp dsp;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FilterProcessor(); }
