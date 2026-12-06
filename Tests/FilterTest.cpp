// Messprogramm für FH Filter - läuft im Release-CI, Release nur wenn alles grün ist.
#include "FilterDsp.h"
#include "PbTest.h"

using namespace pbtest;

namespace
{
    constexpr double sr = 48000.0;

    FilterDsp preparedWith (const FilterDsp::Settings& s)
    {
        FilterDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto prime = silence (0.1, sr);
        dsp.process (prime, s);   // Einstellungen übernehmen
        dsp.reset();
        return dsp;
    }

    /** Gemessener Pegel (dB) eines Sinus nach dem Filter, eingeschwungen. hz muss ein Vielfaches von 2 sein. */
    float measureDb (const FilterDsp::Settings& s, double hz)
    {
        auto dsp = preparedWith (s);
        auto x = sine (hz, 1.0, sr, 0.25f);
        dsp.process (x, s);
        return toDb (magnitudeAt (x, hz, sr, 0, 24000, 24000) / 0.25f);
    }

    FilterDsp::Settings make (int type, float hz, float q = 0.7071f, float gainDb = 0.0f, int slope = 0)
    {
        FilterDsp::Settings s;
        s.type = type;
        s.cutoffHz = hz;
        s.q = q;
        s.gainDb = gainDb;
        s.slope = slope;
        return s;
    }
}

