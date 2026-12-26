// Knob.hpp — a labelled rotary knob: caption, flat cap with a pointer, value ring, value box.
//
//   auto k = std::make_unique<Knob>(parent, callback);
//   k->setId(paramIndex);                             // so the callback knows which control it was
//   k->setLabel("Attack");
//   k->setAccentColor(section);
//   k->configure(0.001f, 10.0f, /*logarithmic=*/true, /*default=*/0.01f);
//   k->setOrigin(0.0f);                               // only if the range has a neutral value
//   k->setFormatter([](float v) { return ...; });
//   k->setRealValue(0.01f);
//
// Drag up or down; Control or Command makes it ten times finer; the wheel steps; Shift-click or
// double-click goes back to the default.
//
// With setInteger(true) the pointer clicks from step to step, a click of the wheel is one step, and a
// short range has a tick at each.
//
// Options, off unless set: setTypedEntry(), a click on the value box to type one (Enter sets it,
// Escape doesn't); setShiftFine(), Shift for the fine drag instead of the reset; setResettable(false),
// for a control that doesn't know its default.
//
// DPF's KnobEventHandler does the mouse, always in a linear 0..1, and KnobLaw maps that to real
// units. DPF's own log scale is broken (it re-applies logscale() to its accumulator on every motion
// event, pinning wide ranges near the minimum), and this way every knob has the same travel.
//
// The form and the cap's colour are the theme's (Theme.hpp).

#pragma once

#include "NanoVG.hpp"
#include "EventHandlers.hpp"

#include "KnobLaw.hpp"
#include "Theme.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>

START_NAMESPACE_DGL

