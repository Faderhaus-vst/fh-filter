#include "FilterDsp.h"

namespace
{
    int stagesFor (int type, int slope)
    {
        const bool steep = type == FilterDsp::lowpass || type == FilterDsp::highpass
                        || type == FilterDsp::bandpass || type == FilterDsp::notch;
        return steep ? juce::jlimit (1, FilterDsp::maxStages, slope + 1) : 1;
    }

    Svf::Mode modeFor (int type)
    {
        switch (type)
        {
            case FilterDsp::highpass:  return Svf::Mode::highpass;
            case FilterDsp::bandpass:  return Svf::Mode::bandpass;
            case FilterDsp::notch:     return Svf::Mode::notch;
            case FilterDsp::lowShelf:  return Svf::Mode::lowShelf;
            case FilterDsp::highShelf: return Svf::Mode::highShelf;
            case FilterDsp::peak:      return Svf::Mode::peak;
            default:                   return Svf::Mode::lowpass;
        }
    }
}

void FilterDsp::Chain::configure (int newType, int newSlope, double hz, double userQ, double gainDb, double sr)
{
    const int newStages = stagesFor (newType, newSlope);
    const auto mode = modeFor (newType);
    const bool butterworth = newType == lowpass || newType == highpass;

    for (int i = 0; i < maxStages; ++i)
    {
        if (i >= newStages)
        {
            if (i < stages)   // nicht mehr benutzte Stufen leeren, damit sie später sauber einsetzen
                for (auto& ch : filters)
                    ch[i].reset();
            continue;
        }

        // Tief-/Hochpass: Butterworth-Güten der Gesamtordnung, die Resonanz hebt die steilste Stufe an
        double stageQ = userQ;
        if (butterworth)
        {
            const double n = 2.0 * newStages;
            stageQ = 1.0 / (2.0 * std::sin ((2.0 * i + 1.0) * juce::MathConstants<double>::pi / (2.0 * n)));
            if (i == 0)
                stageQ *= userQ * juce::MathConstants<double>::sqrt2;   // userQ / 0,7071
        }

        for (auto& ch : filters)
            ch[i].set (mode, hz, stageQ, gainDb, sr);
    }

    type = newType;
    slope = newSlope;
    stages = newStages;
}

float FilterDsp::Chain::process (int channel, float x) noexcept
{
    for (int i = 0; i < stages; ++i)
        x = filters[channel][i].process (x);
    return x;
}

void FilterDsp::prepare (double sr, int, int)
{
    sampleRate = sr;
    cutoff.reset (sr, 0.02);
    q.reset (sr, 0.02);
    gain.reset (sr, 0.02);
    fade.reset (sr, 0.03);
    reset();
}

void FilterDsp::reset()
{
    cutoff.setCurrentAndTargetValue (cutoff.getTargetValue());
    q.setCurrentAndTargetValue (q.getTargetValue());
    gain.setCurrentAndTargetValue (gain.getTargetValue());
    fade.setCurrentAndTargetValue (0.0f);

    for (auto& c : chains)
    {
        for (auto& ch : c.filters)
            for (auto& f : ch)
                f.reset();
        c.configure (targetType, targetSlope, cutoff.getCurrentValue(), q.getCurrentValue(), gain.getCurrentValue(), sampleRate);
    }
}

void FilterDsp::process (juce::AudioBuffer<float>& buffer, const Settings& s)
{
    cutoff.setTargetValue (juce::jlimit (20.0f, 20000.0f, s.cutoffHz));
    q.setTargetValue (juce::jlimit (0.1f, 18.0f, s.q));
    gain.setTargetValue (juce::jlimit (-24.0f, 24.0f, s.gainDb));
    targetType = juce::jlimit (0, numTypes - 1, s.type);
    targetSlope = juce::jlimit (0, maxStages - 1, s.slope);

    const int n = buffer.getNumSamples();
    const int numChannels = juce::jmin (2, buffer.getNumChannels());
    int pos = 0;

    while (pos < n)
    {
        bool fading = fade.getTargetValue() > 0.5f;

        // Typ oder Steilheit geändert: neue Kette mit dem Zustand der alten starten und überblenden
        if (! fading && (targetType != chains[active].type || stagesFor (targetType, targetSlope) != chains[active].stages))
        {
            auto& next = chains[1 - active];
            next = chains[active];
            next.configure (targetType, targetSlope, cutoff.getCurrentValue(), q.getCurrentValue(), gain.getCurrentValue(), sampleRate);
            fade.setCurrentAndTargetValue (0.0f);
            fade.setTargetValue (1.0f);
            fading = true;
        }

        auto& a = chains[active];
        auto& b = chains[1 - active];

        for (; pos < n; ++pos)
        {
            if (cutoff.isSmoothing() || q.isSmoothing() || gain.isSmoothing())
            {
                const double hz = cutoff.getNextValue(), qq = q.getNextValue(), db = gain.getNextValue();
                a.configure (a.type, a.slope, hz, qq, db, sampleRate);
                if (fading)
                    b.configure (b.type, b.slope, hz, qq, db, sampleRate);
            }

            const float f = fading ? fade.getNextValue() : 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
            {
                auto* x = buffer.getWritePointer (ch);
                float y = a.process (ch, x[pos]);
                if (fading)
                    y += f * (b.process (ch, x[pos]) - y);
                x[pos] = y;
            }

            if (fading && ! fade.isSmoothing())
            {
                // Überblendung fertig: die neue Kette ist jetzt die aktive
                active = 1 - active;
                fade.setCurrentAndTargetValue (0.0f);
                ++pos;
                break;
            }
        }
    }
}

double FilterDsp::responseDb (const Settings& s, double hz, double sr)
{
    Chain c;
    c.configure (juce::jlimit (0, numTypes - 1, s.type), juce::jlimit (0, maxStages - 1, s.slope),
                 juce::jlimit (20.0f, 20000.0f, s.cutoffHz), juce::jlimit (0.1f, 18.0f, s.q), juce::jlimit (-24.0f, 24.0f, s.gainDb), sr);
    std::complex<double> h (1.0, 0.0);
    for (int i = 0; i < c.stages; ++i)
        h *= c.filters[0][i].response (hz, sr);
    return 20.0 * std::log10 (std::max (1.0e-9, std::abs (h)));
}
