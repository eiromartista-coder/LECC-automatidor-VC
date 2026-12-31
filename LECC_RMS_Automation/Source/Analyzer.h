// Análisis sin JUCE: guarda 1 medida por ms de la canción y calcula la curva al final.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

struct Analyzer
{
    static constexpr int maxFrames = 600000;            // 10 minutos
    struct Vowel { int frame; float rms, gain; };
    struct Result { std::vector<Vowel> vowels; std::vector<float> curve; };

    double sr = 44100; int hop = 44, used = 0;
    float meterDb = -60;

    void prepare (double s)
    {
        const int h = std::max (1, (int) (s / 1000.0));
        if (h != hop || full.empty()) { hop = h; sr = s; reset(); }
    }
    void reset() { full.assign (maxFrames, 0); band.assign (maxFrames, 0); used = 0; accF = accB = 0; count = 0; meter = 0; meterDb = -60; }
    double seconds (int frame) const { return frame * (double) hop / sr; }

    // mono = señal para detectar, power = energía media de los canales, t = muestra de la canción
    void push (float mono, float power, long long t)
    {
        hi += (float) (1 - std::exp (-9424.8 / sr)) * (mono - hi);    // 1500 Hz
        lo += (float) (1 - std::exp (-502.65 / sr)) * (mono - lo);    // 80 Hz
        accF += power; accB += (hi - lo) * (hi - lo); ++count;
        if (t >= 0 && (t + 1) % hop == 0)
        {
            const long long f = t / hop;
            if (f < maxFrames)
            {
                full[(size_t) f] = accF / count; band[(size_t) f] = accB / count;
                used = std::max (used, (int) f + 1);
            }
            if (accF / count > 1.0e-6f) { meter += 0.01f * (accF / count - meter); meterDb = 10 * std::log10 (meter + 1e-12f); }
            accF = accB = 0; count = 0;
        }
    }

    Result analyze (float target, float sens) const
    {
        Result r;
        const float gate = std::pow (10.0f, (-30 - 0.3f * sens) / 10), rise = std::pow (10.0f, (9 - 0.06f * sens) / 10);
        std::vector<char> voiced ((size_t) used, 0);
        std::vector<int> onsets;
        float e = 0, eb = 0, valley = 0; int since = 1000;
        for (int i = 0; i < used; ++i)
        {
            e += 0.1f * (full[(size_t) i] - e); eb += 0.1f * (band[(size_t) i] - eb);
            voiced[(size_t) i] = e > gate && eb > 0.3f * e;
            valley = e < valley ? e : valley + 0.0033f * (e - valley);
            if (voiced[(size_t) i] && ++since > 150 && e > valley * rise) { onsets.push_back (i); since = 0; valley = e; }
            else if (! voiced[(size_t) i]) ++since;
        }
        for (int f : onsets)
        {
            double sum = 0; int n = 0;
            for (int i = f; i < std::min (used, f + 100); ++i)
                if (voiced[(size_t) i]) { sum += full[(size_t) i]; ++n; }
            if (n < 30) continue;
            const float rms = (float) (10 * std::log10 (sum / n + 1e-12));
            r.vowels.push_back ({ f, rms, std::max (-18.0f, std::min (18.0f, target - rms)) });
        }
        r.curve.assign ((size_t) used, r.vowels.empty() ? 0.0f : r.vowels[0].gain);
        for (size_t k = 1; k < r.vowels.size(); ++k)
        {
            const int f = r.vowels[k].frame;
            const float from = r.vowels[k - 1].gain, to = r.vowels[k].gain;
            int last = f - 1;
            while (last > 0 && ! voiced[(size_t) last]) --last;
            // baja en 10 ms; sube hasta en 200 ms usando la pausa; siempre llega antes de la vocal
            const int dur = to < from ? 10 : std::max (10, std::min (200, f - last));
            for (int i = std::max (0, f - dur); i < used; ++i)
                r.curve[(size_t) i] = i < f ? from + (to - from) * (float) (i - f + dur) / (float) dur : to;
        }
        return r;
    }

private:
    std::vector<float> full, band;
    float hi = 0, lo = 0, accF = 0, accB = 0, meter = 0;
    int count = 0;
};
