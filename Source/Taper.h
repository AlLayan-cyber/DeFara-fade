#pragma once
// DeFara - fader law (normalized 0..1 <-> gain).
//
// The VST3 parameter is stored as the fader POSITION (0..1). Automation pasted
// from the Cubase channel Volume lane arrives as positions too, so the plugin
// only has to read positions the same way Cubase does.
//
// Cubase does not publish its fader law. The default below is a smooth curve
// with -inf at the bottom, 0 dB at kUnityPos and +6 dB at the top.
// After calibration in Cubase, the measured points go into kCal[] and the
// curve follows them exactly (linear in dB between points).

#include <cmath>

namespace defara
{
constexpr double kMaxDb     = 6.0;
constexpr double kUnityPos  = 0.786;   // fader position of 0 dB (to be confirmed by calibration)
constexpr double kMaxGain   = 1.9952623149688795; // +6 dB
constexpr double kSilenceDb = -144.0;  // at or below this the fader is -inf

struct CalPoint { double pos; double db; };

// ---- Calibration table (measured in Cubase). Sorted by pos. ----------------
// Fill like: { 0.5000, -20.0 }, { 0.6180, -6.0 }, { 0.7860, 0.0 }, ...
// Leave kCalCount = 0 to use the default curve.
inline constexpr CalPoint kCal[] = { { 0.0, 0.0 } };
inline constexpr int kCalCount = 0;

inline double curveExponent() { return std::log (1.0 / kMaxGain) / std::log (kUnityPos); }

inline double curvePosToGain (double p)
{
    if (p <= 0.0) return 0.0;
    if (p >= 1.0) return kMaxGain;
    return kMaxGain * std::pow (p, curveExponent());
}

inline double curveGainToPos (double g)
{
    if (g <= 0.0) return 0.0;
    if (g >= kMaxGain) return 1.0;
    return std::pow (g / kMaxGain, 1.0 / curveExponent());
}

inline double gainToDb (double g) { return g > 0.0 ? 20.0 * std::log10 (g) : -1000.0; }
inline double dbToGain (double db) { return db <= kSilenceDb ? 0.0 : std::pow (10.0, db / 20.0); }

inline double posToGain (double p)
{
    if (kCalCount >= 2 && p >= kCal[0].pos && p <= kCal[kCalCount - 1].pos)
    {
        for (int i = 0; i < kCalCount - 1; ++i)
            if (p <= kCal[i + 1].pos)
            {
                const auto& a = kCal[i];
                const auto& b = kCal[i + 1];
                const double t = (b.pos > a.pos) ? (p - a.pos) / (b.pos - a.pos) : 0.0;
                return dbToGain (a.db + t * (b.db - a.db));
            }
    }
    return curvePosToGain (p);
}

inline double gainToPos (double g)
{
    if (kCalCount >= 2 && g > 0.0)
    {
        const double db = gainToDb (g);
        if (db >= kCal[0].db && db <= kCal[kCalCount - 1].db)
            for (int i = 0; i < kCalCount - 1; ++i)
                if (db <= kCal[i + 1].db)
                {
                    const auto& a = kCal[i];
                    const auto& b = kCal[i + 1];
                    const double t = (b.db > a.db) ? (db - a.db) / (b.db - a.db) : 0.0;
                    return a.pos + t * (b.pos - a.pos);
                }
    }
    return curveGainToPos (g);
}

inline double posToDb (double p) { return gainToDb (posToGain (p)); }
inline double dbToPos (double db) { return gainToPos (dbToGain (db)); }

// Exact unity position, so 0 dB is a true 1.0 multiplier (bit-exact pass-through).
inline double unityPos() { return gainToPos (1.0); }
} // namespace defara
