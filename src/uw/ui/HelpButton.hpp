// HelpButton.hpp — a "?" box with a caption above it, styled like Dropdown and HeaderButton so they
// sit together in the header (the same button as the other Unlikelyware plugins). A click runs
// the caller's action (the editor opens the embedded help page in a window of its own).

#pragma once

#include "NanoVG.hpp"

#include "Theme.hpp"

#include <functional>
#include <string>

START_NAMESPACE_DGL

class HelpButton : public NanoSubWidget
{
public:
    HelpButton(Widget* parent, std::function<void()> onClick)
        : NanoSubWidget(parent), fOnClick(std::move(onClick))
    {
        fHasFont = loadSharedResources();
    }

    void setLabel(const std::string& label) { fLabel = label; }   // empty: the box alone
    void setUiScale(float s)
    {
        fUiScale = s;
        fBoxH   = static_cast<int>(26 * s);
        fLabelH = fLabel.empty() ? 0 : static_cast<int>(16 * s);   // no caption, no room for one
    }

protected:
    void onNanoDisplay() override
    {
        const float w = getWidth();
        const float by = boxTop(), bh = fBoxH, bw = bh, bx = (w - bw) * 0.5f;

        if (fHasFont && !fLabel.empty())
        {
            fontFace(NANOVG_DEJAVU_SANS_TTF);
            textAlign(ALIGN_CENTER | ALIGN_TOP);
            fontSize(13.0f * fUiScale);
            fillColor(uicolour::caption());
            text(w * 0.5f, by - fLabelH + 1.0f, fLabel.c_str(), nullptr);
        }

        beginPath(); roundedRect(bx, by, bw, bh, 4.0f);
        fillColor(fPressed ? uicolour::boxPressed() : uicolour::box()); fill();
        strokeColor(uicolour::boxBorder()); strokeWidth(1.0f); stroke();

        if (fHasFont)
        {
            fontFace(NANOVG_DEJAVU_SANS_TTF);
            textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
            fontSize(15.0f * fUiScale);
            fillColor(uicolour::text());
            text(bx + bw * 0.5f, by + bh * 0.5f, "?", nullptr);
        }
    }

    bool onMouse(const MouseEvent& ev) override
    {
        // DPF offers every sibling this event regardless of position — only claim our own area.
        if (ev.button != 1)
            return false;
        if (!ev.press)
        {
            if (!fPressed)
                return false;
            fPressed = false;
            repaint();
            return true;
        }
        if (ev.pos.getX() < 0 || ev.pos.getX() >= getWidth()
            || ev.pos.getY() < 0 || ev.pos.getY() >= getHeight())
            return false;
        fPressed = true;
        repaint();
        fOnClick();
        return true;
    }

private:
    float boxTop() const
    {
        const float rem = getHeight() - (fLabelH + fBoxH);
        return (rem > 0.0f ? rem * 0.5f : 0.0f) + fLabelH;
    }

    std::function<void()> fOnClick;
    std::string           fLabel;
    bool                  fHasFont = false;
    bool                  fPressed = false;
    float                 fUiScale = 1.0f;

    int fBoxH = 26, fLabelH = 16;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HelpButton)
};

END_NAMESPACE_DGL

