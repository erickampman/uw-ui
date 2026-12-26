// KnobLaw.hpp — a knob's travel: position 0..1 to and from a value in real units. Linear or
// logarithmic, optionally in whole steps, optionally with a neutral value ("origin") held at the
// top of the knob. And ScrollSteps, the wheel for a knob in whole steps. No DGL, so both can be
// tested alone.

#pragma once

#include <cmath>

// Hidden: plugins with different versions of this can share a host.
namespace uw { namespace ui __attribute__((visibility("hidden"))) {

class KnobLaw
{
public:
    void setRange(float min, float max, bool logarithmic)
    {
        fMin = min;
        fMax = max;
        // A log law needs a positive minimum: log(v/min) and pow(max/min, x) are undefined at 0.
        fLog = logarithmic && min > 0.0f && max > 0.0f;
        fHasOrigin = false;
    }
    void setInteger(bool integer) { fInteger = integer; }
    bool isInteger() const { return fInteger; }
    // How many whole steps the range has (Octaves 0..4: 4); 0 for a continuous one.
    int steps() const { return fInteger && fMax > fMin ? static_cast<int>(std::lround(fMax - fMin)) : 0; }
    float minimum() const { return fMin; }

    // Put `v` at the top of the knob: each half of the travel covers its own side of it. Ignored if
    // it's at or outside an end of the range.
    void setOrigin(float v)
    {
        fHasOrigin = false;
        fOriginAt  = toNormalized(v);
        fHasOrigin = fOriginAt > 0.0f && fOriginAt < 1.0f;
    }
    bool hasOrigin() const { return fHasOrigin; }

    float toReal(float at) const
    {
        at = at < 0.0f ? 0.0f : (at > 1.0f ? 1.0f : at);
        if (fHasOrigin)
            at = at < 0.5f ? at * 2.0f * fOriginAt : fOriginAt + (at - 0.5f) * 2.0f * (1.0f - fOriginAt);
        const float v = fLog ? fMin * std::pow(fMax / fMin, at) : fMin + at * (fMax - fMin);
        return fInteger ? std::round(v) : v;
    }
    float toNormalized(float v) const
    {
        if (!(fMax > fMin)) return 0.0f;
        v = v < fMin ? fMin : (v > fMax ? fMax : v);
        const float at = fLog ? std::log(v / fMin) / std::log(fMax / fMin) : (v - fMin) / (fMax - fMin);
        if (!fHasOrigin) return at;
        return at < fOriginAt ? 0.5f * at / fOriginAt : 0.5f + 0.5f * (at - fOriginAt) / (1.0f - fOriginAt);
    }

    // Where the value `at` gives is: `at` itself, or for whole steps the nearest step's position.
    float snapped(float at) const { return fInteger ? toNormalized(toReal(at)) : at; }

private:
    float fMin = 0.0f, fMax = 1.0f;
    float fOriginAt = 0.0f;   // the origin's place in the range, 0..1
    bool  fLog = false, fInteger = false, fHasOrigin = false;
};

// Scroll events to whole steps. A wheel's click is one step, whatever size the system gives it (macOS
// makes slow clicks as small as 0.1 of a line). A trackpad sends many small events close together:
// after the first, those add up, a step a line.
class ScrollSteps
{
public:
    // The step this event makes: -1, 0 or 1. `lines` is its distance, up positive.
    int add(double lines, unsigned timeMs)
    {
        if (lines == 0.0) return 0;
        const int  direction = lines > 0.0 ? 1 : -1;
        const bool newMove   = direction != fDirection || timeMs - fLastMs > kPauseMs;
        fDirection = direction;
        fLastMs    = timeMs;
        fSum       = newMove ? 0.0 : fSum + std::fabs(lines);
        if (!newMove && fSum < 0.999) return 0;   // ten of 0.1 sum to just under 1
        fSum = 0.0;
        return direction;
    }

private:
    static constexpr unsigned kPauseMs = 40;   // longer than a trackpad leaves between events
    double   fSum = 0.0;                       // lines since the last step
    unsigned fLastMs = 0;
    int      fDirection = 0;
};

}} // namespace uw::ui
