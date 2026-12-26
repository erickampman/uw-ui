// The knob's law and the panel's layout, the parts of uw-ui that need no DGL.

#include "uw/ui/KnobLaw.hpp"
#include "uw/ui/PanelLayout.hpp"

#include <cstdio>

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
    testFlow();
    testColumns();
    std::printf(gFailed ? "%d failed\n" : "all passed\n", gFailed);
    return gFailed != 0;
}
