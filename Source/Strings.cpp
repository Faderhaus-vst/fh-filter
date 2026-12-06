// FH Filter: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: FH Kit\I18N.md.
// Preset-Namen: Schlüssel = bisheriger deutscher Name (steht so in gespeicherten Projekten), nie ändern.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        // Parameter und Auswahl (Bandpass, Notch, Shelf, Peak in beiden Sprachen gleich)
        { "param.type",   "Type",   "Typ" },
        { "param.cutoff", "Cutoff", "Cutoff" },
        { "param.q",      "Q",      "Q" },
        { "param.gain",   "Gain",   "Gain" },
        { "param.slope",  "Slope",  "Steilheit" },
        { "choice.type.lowpass",  "Lowpass",   "Tiefpass" },
        { "choice.type.highpass", "Highpass",  "Hochpass" },
        { "choice.slope.12",      "12 dB/oct", "12 dB/Okt" },
        { "choice.slope.24",      "24 dB/oct", "24 dB/Okt" },
        { "choice.slope.36",      "36 dB/oct", "36 dB/Okt" },
        { "choice.slope.48",      "48 dB/oct", "48 dB/Okt" },

        // Preset-Kategorien (Effekt aus dem Kit)
        { "Säubern",      "Cleanup",  "Säubern" },
        { "Klang",        "Tone",     "Klang" },

        // Kürzel im Tastenfeld Typ
        { "key.lp",    "LP", "TP" },
        { "key.hp",    "HP", "HP" },
        { "key.bp",    "BP", "BP" },
        { "key.notch", "NT", "BS" },
        { "key.ls",    "LS", "TS" },
        { "key.hs",    "HS", "HS" },
        { "key.peak",  "PK", "GL" },

        // Werks-Presets
        { "Rumpeln weg",           "Remove Rumble",        "Rumpeln weg" },
        { "Gesang: Hochpass",      "Vocals: High-Pass",    "Gesang: Hochpass" },
        { "Höhen zähmen",          "Tame Highs",           "Höhen zähmen" },
        { "Brummen 50 Hz",         "Hum 50 Hz",            "Brummen 50 Hz" },
        { "Wärmer",                "Warmer",               "Wärmer" },
        { "Luft",                  "Air",                  "Luft" },
        { "Bass dazu",             "Add Bass",             "Bass dazu" },
        { "Mitten weg",            "Cut Mids",             "Mitten weg" },
        { "Telefon",               "Telephone",            "Telefon" },
        { "Dumpf hinter der Wand", "Behind the Wall",      "Dumpf hinter der Wand" },
        { "Resonanter Tiefpass",   "Resonant Low-Pass",    "Resonanter Tiefpass" },
        { "Nur ein Band",          "Just One Band",        "Nur ein Band" },
    };
    return table;
}
