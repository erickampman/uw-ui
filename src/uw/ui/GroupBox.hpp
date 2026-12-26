// GroupBox.hpp — a titled panel that holds controls and lays them out below its title.
//
// Parent the controls to the box, register them, size and place the box, then call relayout().
// Positions in DGL are window-absolute, so relayout() works from the box's own absolute position.
//
// Two ways to register them:
//
//   Flowed, in the order given: addControl(c), or addControl(c, cells) for a wide one. One row,
//   unless setColumns() or setRows() wraps it. stackUnder() puts two short controls in one cell;
//   arrange() gives the whole order at once, with empty cells.
//
//   On a grid: setGrid(rows, columns), then addControl(c, row, column, rowSpan), with optional
//   column weights and row captions (which take a gutter on the left).
//
// Or place them by hand inside contentBounds().

#pragma once

#include "NanoVG.hpp"

#include "PanelLayout.hpp"
#include "Theme.hpp"

#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>

START_NAMESPACE_DGL

class GroupBox : public NanoSubWidget
{
public:
    explicit GroupBox(Widget* parent) : NanoSubWidget(parent) { fHasFont = loadSharedResources(); }

    void setTitle(const std::string& title) { fTitle = title; }
    void setAccentColor(Color color)        { fAccent = color; }
    // The title strip and padding scale with the text.
    void setUiScale(float s)
    {
        fUiScale     = s;
        fPadding     = static_cast<int>(10 * s);
        fTitleHeight = static_cast<int>(28 * s);
    }

    /* -- flowed ----------------------------------------------------------- */

    void addControl(SubWidget* control, int cells = 1) { fFlow.push_back({ { control }, std::max(1, cells) }); }
    void setColumns(int columns) { fColumns = columns; fRows = 1; }   // 0: one row
    void setRows(int rows)       { fRows = std::max(1, rows); fColumns = 0; }
    // Moves `below` into `above`'s cell, under it; they share its height.
    void stackUnder(SubWidget* above, SubWidget* below)
    {
        for (auto it = fFlow.begin(); it != fFlow.end(); ++it)
            if (it->controls.size() == 1 && it->controls.front() == below) { fFlow.erase(it); break; }
        for (auto& cell : fFlow)
            if (std::find(cell.controls.begin(), cell.controls.end(), above) != cell.controls.end())
            {
                cell.controls.push_back(below);
                return;
            }
    }
    // Replaces the cells: one control each, in this order; nullptr leaves one empty.
    void arrange(std::initializer_list<SubWidget*> order)
    {
        fFlow.clear();
        for (SubWidget* c : order)
            fFlow.push_back({ c != nullptr ? std::vector<SubWidget*>{ c } : std::vector<SubWidget*>{}, 1 });
    }

    int controlCount() const
    {
        size_t n = fGrid.size();
        for (const auto& cell : fFlow) n += cell.controls.size();
        return static_cast<int>(n);
    }
    // The flowed layout's width in cells.
    int columnCount() const
    {
        if (fColumns > 0) return fColumns;
        int total = 0;
        for (const auto& cell : fFlow) total += cell.cells;
        return std::max(1, (total + fRows - 1) / fRows);
    }

    /* -- on a grid -------------------------------------------------------- */

    void setGrid(int rows, int columns) { fGridRows = rows; fGridColumns = columns; }
    // Column widths in proportion, one per column; empty for equal ones.
    void setColumnWeights(const std::vector<int>& weights) { fWeights = weights; }
    void addControl(SubWidget* control, int row, int column, int rowSpan = 1)
    {
        fGrid.push_back({ control, row, column, std::max(1, rowSpan) });
    }
    // With a caption on any row, every row's controls start right of the gutter, so they line up.
    void setRowLabel(int row, const std::string& text)
    {
        if (row < 0) return;
        if (static_cast<size_t>(row) >= fRowLabels.size()) fRowLabels.resize(static_cast<size_t>(row) + 1);
        fRowLabels[static_cast<size_t>(row)] = text;
    }

    /* -- layout ----------------------------------------------------------- */

    // The space for controls (window-absolute): below the title, inside the padding.
    void contentBounds(int& x, int& y, int& w, int& h) const
    {
        x = getAbsoluteX() + fPadding;
        y = getAbsoluteY() + fTitleHeight;
        w = static_cast<int>(getWidth())  - 2 * fPadding;
        h = static_cast<int>(getHeight()) - fTitleHeight - fPadding;
    }
    // Draws a rim in the section colour round a child set into the panel (an IFS pad). Window-absolute.
    void setWell(int x, int y, int w, int h)
    {
        fWell = { x - getAbsoluteX(), y - getAbsoluteY(), w, h };
    }

