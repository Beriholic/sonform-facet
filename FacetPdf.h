#pragma once

// Vector PDF engraving for the guitar tab. Small self-contained writer: A4,
// base-14 Helvetica (no font files to ship), one content stream per page, and
// the same facet_tab::Layout the ASCII dump uses. No JUCE, no dependencies.

#include "FacetTab.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace facet_pdf
{
namespace detail
{
inline std::string num(double value)
{
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    return buffer;
}

inline std::string escapeText(const std::string& text)
{
    std::string out;
    out.reserve(text.size() + 8);
    for (const char c : text)
    {
        if (c == '(' || c == ')' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

// Helvetica digits are 0.556 em wide; that is all the tab needs to centre.
inline double textWidth(const std::string& text, double size)
{
    double total = 0.0;
    for (const char c : text)
        total += (c == '.' || c == ' ') ? 0.278 : 0.556;
    return total * size;
}

struct Canvas
{
    std::string stream;
    double width = 595.28;
    double height = 841.89;

    void text(double x, double y, const std::string& value, double size, const char* font)
    {
        if (value.empty()) return;
        stream += "BT /" + std::string(font) + " " + num(size) + " Tf 1 0 0 1 " + num(x) + " " + num(y) + " Tm ("
                  + escapeText(value) + ") Tj ET\n";
    }

    void centered(double cx, double y, const std::string& value, double size, const char* font)
    {
        text(cx - textWidth(value, size) / 2.0, y, value, size, font);
    }

    void right(double rx, double y, const std::string& value, double size, const char* font)
    {
        text(rx - textWidth(value, size), y, value, size, font);
    }

    void line(double x0, double y0, double x1, double y1, double thickness, double grey)
    {
        stream += num(grey) + " G " + num(thickness) + " w " + num(x0) + " " + num(y0) + " m " + num(x1) + " "
                  + num(y1) + " l S\n";
    }

    void rule(double x, double y, double w, double h, double grey)
    {
        stream += num(grey) + " g " + num(x) + " " + num(y) + " " + num(w) + " " + num(h) + " re f 0 G\n";
    }
};

inline std::string assemble(const std::vector<Canvas>& pages)
{
    const int pageCount = static_cast<int>(pages.size());
    const int pageFirst = 3;
    const int contentFirst = pageFirst + pageCount;
    const int fontFirst = contentFirst + pageCount;
    const double pageW = pages.front().width;
    const double pageH = pages.front().height;
    const std::string fonts = std::to_string(fontFirst);

    std::vector<std::string> objects;
    objects.reserve(static_cast<size_t>(3 + 2 * pageCount + 3));
    objects.push_back("<< /Type /Catalog /Pages 2 0 R >>");

    std::string kids = "[";
    for (int i = 0; i < pageCount; ++i) kids += std::to_string(pageFirst + i) + " 0 R ";
    kids += "]";
    objects.push_back("<< /Type /Pages /Kids " + kids + " /Count " + std::to_string(pageCount) + " >>");

    for (int i = 0; i < pageCount; ++i)
        objects.push_back("<< /Type /Page /Parent 2 0 R /MediaBox [0 0 " + num(pageW) + " " + num(pageH)
                          + "] /Resources << /Font << /F1 " + fonts + " 0 R /F2 " + std::to_string(fontFirst + 1)
                          + " 0 R /F3 " + std::to_string(fontFirst + 2) + " 0 R >> >> /Contents "
                          + std::to_string(contentFirst + i) + " 0 R >>");

    for (const auto& page : pages)
        objects.push_back("<< /Length " + std::to_string(page.stream.size()) + " >>\nstream\n" + page.stream
                          + "endstream");

    objects.push_back("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>");
    objects.push_back("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Bold /Encoding /WinAnsiEncoding >>");
    objects.push_back("<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica-Oblique /Encoding /WinAnsiEncoding >>");

    std::string out = "%PDF-1.4\n%\xE2\xE3\xCF\xD3\n";
    std::vector<std::size_t> offsets(objects.size());
    for (std::size_t i = 0; i < objects.size(); ++i)
    {
        offsets[i] = out.size();
        out += std::to_string(i + 1) + " 0 obj\n" + objects[i] + "\nendobj\n";
    }

    const std::size_t xrefOffset = out.size();
    out += "xref\n0 " + std::to_string(objects.size() + 1) + "\n0000000000 65535 f \n";
    for (const std::size_t offset : offsets)
    {
        char entry[32];
        std::snprintf(entry, sizeof(entry), "%010llu 00000 n \n", static_cast<unsigned long long>(offset));
        out += entry;
    }
    out += "trailer\n<< /Size " + std::to_string(objects.size() + 1) + " /Root 1 0 R >>\nstartxref\n"
           + std::to_string(xrefOffset) + "\n%%EOF\n";
    return out;
}

inline std::string headerLine(const facet_tab::Layout& layout, const char* capturedAtLabel)
{
    std::string line;
    if (!layout.capturedAt.empty()) line += "captured " + layout.capturedAt + "     ";
    char tempoText[64];
    std::snprintf(tempoText, sizeof(tempoText), "%.1f BPM", layout.bpm);
    line += tempoText;
    line += "     1/16 grid";
    if (layout.capo > 0) line += "     capo " + std::to_string(layout.capo);
    line += layout.musical ? "     starts at bar " + std::to_string(layout.firstBar) : "     relative timing";
    (void) capturedAtLabel;
    return line;
}
} // namespace detail

// A4, two bars per system, six strings, bar numbers and tunings on every
// system. Returns an empty string when there is nothing to engrave.
inline std::string render(const facet_tab::Layout& layout)
{
    if (!layout.ok || layout.columns.empty()) return {};

    using namespace detail;
    const double pageW = 595.28;
    const double pageH = 841.89;
    const double marginL = 46.0;
    const double marginR = 46.0;
    const double topY = 52.0;
    const double bottomY = 58.0;
    const int barsPerSystem = 2;
    const double lineSpacing = 11.5;
    const double systemHeight = 6.0 * lineSpacing + 26.0;
    const double systemGapAfter = 8.0;
    const int systemCount = (layout.bars + barsPerSystem - 1) / barsPerSystem;

    std::vector<Canvas> pages;
    pages.emplace_back();
    pages.back().width = pageW;
    pages.back().height = pageH;
    int pageIndex = 0;

    double y = pageH - topY - 8.0;
    {
        Canvas& page = pages[0];
        page.text(marginL, y, "GUITAR TAB", 8.5, "F2");
        page.right(pageW - marginR, y, "SONFORM Facet", 8.5, "F1");
        y -= 20.0;
        page.text(marginL, y, layout.title, 16.0, "F2");
        y -= 14.0;
        page.text(marginL, y, headerLine(layout, nullptr), 8.5, "F1");
        y -= 12.0;

        std::string tuningText = "Tuning";
        for (int s = 0; s < 6; ++s)
            tuningText += (s == 0 ? " " : "  ") + facet_tab::pitchName(layout.tuning[static_cast<std::size_t>(s)]);
        tuningText += "      " + std::to_string(layout.noteCount)
                      + (layout.noteCount == 1 ? " note" : " notes");
        page.text(marginL, y, tuningText, 8.5, "F1");
        y -= 22.0;
    }

    for (int system = 0; system < systemCount; ++system)
    {
        if (y - systemHeight < bottomY)
        {
            pages.emplace_back();
            pages.back().width = pageW;
            pages.back().height = pageH;
            pageIndex = static_cast<int>(pages.size()) - 1;
            y = pageH - topY;
        }

        Canvas& page = pages[static_cast<std::size_t>(pageIndex)];
        const int barStart = system * barsPerSystem;
        const int barsHere = std::min(barsPerSystem, layout.bars - barStart);
        const int firstColumn = barStart * layout.columnsPerBar;
        const int columnsHere = barsHere * layout.columnsPerBar;
        const double x0 = marginL + 30.0;
        const double x1 = pageW - marginR;
        const double colW = (x1 - x0) / static_cast<double>(columnsHere);

        const double systemTop = y;
        const double systemBottom = y - 5.0 * lineSpacing;

        for (int row = 0; row < 6; ++row)
        {
            const int stringIndex = 5 - row;
            const double lineY = systemTop - row * lineSpacing;
            page.line(x0, lineY, x1, lineY, 0.7, 0.32);
            const std::string label = facet_tab::pitchName(layout.tuning[static_cast<std::size_t>(stringIndex)]);
            page.text(marginL + 2.0, lineY - 2.6, label, 7.5, "F1");
        }

        for (int bar = 0; bar <= barsHere; ++bar)
        {
            const double x = x0 + bar * layout.columnsPerBar * colW;
            const bool edge = (bar == 0 || bar == barsHere);
            page.line(x, systemBottom, x, systemTop, edge ? 1.0 : 0.45, edge ? 0.2 : 0.45);
        }

        page.text(x0, systemTop + 13.0, std::to_string(layout.firstBar + barStart), 7.5, "F2");

        // Shrink the fret type just enough that two digit positions still clear
        // each other, including a legato marker when one is present.
        double widest = 0.556;
        for (int c = 0; c < columnsHere; ++c)
        {
            const int column = firstColumn + c;
            if (column >= static_cast<int>(layout.columns.size())) break;
            for (const auto& cell : layout.columns[static_cast<std::size_t>(column)])
            {
                if (cell.fret < 0) continue;
                const double width = 0.556 * std::to_string(cell.fret).size() + (cell.marker != 0 ? 0.42 : 0.0);
                widest = std::max(widest, width);
            }
        }
        const double fretSize = std::clamp(colW * 0.92 / widest, 6.0, 10.5);

        for (int c = 0; c < columnsHere; ++c)
        {
            const int column = firstColumn + c;
            if (column >= static_cast<int>(layout.columns.size())) break;
            const auto& slots = layout.columns[static_cast<std::size_t>(column)];
            const double cx = x0 + (c + 0.5) * colW;

            for (int stringIndex = 0; stringIndex < 6; ++stringIndex)
            {
                const auto& cell = slots[static_cast<std::size_t>(stringIndex)];
                if (cell.fret < 0) continue;

                const double lineY = systemTop - (5 - stringIndex) * lineSpacing;
                const std::string fretText = std::to_string(cell.fret);
                const double fontSize = fretSize;
                const double nx = cx - textWidth(fretText, fontSize) / 2.0;
                const double baseline = lineY - fontSize * 0.34;
                page.text(nx, baseline, fretText, fontSize, "F1");

                if (cell.marker == 'h' || cell.marker == 'p')
                    page.text(nx + textWidth(fretText, fontSize) + 1.0, lineY + 2.8, std::string(1, cell.marker),
                              fontSize - 1.5, "F3");
                else if (cell.marker != 0)
                    page.text(nx + textWidth(fretText, fontSize) + 1.0, baseline - 0.4, std::string(1, cell.marker),
                              fontSize - 0.5, "F3");
            }
        }

        y -= systemHeight + systemGapAfter;
    }

    for (std::size_t i = 0; i < pages.size(); ++i)
    {
        Canvas& page = pages[i];
        page.text(marginL, 30.0, "SONFORM Facet - Guitar Tab", 8.0, "F1");
        const std::string footer = "page " + std::to_string(i + 1) + " / " + std::to_string(pages.size());
        page.text(pageW - marginR - textWidth(footer, 8.0), 30.0, footer, 8.0, "F1");
    }

    return assemble(pages);
}
} // namespace facet_pdf