class Knob : public NanoSubWidget,
             public KnobEventHandler,
             private KnobEventHandler::Callback
{
public:
    // Values are in real units; Widget::getId() says which knob.
    class Callback
    {
    public:
        virtual ~Callback() {}
        virtual void knobDragStarted(Knob* knob) = 0;
        virtual void knobDragFinished(Knob* knob) = 0;
        virtual void knobValueChanged(Knob* knob, float realValue) = 0;
    };

    explicit Knob(Widget* parent, Callback* callback)
        : NanoSubWidget(parent), KnobEventHandler(this), fCallback(callback) { init(); }

    // Draws in its parent's NanoVG context instead of one of its own. For a knob made while the
    // editor is open (by a click, say): a new context can't be made outside a paint.
    struct SharedContext {};
    Knob(NanoSubWidget* parent, Callback* callback, SharedContext)
        : NanoSubWidget(parent), KnobEventHandler(this), fCallback(callback) { init(); }

    void configure(float min, float max, bool logarithmic, float def)
    {
        fLaw.setRange(min, max, logarithmic);
        fDef = def;
        KnobEventHandler::setDefault(fLaw.toNormalized(def));
    }
    // A neutral value (0 for a transpose or a modulation amount). It sits at the top of the knob
    // with a mark, and the ring fills from it instead of from the minimum. Call after configure()
    // and before setRealValue().
    void setOrigin(float v)
    {
        fLaw.setOrigin(v);
        KnobEventHandler::setDefault(fLaw.toNormalized(fDef));
        repaint();
    }
    // The value moves in whole steps, and so does the pointer.
    void setInteger(bool integer) { fLaw.setInteger(integer); repaint(); }

    void setRealValue(float v, bool sendCallback = false)
    {
        KnobEventHandler::setValue(fLaw.toNormalized(v), sendCallback);
    }
    float getRealValue() const { return fLaw.toReal(KnobEventHandler::getValue()); }

    void setLabel(const std::string& label) { fLabel = label; }
    void setAccentColor(Color color)        { fAccent = color; }
    void setFormatter(std::function<std::string(float)> fn) { fFormat = std::move(fn); }

    void setTypedEntry(bool on) { fTypedEntry = on; if (!on) fTyping = false; }
    void setShiftFine(bool on)  { fShiftFine = on; }
    void setResettable(bool on) { fResettable = on; }

    // Disabled: greyed out, its value still shown, and no interaction.
    void setEnabled(bool e) { if (fEnabled != e) { fEnabled = e; repaint(); } }
    bool isEnabled() const  { return fEnabled; }

    // A fixed diameter (px), so knobs match whatever their cells' sizes; 0 fits the cell. The text
    // scale keeps the caption and value in proportion.
    void setDiameter(float d, float textScale = 1.0f)
    {
        fDiameter  = d;
        fTextScale = textScale < 0.6f ? 0.6f : textScale;
        repaint();
    }

protected:
    void onNanoDisplay() override
    {
        const float w = getWidth();
        const float h = getHeight();

        const float cx = w * 0.5f;
        const Placing at = placing(w, h);
        drawKnob(cx, at.centre, at.r);

        if (fHasFont)
        {
            const float real = getRealValue();
            fontFace(NANOVG_DEJAVU_SANS_TTF);

            // Cells abut, so a long caption shrinks to leave a gap.
            if (!fLabel.empty())
            {
                textAlign(ALIGN_CENTER | ALIGN_TOP);
                fitFont(*this, fLabel.c_str(), 12.0f * fTextScale, w - 4.0f * fTextScale);
                fillColor(fEnabled ? uicolour::lighter(fAccent, 0.45f) : uicolour::dimText());
                text(cx, at.top, fLabel.c_str(), nullptr);
            }

            const std::string readout = fTyping ? fTyped + "|" : fFormat ? fFormat(real) : defaultFormat(real);
            const float bw = at.boxW, bh = at.boxH, by = at.boxY;
            beginPath(); roundedRect(at.boxX, by, bw, bh, 3.0f);
            fillColor(uiTheme().well); fill();
            strokeColor(fTyping ? uicolour::lighter(fAccent, 0.2f) : uiTheme().wellBorder);
            strokeWidth(fTyping ? 1.5f : 1.0f); stroke();
            if (!readout.empty())
            {
                textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
                fitFont(*this, readout.c_str(), 11.5f * fTextScale, bw - 4.0f);
                fillColor(fEnabled ? uiTheme().wellText : uicolour::dimText());
                text(cx, by + bh * 0.5f, readout.c_str(), nullptr);
            }
        }
    }

    bool onMouse(const MouseEvent& ev) override
    {
        if (!fEnabled) return false;
        if (fTypedEntry && ev.press && ev.button == 1)
        {
            const Placing at = placing(getWidth(), getHeight());
            const double x = ev.pos.getX(), y = ev.pos.getY();
            if (x >= at.boxX && x < at.boxX + at.boxW && y >= at.boxY && y < at.boxY + at.boxH)
            {
                if (!fTyping) startTyping();
                return true;
            }
            // A click anywhere else drops what was typed, and does nothing more.
            if (fTyping) { stopTyping(); return true; }
        }
        // DPF resets on a Shift-click, and then doesn't start the drag.
        MouseEvent adjusted = ev;
        if (ev.press && (fShiftFine || !fResettable)) adjusted.mod &= ~static_cast<uint>(kModifierShift);
        return mouseEvent(adjusted);
    }
    // DGL offers the keys to every visible widget: only a knob being typed into takes them.
    bool onKeyboard(const KeyboardEvent& ev) override
    {
        if (!fTyping) return false;
        if (!ev.press) return true;
        if (ev.key == kKeyEnter) commitTyped();
        else if (ev.key == kKeyEscape) stopTyping();
        else if ((ev.key == kKeyBackspace || ev.key == kKeyDelete) && !fTyped.empty()) { fTyped.pop_back(); repaint(); }
        return true;
    }
    bool onCharacterInput(const CharacterInputEvent& ev) override
    {
        if (!fTyping) return false;
        for (const char* p = ev.string; *p != '\0'; ++p)
            if ((*p >= '0' && *p <= '9') || (*p == '-' && fTyped.empty())
                || (*p == '.' && fTyped.find('.') == std::string::npos))
                fTyped += *p;
        repaint();
        return true;
    }
    bool onScroll(const ScrollEvent& ev) override
    {
        if (!fEnabled) return false;
        if (!fLaw.isInteger()) return scrollEvent(ev);
        if (!contains(ev.pos)) return false;
        if (const int step = fScroll.add(ev.delta.getY(), ev.time))
            setRealValue(getRealValue() + static_cast<float>(step), true);   // the law keeps it in range
        return true;
    }
    bool onMotion(const MotionEvent& ev) override
    {
        if (!fEnabled) return false;
        // DPF's fine drag is Control; Command does the same. (Shift is its reset to the default.)
        MotionEvent adjusted = ev;
        if (ev.mod & kModifierSuper) adjusted.mod |= kModifierControl;
        if (fShiftFine && (ev.mod & kModifierShift))
            adjusted.mod = (adjusted.mod & ~static_cast<uint>(kModifierShift)) | kModifierControl;
        // In whole steps, only a new value goes to the callback, not every pixel of the drag.
        fDragFrom = getRealValue();
        fInMotion = true;
        const bool used = motionEvent(adjusted);
        fInMotion = false;
        return used;
    }

private:
    void init()
    {
        fHasFont = loadSharedResources();   // DPF's DejaVu Sans
        KnobEventHandler::setRange(0.0f, 1.0f);
        KnobEventHandler::setDefault(0.0f);
        setOrientation(KnobEventHandler::Vertical);
        KnobEventHandler::setCallback(this);
    }

    // Caption, knob and value as one unit, centred in the cell. For drawing and for clicks.
    struct Placing { float r, top, centre, boxX, boxY, boxW, boxH; };
    Placing placing(float w, float h) const
    {
        const float labelBand = 16.0f * fTextScale;
        const float valueBand = 18.0f * fTextScale;
        float d = fDiameter > 0.0f ? fDiameter : (h - labelBand - valueBand);
        d = std::fmax(0.0f, std::fmin(d, std::fmin(w, h - labelBand - valueBand)));
        const float r     = d * 0.5f;
        const float lift  = r * 0.18f;   // the ring is open at the bottom: the value moves up into the gap
        const float unitH = labelBand + d + valueBand - lift;
        const float top   = std::fmax(0.0f, (h - unitH) * 0.5f);
        const float boxW  = std::fmin(w - 4.0f, 64.0f * fTextScale);
        return { r, top, top + labelBand + r, (w - boxW) * 0.5f, top + labelBand + d + 1.0f - lift, boxW, valueBand - 2.0f };
    }

    void startTyping()
    {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%g", static_cast<double>(getRealValue()));
        fTyped  = buf;
        fTyping = true;
        getWindow().focus();   // or the keys go to the host (REAPER takes Backspace as "remove the FX")
        repaint();
    }
    void stopTyping() { fTyping = false; repaint(); }
    void commitTyped()
    {
        char* end = nullptr;
        const float v = std::strtof(fTyped.c_str(), &end);
        const bool number = end != fTyped.c_str();
        stopTyping();
        if (number) setAsGesture(v);
    }
    // One begin/change/end gesture for the host.
    void setAsGesture(float v)
    {
        if (fCallback) fCallback->knobDragStarted(this);
        setRealValue(v, true);
        if (fCallback) fCallback->knobDragFinished(this);
    }

    // The proportions of the two forms, as fractions of the radius.
    struct Form { float ringAt, ringWidth, cap, pointerFrom, pointerTo, pointerWidth, markFrom; };

    void drawKnob(float cx, float cy, float r)
    {
        static constexpr Form kRing { 0.91f, 0.16f, 0.70f, 0.18f, 0.64f, 0.11f, 0.80f };
        static constexpr Form kCap  { 0.95f, 0.10f, 0.76f, 0.20f, 0.62f, 0.13f, 0.88f };
        const UiTheme& theme = uiTheme();
        const bool coloured = theme.knobForm == KnobForm::ColouredCap;
        const Form& f       = coloured ? kCap : kRing;

        const Color accent  = fEnabled ? fAccent : uicolour::disabled();
        const Color track   = theme.track;
        const Color dark    = Color(16, 17, 20);
        const Color cap     = fEnabled ? theme.cap(fAccent)
                            : coloured ? accent : uicolour::withAlpha(theme.cap(fAccent), 0.55f);
        // A dark pointer on a coloured cap, a light one on a quiet cap, unless the cap's shade leaves
        // it too little contrast (3:1 is WCAG's minimum for a control's parts).
        const Color light = uicolour::pointer();
        Color pointer     = coloured ? dark : light;
        if (!fEnabled) { if (!coloured) pointer = Color(130, 134, 140); }
        else if (uicolour::contrast(cap, pointer) < 3.0f) pointer = coloured ? light : dark;

        const float value = angleFor(fLaw.snapped(getNormalizedValue()));
        const float start = angleFor(fLaw.hasOrigin() ? 0.5f : 0.0f);

        // The ring: a dark track, filled from the origin or the minimum to the value.
        lineCap(BUTT);
        strokeWidth(std::fmax(2.5f, r * f.ringWidth));
        beginPath(); arc(cx, cy, r * f.ringAt, kArcStart, kArcStart + kArcSweep, CW);
        strokeColor(track); stroke();
        const float from = std::fmin(start, value), to = std::fmax(start, value);
        if (to - from > 0.01f)
        {
            beginPath(); arc(cx, cy, r * f.ringAt, from, to, CW);
            strokeColor(accent); stroke();
        }
        // A short range's steps, as ticks outside the ring.
        if (const int steps = fLaw.steps(); steps > 0 && steps <= kMostTicks)
        {
            strokeWidth(std::fmax(1.0f, r * 0.04f));
            strokeColor(uicolour::withAlpha(uicolour::caption(), fEnabled ? 0.60f : 0.30f));
            for (int i = 0; i <= steps; ++i)
                radialLine(cx, cy, angleFor(fLaw.toNormalized(fLaw.minimum() + static_cast<float>(i))), r * 1.02f, r * 1.09f);
        }
        // The origin's mark: at that value the ring is empty, and mustn't read as "off".
        if (fLaw.hasOrigin())
        {
            strokeWidth(std::fmax(2.0f, r * 0.075f));
            strokeColor(uicolour::lighter(accent, 0.40f));
            radialLine(cx, cy, start, r * f.markFrom, r * 1.07f);
        }

        beginPath(); circle(cx, cy, r * f.cap); fillColor(cap); fill();
        lineCap(ROUND);
        strokeWidth(std::fmax(2.0f, r * f.pointerWidth));
        strokeColor(pointer);
        radialLine(cx, cy, value, r * f.pointerFrom, r * f.pointerTo);
        lineCap(BUTT);
    }

    void radialLine(float cx, float cy, float angle, float r0, float r1)
    {
        const float x = std::cos(angle), y = std::sin(angle);
        beginPath();
        moveTo(cx + x * r0, cy + y * r0);
        lineTo(cx + x * r1, cy + y * r1);
        stroke();
    }

    // KnobEventHandler::Callback: 0..1 in, real units out.
    void knobDragStarted(SubWidget*) override  { if (fCallback) fCallback->knobDragStarted(this); }
    void knobDragFinished(SubWidget*) override
    {
        // The next drag starts from the step shown.
        if (fLaw.isInteger()) KnobEventHandler::setValue(fLaw.snapped(KnobEventHandler::getValue()), false);
        if (fCallback) fCallback->knobDragFinished(this);
    }
    void knobValueChanged(SubWidget*, float at) override
    {
        const float v = fLaw.toReal(at);
        const bool same = fInMotion && fLaw.isInteger() && v == fDragFrom;
        if (fCallback && !same) fCallback->knobValueChanged(this, v);
        repaint();
    }
    void knobDoubleClicked(SubWidget*) override { if (fCallback && fResettable) setAsGesture(fDef); }

    static constexpr float kArcStart = 0.75f * 3.14159265358979f;   // 135°, down and to the left
    static constexpr float kArcSweep = 1.50f * 3.14159265358979f;   // 270°, open at the bottom
    static float angleFor(float at) { return kArcStart + at * kArcSweep; }

    static std::string defaultFormat(float v)
    {
        char buf[24];
        std::snprintf(buf, sizeof(buf), "%.2f", v);
        return buf;
    }

    static constexpr int kMostTicks = 20;   // more would run together

    Callback*                         fCallback;
    uw::ui::KnobLaw                   fLaw;
    uw::ui::ScrollSteps               fScroll;
    float                             fDragFrom = 0.0f;    // the value before this drag event
    bool                              fInMotion = false;   // inside a drag event
    float                             fDef = 0.0f;
    std::string                       fLabel;
    std::function<std::string(float)> fFormat;
    Color                             fAccent { 79, 208, 224 };
    bool                              fHasFont = false;
    bool                              fEnabled = true;
    bool                              fTypedEntry = false;
    bool                              fShiftFine = false;
    bool                              fResettable = true;
    bool                              fTyping = false;
    std::string                       fTyped;
    float                             fDiameter = 0.0f;   // 0: fit the cell
    float                             fTextScale = 1.0f;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Knob)
};

END_NAMESPACE_DGL
