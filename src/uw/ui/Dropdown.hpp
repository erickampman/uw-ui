// Dropdown.hpp — a reusable labelled dropdown/combo control for DPF NanoVG UIs. It draws a
// caption + a box showing the current choice + a chevron; clicking asks the host UI to open a
// PopupMenu (the UI owns the menu so it can draw over every other panel). Identify the bound
// parameter with Widget::setId(); the UI writes the chosen index back via setIndex().

#pragma once

#include "NanoVG.hpp"

#include "Theme.hpp"

#include <string>
#include <vector>

START_NAMESPACE_DGL

class Dropdown : public NanoSubWidget
{
public:
    class Callback
    {
    public:
        virtual ~Callback() {}
        virtual void dropdownClicked(Dropdown* dropdown) = 0;
    };

    explicit Dropdown(Widget* parent, Callback* callback)
        : NanoSubWidget(parent), fCallback(callback)
    {
        fHasFont = loadSharedResources();
    }

    void setLabel(const std::string& label)          { fLabel = label; }
    // Text shown when there is no valid selection (fIndex out of range) — e.g. the preset box
    // before any preset is chosen. Empty by default, so ordinary dropdowns render nothing.
    void setPlaceholder(const std::string& p)        { fPlaceholder = p; }
    void setChoices(const std::vector<std::string>& c){ fChoices = c; }
    void setIndex(int i)                              { fIndex = i; repaint(); }
    // a disabled menu is dimmed and ignores clicks (its setting is unused just now).
    void setEnabled(bool e)                           { if (fEnabled != e) { fEnabled = e; repaint(); } }
    // Scales font size AND the label/box geometry together — scaling font alone (without the
    // box it sits in) is what causes text to overflow into neighbouring widgets.
    void setUiScale(float s)
    {
        fUiScale = s;
        fBoxH   = static_cast<int>(26 * s);
        fInset  = static_cast<int>(5 * s);   // small gap so the box nearly fills its cell
        fLabelH = fCompact ? 0 : static_cast<int>(16 * s);
    }
    // no caption band, for a table's cells (the row and column name it).
    void setCompact(bool c) { fCompact = c; setUiScale(fUiScale); }

    int index() const { return fIndex; }
    const std::vector<std::string>& choices() const { return fChoices; }

    // The box rectangle in window-absolute coords, so the UI can position the popup below it.
    void boxRect(int& x, int& y, int& w, int& h) const
    {
        x = getAbsoluteX() + fInset;
        y = getAbsoluteY() + boxTop();
        w = static_cast<int>(getWidth()) - 2 * fInset;
        h = fBoxH;
    }

protected:
    void onNanoDisplay() override
    {
        const float w  = getWidth();
        const float bx = fInset, bw = w - 2 * fInset, by = boxTop(), bh = fBoxH;

        if (fHasFont) fontFace(NANOVG_DEJAVU_SANS_TTF);
        if (fHasFont && !fLabel.empty())   // a compact menu has none
        {
            // Label sits in the reserved band above the box (always inside bounds).
            textAlign(ALIGN_CENTER | ALIGN_TOP);
            // A long label shrinks, leaving a gap to the next control's (cells abut).
            fitFont(*this, fLabel.c_str(), 13.0f * fUiScale, w - 8.0f * fUiScale);
            fillColor(uicolour::caption());
            text(w * 0.5f, by - fLabelH + 1.0f, fLabel.c_str(), nullptr);
        }

        beginPath(); roundedRect(bx, by, bw, bh, 4.0f);
        fillColor(uicolour::box()); fill();
        strokeColor(uicolour::boxBorder()); strokeWidth(1.0f); stroke();

        if (fHasFont && fIndex >= 0 && fIndex < static_cast<int>(fChoices.size()))
        {
            textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
            // A choice wider than the box (beside its chevron) shrinks to fit.
            fitFont(*this, fChoices[fIndex].c_str(), 13.0f * fUiScale, bw - 27.0f * fUiScale);
            fillColor(fEnabled ? uicolour::text() : Color(110, 115, 122));
            text(bx + 8.0f * fUiScale, by + bh * 0.5f, fChoices[fIndex].c_str(), nullptr);
        }
        else if (fHasFont && !fPlaceholder.empty())
        {
            // No valid selection: dim placeholder so the box never implies a preset is loaded.
            textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
            fontSize(13.0f * fUiScale);
            fillColor(Color(120, 126, 134));
            text(bx + 8.0f * fUiScale, by + bh * 0.5f, fPlaceholder.c_str(), nullptr);
        }

        // chevron
        const float u = fUiScale, cx = bx + bw - 12.0f * u, cy = by + bh * 0.5f;
        beginPath(); moveTo(cx - 4 * u, cy - 2 * u); lineTo(cx + 4 * u, cy - 2 * u); lineTo(cx, cy + 3 * u); closePath();
        fillColor(fEnabled ? Color(150, 160, 172) : Color(90, 95, 102)); fill();
    }

    bool onMouse(const MouseEvent& ev) override
    {
        // DPF offers every sibling this event regardless of position — only claim our own area.
        if (ev.button != 1 || !ev.press || !fEnabled)
            return false;
        if (ev.pos.getX() < 0 || ev.pos.getX() >= getWidth()
            || ev.pos.getY() < 0 || ev.pos.getY() >= getHeight())
            return false;
        fCallback->dropdownClicked(this);
        return true;
    }

private:
    // Reserve kLabelH at the top for the caption; centre the label+box pair, clamped so a short
    // widget keeps the label inside its bounds.
    float boxTop() const
    {
        const float rem = getHeight() - (fLabelH + fBoxH);
        return (rem > 0.0f ? rem * 0.5f : 0.0f) + fLabelH;
    }

    Callback*                fCallback;
    bool                     fEnabled = true;
    std::string              fLabel;
    std::string              fPlaceholder;
    std::vector<std::string> fChoices;
    int                      fIndex = 0;
    bool                     fHasFont = false;
    bool                     fCompact = false;
    float                    fUiScale = 1.0f;

    int fBoxH = 26, fInset = 5, fLabelH = 16;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Dropdown)
};

END_NAMESPACE_DGL