int main()
{
    Report r ("FH Filter");

    // Tiefpass 1 kHz, 12 und 24 dB/Okt: -3 dB an der Grenzfrequenz (Butterworth), Durchlass flach
    for (int slope : { 0, 1, 3 })
    {
        const auto s = make (FilterDsp::lowpass, 1000.0f, 0.7071f, 0.0f, slope);
        const auto atCut = measureDb (s, 1000.0), pass = measureDb (s, 100.0), stop = measureDb (s, 4000.0);
        const float expectStop = -10.0f * std::log10 (1.0f + std::pow (4.0f, 2.0f * 2.0f * (float) (slope + 1)));
        const auto label = "Tiefpass " + juce::String (12 * (slope + 1)) + " dB/Okt: ";
        r.check (near (atCut, -3.01f, 0.1f), label + "1 kHz " + fmt (atCut) + " dB (soll -3,0)");
        r.check (near (pass, 0.0f, 0.05f), label + "100 Hz " + fmt (pass) + " dB (soll 0)");
        r.check (stop < expectStop + 0.5f && stop > expectStop - 6.0f, label + "4 kHz " + fmt (stop, 1) + " dB (Butterworth " + fmt (expectStop, 1) + ")");
    }

    // Hochpass 48 dB/Okt
    {
        const auto s = make (FilterDsp::highpass, 500.0f, 0.7071f, 0.0f, 3);
        r.check (near (measureDb (s, 500.0), -3.01f, 0.1f) && near (measureDb (s, 8000.0), 0.0f, 0.05f) && measureDb (s, 120.0) < -90.0f,
                 "Hochpass 500 Hz 48 dB/Okt: -3 dB bei 500 Hz, flach bei 8 kHz, < -90 dB bei 120 Hz");
    }

    // Resonanz: Q 4 hebt die Grenzfrequenz an (12 dB/Okt: +12 dB)
    {
        const auto v = measureDb (make (FilterDsp::lowpass, 1000.0f, 4.0f), 1000.0);
        r.check (near (v, 12.04f, 0.15f), "Tiefpass Q 4: 1 kHz " + fmt (v) + " dB (soll +12,0)");
    }

    // Bandpass, Kerbe, Peak, Shelfs
    {
        const auto bp = measureDb (make (FilterDsp::bandpass, 1000.0f, 2.0f), 1000.0);
        r.check (near (bp, 0.0f, 0.05f), "Bandpass: Mitte " + fmt (bp) + " dB (soll 0)");
        const auto nt = measureDb (make (FilterDsp::notch, 1000.0f, 2.0f), 1000.0);
        r.check (nt < -50.0f, "Kerbe: Mitte " + fmt (nt, 1) + " dB (soll < -50)");
        const auto pk = measureDb (make (FilterDsp::peak, 2000.0f, 1.0f, 6.0f), 2000.0);
        r.check (near (pk, 6.0f, 0.05f), "Peak +6 dB: Mitte " + fmt (pk) + " dB");
        const auto ls = measureDb (make (FilterDsp::lowShelf, 200.0f, 0.7071f, -9.0f), 20.0);
        const auto lsHigh = measureDb (make (FilterDsp::lowShelf, 200.0f, 0.7071f, -9.0f), 10000.0);
        r.check (near (ls, -9.0f, 0.15f) && near (lsHigh, 0.0f, 0.05f), "Low Shelf -9 dB: 20 Hz " + fmt (ls) + " dB, 10 kHz " + fmt (lsHigh) + " dB");
        const auto hs = measureDb (make (FilterDsp::highShelf, 4000.0f, 0.7071f, 9.0f), 20000.0);
        const auto hsLow = measureDb (make (FilterDsp::highShelf, 4000.0f, 0.7071f, 9.0f), 100.0);
        r.check (near (hs, 9.0f, 0.3f) && near (hsLow, 0.0f, 0.05f), "High Shelf +9 dB: 20 kHz " + fmt (hs) + " dB, 100 Hz " + fmt (hsLow) + " dB");
    }

    // Anzeige = Messung: berechneter Frequenzgang stimmt mit dem gemessenen überein
    {
        float worst = 0.0f;
        for (int type = 0; type < FilterDsp::numTypes; ++type)
            for (int slope : { 0, 2 })
            {
                const auto s = make (type, 1200.0f, 1.5f, 7.5f, slope);
                for (double hz : { 60.0, 400.0, 1200.0, 3000.0, 12000.0 })
                {
                    const auto m = measureDb (s, hz);
                    if (m > -80.0f)
                        worst = juce::jmax (worst, std::abs (m - (float) FilterDsp::responseDb (s, hz, sr)));
                }
            }
        r.check (worst < 0.05f, "Anzeige zeigt den echten Frequenzgang (größte Abweichung " + fmt (worst, 3) + " dB)");
    }

    // Latenz 0: nichts vor dem Impuls, Antwort beginnt im selben Sample
    {
        auto dsp = preparedWith (make (FilterDsp::lowpass, 5000.0f));
        auto x = impulse (2048, 200);
        dsp.process (x, make (FilterDsp::lowpass, 5000.0f));
        r.check (peak (x, 0, 200) == 0.0f && std::abs (x.getSample (0, 200)) > 0.05f, "Latenz 0: Antwort beginnt im Impuls-Sample");
    }

    // Cutoff fahren, Typ und Steilheit wechseln während der Wiedergabe: kein Sprung, keine ungültigen Werte
    {
        FilterDsp dsp;
        dsp.prepare (sr, 512, 2);
        auto x = sine (200.0, 4.0, sr, 0.5f);
        for (int start = 0, block = 0; start < x.getNumSamples(); start += 256, ++block)
        {
            FilterDsp::Settings s;
            s.type = (block / 25) % FilterDsp::numTypes;
            s.slope = (block / 18) % 4;
            s.cutoffHz = (block / 10) % 2 == 0 ? 150.0f : 600.0f;
            s.q = 1.0f;
            s.gainDb = 6.0f;
            juce::AudioBuffer<float> view (x.getArrayOfWritePointers(), 2, start, juce::jmin (256, x.getNumSamples() - start));
            dsp.process (view, s);
        }
        // natürlicher Schritt: 200 Hz, 0,5 (+6 dB) -> etwa 0,026
        r.check (maxStep (x) < 0.06f && allFinite (x), "Typ/Steilheit/Cutoff umschalten ohne Sprung (größter Schritt " + fmt (maxStep (x), 4) + ")");
    }

    // Extremwerte, Mono, Stille
    {
        auto s = make (FilterDsp::lowpass, 20000.0f, 18.0f, 24.0f, 3);
        auto dsp = preparedWith (s);
        auto x = noise (0.5, sr, 1.0f);
        dsp.process (x, s);
        r.check (allFinite (x), "Q 18 bei 20 kHz auf lautes Rauschen: keine ungültigen Werte");

        FilterDsp mono;
        mono.prepare (sr, 512, 1);
        auto m = sine (100.0, 0.5, sr, 0.5f, 1);
        mono.process (m, make (FilterDsp::lowpass, 1000.0f));
        r.check (near (peak (m, 12000), 0.5f, 0.01f), "Mono: Tiefpass lässt 100 Hz durch");

        auto quiet = silence (0.5, sr);
        dsp.process (quiet, s);
        r.check (peak (quiet, 12000) < 1.0e-6f, "Stille bleibt still");
    }

    return r.finish();
}
