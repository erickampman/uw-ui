// Theme.hpp — the plugin's look, read by every widget here. One per plugin: DGL_NAMESPACE is the
// plugin's own, so plugins in one host don't share it. Set it before making any widget:
//
//   uiTheme().panel       = Color(42, 34, 26);
//   uiTheme().panelBorder = Color(74, 62, 48);
//
// The knobs' form and cap colour come from the build (UW_UI_KNOBS, UW_UI_CAPS and
// UW_UI_CAP_SHADE, CMakeLists.txt).

#pragma once

#include "NanoVG.hpp"

#include <cmath>

#ifndef UW_UI_KNOBS_CAP
# define UW_UI_KNOBS_CAP 0
#endif
#ifndef UW_UI_CAPS_NEUTRAL
# define UW_UI_CAPS_NEUTRAL 0
#endif
#ifndef UW_UI_CAP_SHADE
# define UW_UI_CAP_SHADE -15
#endif

START_NAMESPACE_DGL

enum class KnobForm {
    Ring,         // a quiet cap, and a ring in the section colour
    ColouredCap,  // the cap in the section colour, and a thinner ring
};
enum class CapColour {
    FromPanel,    // the panel's colour, lightened
    Neutral,      // UiTheme::neutralCap
};

struct UiTheme
{
    Color panel       { 40, 43, 50 };   // GroupBox's fill
    Color panelBorder { 62, 67, 77 };

    // A knob's value box and its ring's track. An editor with a light side sets these too, and
    // repaints; the knob's pointer turns dark by itself on a light cap.
    Color well       { 20, 22, 27 };
    Color wellBorder { 46, 50, 58 };
    Color wellText   { 226, 230, 236 };
    Color track      { 16, 17, 20 };

    KnobForm  knobForm  = UW_UI_KNOBS_CAP ? KnobForm::ColouredCap : KnobForm::Ring;
    CapColour capColour = UW_UI_CAPS_NEUTRAL ? CapColour::Neutral : CapColour::FromPanel;   // for Ring
    Color     neutralCap { 66, 68, 73 };
    float     capShade = (UW_UI_CAP_SHADE) / 100.0f;   // either form: -0.15 is 15% darker, 0.15 lighter

    float curveWidth = 2.0f;            // an envelope's line, in points: widgets scale it

    Color cap(Color section) const
    {
        const Color c = knobForm == KnobForm::ColouredCap ? section : ringCap();
        const auto shade = [this](float v) { return std::fmin(1.0f, v * (1.0f + capShade)); };
        return Color(shade(c.red), shade(c.green), shade(c.blue));
    }
    // Ring's cap, before the shade: near enough to the panel to sit back in it, light enough to be seen on it.
    Color ringCap() const
    {
        if (capColour == CapColour::Neutral) return neutralCap;
        const auto lift = [](float c) { return std::fmin(1.0f, c * 1.25f + 15.0f / 255.0f); };
        return Color(lift(panel.red), lift(panel.green), lift(panel.blue));
    }
};

inline UiTheme& uiTheme()
{
    static UiTheme theme;
    return theme;
}

// The greys every plugin shares.
namespace uicolour {
inline Color well()       { return Color(20, 22, 27); }     // value boxes, graphs
inline Color wellBorder() { return Color(46, 50, 58); }
inline Color box()        { return Color(34, 37, 43); }     // menus, buttons
inline Color boxPressed() { return Color(48, 52, 60); }
inline Color boxBorder()  { return Color(70, 76, 86); }
inline Color text()       { return Color(226, 230, 236); }
inline Color caption()    { return Color(176, 182, 190); }
inline Color dimText()    { return Color(120, 125, 132); }
inline Color disabled()   { return Color(104, 108, 116); }
inline Color pointer()    { return Color(244, 247, 250); }

inline Color withAlpha(Color c, float a) { c.alpha = a; return c; }
inline Color lighter(Color c, float t)
{
    c.red   += (1.0f - c.red)   * t;
    c.green += (1.0f - c.green) * t;
    c.blue  += (1.0f - c.blue)  * t;
    return c;
}

// WCAG's contrast ratio, 1 to 21.
inline float contrast(Color a, Color b)
{
    const auto luminance = [](Color c) {
        const auto linear = [](float v) { return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); };
        return 0.2126f * linear(c.red) + 0.7152f * linear(c.green) + 0.0722f * linear(c.blue);
    };
    const float x = luminance(a), y = luminance(b);
    return (std::fmax(x, y) + 0.05f) / (std::fmin(x, y) + 0.05f);
}
} // namespace uicolour

// Sets the font size to `size`, or less (to 60%) so `str` fits in `width`.
inline void fitFont(NanoVG& vg, const char* str, float size, float width)
{
    vg.fontSize(size);
    if (str == nullptr || *str == '\0') return;   // DPF's NanoVG asserts on empty text
    Rectangle<float> r;
    vg.textBounds(0, 0, str, nullptr, r);
    if (r.getWidth() > width && r.getWidth() > 0.0f)
        vg.fontSize(std::fmax(size * 0.6f, size * width / r.getWidth()));
}

END_NAMESPACE_DGL
