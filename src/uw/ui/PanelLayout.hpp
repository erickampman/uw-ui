// PanelLayout.hpp — where a GroupBox's controls go: cells flowed into rows, or an explicit grid.
// No DGL, so it can be tested alone.

#pragma once

#include <algorithm>
#include <vector>

// Hidden: plugins with different versions of this can share a host.
namespace uw { namespace ui __attribute__((visibility("hidden"))) {

struct Cell { int x = 0, y = 0, w = 0, h = 0; };

// Cells left to right, `columns` to a row (0: all in one row). widths[i] is how many columns cell i
// takes; one that doesn't fit the rest of its row starts the next.
inline std::vector<Cell> flowCells(const Cell& area, const std::vector<int>& widths, int columns)
{
    std::vector<Cell> cells(widths.size());
    int total = 0;
    for (int w : widths) total += std::max(1, w);
    const int cols = columns > 0 ? columns : std::max(1, total);

    std::vector<int> row(widths.size()), col(widths.size());
    int r = 0, c = 0;
    for (size_t i = 0; i < widths.size(); ++i)
    {
        const int span = std::min(cols, std::max(1, widths[i]));
        if (c > 0 && c + span > cols) { ++r; c = 0; }
        row[i] = r;
        col[i] = c;
        c += span;
    }
    for (size_t i = 0; i < widths.size(); ++i)
    {
        const int span = std::min(cols, std::max(1, widths[i]));
        const int x0 = area.w * col[i] / cols, x1 = area.w * (col[i] + span) / cols;
        const int y0 = area.h * row[i] / (r + 1), y1 = area.h * (row[i] + 1) / (r + 1);
        cells[i] = { area.x + x0, area.y + y0, x1 - x0, y1 - y0 };
    }
    return cells;
}

// The left edges of `columns` columns across `width`, and the right edge: equal, or in proportion
// to `weights` when there's one for each.
inline std::vector<int> columnEdges(int width, int columns, const std::vector<int>& weights)
{
    std::vector<int> edges(static_cast<size_t>(std::max(0, columns)) + 1, 0);
    int total = 0;
    for (int w : weights) total += w;
    const bool weighted = static_cast<int>(weights.size()) == columns && total > 0;
    int sum = 0;
    for (int c = 0; c < columns; ++c)
    {
        sum += weighted ? weights[static_cast<size_t>(c)] : 1;
        edges[static_cast<size_t>(c) + 1] = width * sum / (weighted ? total : columns);
    }
    return edges;
}

}} // namespace uw::ui
