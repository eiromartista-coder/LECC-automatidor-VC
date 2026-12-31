#include "../Source/Analyzer.h"
#include <cstdio>
int main()
{
    Analyzer a; a.prepare (48000); long long t = 0;
    auto add = [&] (float v) { a.push (v, v * v, t++); };
    for (float db : { -15.f, -22.f, -10.f, -18.f, -24.f })
    {
        for (int i = 0; i < 9600; ++i) add (0);
        const float amp = std::pow (10.f, db / 20) * 1.41421f;
        for (int i = 0; i < 19200; ++i) add (amp * std::sin (6.283185f * 220 * i / 48000));
    }
    for (auto& v : a.analyze (-15, 50).vowels)
        printf ("t=%.2f s  rms %.2f  ganancia %+.2f\n", a.seconds (v.frame), v.rms, v.gain);
}