    void relayout()
    {
        uw::ui::Cell area;
        contentBounds(area.x, area.y, area.w, area.h);
        if (area.w <= 0 || area.h <= 0) return;

        std::vector<int> widths;
        for (const auto& cell : fFlow) widths.push_back(cell.cells);
        const auto cells = uw::ui::flowCells(area, widths, columnCount());
        for (size_t i = 0; i < fFlow.size(); ++i)
        {
            const int n = static_cast<int>(fFlow[i].controls.size());
            for (int j = 0; j < n; ++j)
                put(fFlow[i].controls[static_cast<size_t>(j)],
                    { cells[i].x, cells[i].y + j * (cells[i].h / n), cells[i].w, cells[i].h / n });
        }

        if (fGridRows <= 0 || fGridColumns <= 0) return;
        const int gutter = gutterWidth();
        const int rowH   = area.h / fGridRows;
        if (area.w - gutter <= 0 || rowH <= 0) return;
        const auto edges = uw::ui::columnEdges(area.w - gutter, fGridColumns, fWeights);
        for (const GridControl& c : fGrid)
        {
            if (c.control == nullptr || c.column < 0 || c.column >= fGridColumns) continue;
            const int x0 = edges[static_cast<size_t>(c.column)], x1 = edges[static_cast<size_t>(c.column) + 1];
            if (x1 > x0) put(c.control, { area.x + gutter + x0, area.y + c.row * rowH, x1 - x0, c.span * rowH });
        }
    }

protected:
    void onNanoDisplay() override
    {
        const float w = getWidth(), h = getHeight();

        beginPath(); roundedRect(1.5f, 1.5f, w - 3.0f, h - 3.0f, 8.0f);
        fillColor(uiTheme().panel); fill();
        strokeColor(uiTheme().panelBorder); strokeWidth(1.5f); stroke();

        if (fWell.w > 0 && fWell.h > 0)
        {
            beginPath(); roundedRect(fWell.x - 1.5f, fWell.y - 1.5f, fWell.w + 3.0f, fWell.h + 3.0f, 6.5f);
            strokeColor(uicolour::withAlpha(fAccent, 0.6f)); strokeWidth(1.5f); stroke();
        }

        if (!fHasFont) return;
        fontFace(NANOVG_DEJAVU_SANS_TTF);
        if (!fTitle.empty())
        {
            textAlign(ALIGN_LEFT | ALIGN_MIDDLE);
            fontSize(13.0f * fUiScale);
            fillColor(fAccent);
            text(12.0f * fUiScale, fTitleHeight * 0.5f + 3.0f, fTitle.c_str(), nullptr);
        }

        const int gutter = gutterWidth();
        if (gutter == 0 || fGridRows <= 0) return;
        const int rowH = (static_cast<int>(h) - fTitleHeight - fPadding) / fGridRows;
        textAlign(ALIGN_CENTER | ALIGN_MIDDLE);
        fontSize(12.0f * fUiScale);
        fillColor(Color(146, 150, 158));
        for (int row = 0; row < static_cast<int>(fRowLabels.size()) && row < fGridRows; ++row)
            if (const std::string& label = fRowLabels[static_cast<size_t>(row)]; !label.empty())
                text(fPadding + gutter / 2, fTitleHeight + row * rowH + rowH / 2, label.c_str(), nullptr);
    }

private:
    struct FlowCell    { std::vector<SubWidget*> controls; int cells; };
    struct GridControl { SubWidget* control; int row, column, span; };

    static void put(SubWidget* control, const uw::ui::Cell& c)
    {
        control->setSize(static_cast<uint>(std::max(0, c.w)), static_cast<uint>(std::max(0, c.h)));
        control->setAbsolutePos(c.x, c.y);
    }
    int gutterWidth() const
    {
        for (const std::string& label : fRowLabels)
            if (!label.empty()) return static_cast<int>(40.0f * fUiScale);
        return 0;
    }

    std::vector<FlowCell>    fFlow;
    std::vector<GridControl> fGrid;
    std::vector<std::string> fRowLabels;
    std::vector<int>         fWeights;
    int                      fColumns = 0, fRows = 1;
    int                      fGridRows = 0, fGridColumns = 0;
    uw::ui::Cell             fWell;
    std::string              fTitle;
    Color                    fAccent { 150, 200, 210 };
    bool                     fHasFont = false;
    float                    fUiScale = 1.0f;
    int                      fPadding = 10, fTitleHeight = 28;

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GroupBox)
};

END_NAMESPACE_DGL
