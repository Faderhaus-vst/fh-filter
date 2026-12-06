#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "Svf.h"

/** DSP von FH Filter: ein Filter mit 7 Typen und 12..48 dB/Okt Steilheit. Ohne Latenz (TPT-Zustandsvariablenfilter).
    Frequenz, Güte und Gain sind geglättet; Typ- und Steilheitswechsel werden in 30 ms überblendet. */
class FilterDsp
{
public:
    enum Type { lowpass, highpass, bandpass, notch, lowShelf, highShelf, peak, numTypes };
    static constexpr int maxStages = 4;   // 4 x 12 dB = 48 dB/Okt

    struct Settings
    {
        int type = lowpass;
        float cutoffHz = 1000.0f;   // 20..20000
        float q = 0.7071f;          // 0,1..18 (bei Tief-/Hochpass 0,707 = Butterworth, kein Buckel)
        float gainDb = 0.0f;        // -24..+24, nur Shelf/Peak
        int slope = 0;              // 0..3 = 12/24/36/48 dB/Okt (nur Tief-, Hoch-, Bandpass, Kerbe)
    };

    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void process (juce::AudioBuffer<float>&, const Settings&);

    /** Exakter Frequenzgang in dB - für Anzeige und Test, mit denselben Koeffizienten wie die Verarbeitung. */
    static double responseDb (const Settings&, double hz, double sampleRate);

private:
    struct Chain
    {
        int type = lowpass, slope = 0, stages = 1;
        Svf filters[2][maxStages];

        void configure (int type, int slope, double hz, double q, double gainDb, double sampleRate);
        float process (int channel, float x) noexcept;
    };

    double sampleRate = 44100.0;
    Chain chains[2];
    int active = 0;
    int targetType = lowpass, targetSlope = 0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> cutoff { 1000.0f }, q { 0.7071f };
    juce::SmoothedValue<float> gain { 0.0f }, fade { 0.0f };   // fade: 0 = chains[active], 1 = die andere
};
