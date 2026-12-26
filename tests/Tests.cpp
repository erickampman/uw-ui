// The knob's law, its wheel in whole steps, and the panel's layout: the parts of uw-ui that need no DGL.

#include "uw/ui/KnobLaw.hpp"
#include "uw/ui/PanelLayout.hpp"

#include <cstdio>
#include <utility>

using namespace uw::ui;

static int gFailed = 0;
#define CHECK(x) do { if (!(x)) { ++gFailed; std::printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

static void checkLaw(const KnobLaw& law, float min, float max)
{
    CHECK(std::fabs(law.toReal(0.0f) - min) <= 1e-5f * (max - min));
    CHECK(std::fabs(law.toReal(1.0f) - max) <= 1e-5f * (max - min));
    float last = -1.0f;
    for (int i = 0; i <= 1000; ++i)
    {
        const float at = i / 1000.0f, v = law.toReal(at);
        CHECK(std::fabs(law.toNormalized(v) - at) < 1e-4f);
        CHECK(i == 0 || v > last);
        last = v;
    }
}

static void testLaw()
{
    KnobLaw law;
    law.setRange(-4.0f, 4.0f, false);
    checkLaw(law, -4.0f, 4.0f);
    law.setOrigin(0.0f);
    CHECK(law.hasOrigin() && law.toNormalized(0.0f) == 0.5f && law.toReal(0.5f) == 0.0f);
    CHECK(std::fabs(law.toReal(0.75f) - 2.0f) < 1e-6f);   // mid-range: the travel is unchanged
    checkLaw(law, -4.0f, 4.0f);

    law.setRange(0.0f, 19.0f, false);                     // StruckSynth's Stretch
    law.setOrigin(9.0f);
    CHECK(law.toNormalized(9.0f) == 0.5f && std::fabs(law.toReal(0.5f) - 9.0f) < 1e-5f);
    checkLaw(law, 0.0f, 19.0f);

    law.setRange(0.0001f, 2.0f, true);
    checkLaw(law, 0.0001f, 2.0f);
    CHECK(!law.hasOrigin());                              // a new range has none
    law.setRange(0.5f, 16.0f, true);
    law.setOrigin(1.0f);
    CHECK(std::fabs(law.toNormalized(1.0f) - 0.5f) < 1e-6f);
    checkLaw(law, 0.5f, 16.0f);

    law.setRange(0.0f, 2.0f, true);                       // log from 0 falls back to linear
    CHECK(law.toReal(0.5f) == 1.0f);
    law.setOrigin(0.0f);                                  // at an end: nothing to centre
    CHECK(!law.hasOrigin());

    law.setRange(0.0f, 10.0f, false);
    law.setInteger(true);
    CHECK(law.toReal(0.44f) == 4.0f && law.toReal(0.46f) == 5.0f);
    law.setRange(3.0f, 3.0f, false);
    CHECK(law.toNormalized(3.0f) == 0.0f);
}

static void testSteps()
{
    KnobLaw law;
    law.setRange(0.0f, 4.0f, false);                      // NoteGran's Octaves
    CHECK(law.steps() == 0 && law.snapped(0.3f) == 0.3f); // continuous: as it is
    law.setInteger(true);
    CHECK(law.steps() == 4);
    CHECK(law.snapped(0.10f) == 0.0f && law.snapped(0.15f) == 0.25f && law.snapped(0.9f) == 1.0f);

    law.setRange(-2.0f, 2.0f, false);                     // its Octave, 0 at the top
    law.setOrigin(0.0f);
    CHECK(law.steps() == 4 && law.snapped(0.45f) == 0.5f && law.snapped(0.3f) == 0.25f);

    // Every step is reachable from its neighbour, up and down, and survives the trip to a position.
    for (const auto& r : { std::pair<float, float>{ 1.0f, 96.0f }, { 0.0f, 9999.0f }, { -24.0f, 24.0f } })
    {
        law.setRange(r.first, r.second, false);
        for (float v = r.first; v <= r.second; v += 1.0f)
            CHECK(law.toReal(law.toNormalized(v)) == v && law.snapped(law.toNormalized(v)) == law.toNormalized(v));
        CHECK(law.toReal(law.toNormalized(r.second + 1.0f)) == r.second);
        CHECK(law.toReal(law.toNormalized(r.first - 1.0f)) == r.first);
    }
}

static void testScroll()
{
    ScrollSteps wheel;                                    // clicks: a step each, whatever their size
    CHECK(wheel.add(1.0, 1000) == 1 && wheel.add(0.1, 1100) == 1 && wheel.add(-0.1, 1200) == -1);
    CHECK(wheel.add(3.0, 1210) == 1);                     // turned round at once
    CHECK(wheel.add(1.0, 1215) == 1 && wheel.add(2.0, 1220) == 1);   // fast clicks
    CHECK(wheel.add(0.0, 1300) == 0);

    ScrollSteps pad;                                      // a swipe: one at once, then one a line
    int steps = 0;
    for (unsigned i = 0; i < 41; ++i) steps += pad.add(0.125, 5000 + 8 * i);
    CHECK(steps == 1 + 5);

    ScrollSteps slow;                                     // tenths, which don't add up exactly
    steps = 0;
    for (unsigned i = 0; i < 41; ++i) steps += slow.add(-0.1, 5000 + 8 * i);
    CHECK(steps == -(1 + 4));
}

static void testFlow()
{
    const Cell area { 10, 20, 300, 100 };
    auto c = flowCells(area, { 1, 1, 1 }, 0);
    CHECK(c.size() == 3 && c[0].x == 10 && c[1].x == 110 && c[2].x == 210 && c[2].w == 100 && c[1].h == 100);

    c = flowCells(area, { 1, 1, 1, 1, 1 }, 3);            // wraps: 3 + 2
    CHECK(c[3].x == 10 && c[3].y == 70 && c[4].x == 110 && c[0].h == 50);

    c = flowCells(area, { 1, 2, 2, 1 }, 3);               // a wide one that doesn't fit starts a row
    CHECK(c[1].x == 110 && c[1].w == 200 && c[2].x == 10 && c[2].y == 70 && c[3].x == 210);

    c = flowCells({ 0, 0, 100, 10 }, { 1, 1, 1 }, 0);     // no gap or overlap from rounding
    CHECK(c[0].w + c[1].w + c[2].w == 100 && c[1].x == c[0].w);

    c = flowCells(area, { 9 }, 3);                        // wider than the panel: the whole row
    CHECK(c[0].w == 300 && c[0].h == 100);
    CHECK(flowCells(area, {}, 0).empty());
}

static void testColumns()
{
    CHECK((columnEdges(300, 3, {}) == std::vector<int>{ 0, 100, 200, 300 }));
    CHECK((columnEdges(300, 2, { 2, 1 }) == std::vector<int>{ 0, 200, 300 }));
    CHECK((columnEdges(300, 2, { 1, 2, 3 }) == std::vector<int>{ 0, 150, 300 }));   // wrong count: equal
}

int main()
{
    testLaw();
    testSteps();
    testScroll();
    testFlow();
    testColumns();
    std::printf(gFailed ? "%d failed\n" : "all passed\n", gFailed);
    return gFailed != 0;
}
