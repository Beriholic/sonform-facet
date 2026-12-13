#pragma once

// Turns captured notes into guitar tablature. Everything here is plain C++
// (no JUCE) so the DSP checks can exercise it; the editor only has to hand over
// a snapshot and write the rendered output to disk.
//
// Each captured note already knows the string and fret the engine played, so
// the tab reflects what was heard - hand position, capo and string intent
// included. This module only lays those positions out on a rhythmic grid; the
// ASCII renderer lives here and the printable one is FacetPdf.h.

#include "FacetRecorder.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace facet_tab
{
struct Note
{
    double start = 0.0;      // seconds, plug-in clock
    double end = 0.0;
    double startBeat = -1.0; // host ppq; < 0 when the transport position was unavailable
    double endBeat = -1.0;
    int note = -1;
    int string = -1; // 0 = lowest string, 5 = highest
    int fret = -1;   // absolute fret, capo included
    float velocity = 0.f;
    int articulation = 0;
    int legato = 0;
    int channel = 1;
};

// What the editor supplies at export time: how the guitar is tuned right now.
struct Context
{
    std::array<int, 6> tuning{{41, 45, 48, 55, 60, 64}};
    int capo = 0;
};

struct Input
{
    std::vector<Note> notes;
    std::array<int, 6> tuning{{41, 45, 48, 55, 60, 64}};
    double bpm = 120.0;
    double stepBeats = 0.25;  // one sixteenth note
    double beatsPerBar = 4.0; // 4/4
    int capo = 0;
    std::string title = "SONFORM Facet - Guitar Tab";
    std::string capturedAt;
};

// One rhythmic slot on one string. `marker` belongs to a legato move that starts
// here (h hammer-on, p pull-off, / and \ for slides), `sustained` marks a slot
// where the previous attack is still ringing.
struct LayoutCell
{
    int fret = -1;
    char marker = 0;
    bool sustained = false;
};

struct Layout
{
    bool ok = false;
    std::string error;
    std::vector<std::array<LayoutCell, 6>> columns; // column -> string 0 (low) .. 5 (high)
    std::array<int, 6> tuning{{41, 45, 48, 55, 60, 64}};
    int capo = 0;
    double bpm = 120.0;
    bool musical = true;
    int firstBar = 1;
    int columnsPerBar = 16;
    int bars = 1;
    std::size_t noteCount = 0;
    std::string title;
    std::string capturedAt;
};

inline std::string pitchName(int midi)
{
    static constexpr const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (midi < 0 || midi > 127) return "?";
    return std::string(names[midi % 12]) + std::to_string(midi / 12 - 1);
}

// Pairs note-ons with note-offs, last in first out per channel and pitch, and
// keeps the string/fret the engine assigned when the note was struck.
inline std::vector<Note> notesFromEvents(const std::vector<FacetRecordEvent>& events)
{
    std::vector<const FacetRecordEvent*> ordered;
    ordered.reserve(events.size());
    for (const auto& event : events)
    {
        if (event.note < 0) continue;
        if (event.kind == 0 && (event.string < 0 || event.fret < 0)) continue;
        ordered.push_back(&event);
    }

    std::stable_sort(ordered.begin(), ordered.end(), [](const FacetRecordEvent* a, const FacetRecordEvent* b)
    {
        if (a->time != b->time) return a->time < b->time;
        return a->kind < b->kind; // note-ons before note-offs at the same instant
    });

    std::vector<Note> notes;
    notes.reserve(ordered.size() / 2 + 1);
    std::array<std::vector<int>, 16 * 128> open{};
    double lastTime = 0.0;
    double lastBeat = -1.0;

    for (const auto* event : ordered)
    {
        const int channel = std::min(std::max(static_cast<int>(event->channel), 1), 16);
        lastTime = std::max(lastTime, event->time);
        if (event->beat >= 0.0) lastBeat = event->beat;

        const int key = (channel - 1) * 128 + std::min(std::max(static_cast<int>(event->note), 0), 127);
        auto& stack = open[static_cast<size_t>(key)];

        if (event->kind == 0)
        {
            Note note;
            note.start = event->time;
            note.startBeat = event->beat;
            note.note = event->note;
            note.string = event->string;
            note.fret = event->fret;
            note.velocity = event->velocity;
            note.articulation = event->articulation;
            note.legato = event->legato;
            note.channel = channel;
            notes.push_back(note);
            stack.push_back(static_cast<int>(notes.size()) - 1);
        }
        else if (!stack.empty())
        {
            Note& note = notes[static_cast<size_t>(stack.back())];
            stack.pop_back();
            note.end = event->time;
            note.endBeat = event->beat;
        }
    }

    // Anything still held when the take ended rings until the last captured event.
    for (auto& stack : open)
        for (const int index : stack)
        {
            Note& note = notes[static_cast<size_t>(index)];
            note.end = std::max(lastTime, note.start + 0.05);
            note.endBeat = lastBeat;
        }

    return notes;
}

// Places the notes on a 1/16 grid. Shared by both renderers so the ASCII dump
// and the printed PDF always show the same performance.
inline Layout layoutTab(const Input& input)
{
    Layout layout;

    std::vector<Note> notes;
    notes.reserve(input.notes.size());
    for (const auto& note : input.notes)
        if (note.string >= 0 && note.string < 6 && note.fret >= 0 && note.fret <= 24)
            notes.push_back(note);

    if (notes.empty())
    {
        layout.error = "No playable notes were recorded.";
        return layout;
    }

    const double bpm = (input.bpm > 1.0 && input.bpm < 1000.0) ? input.bpm : 120.0;
    const double stepBeats = (input.stepBeats > 0.01 && input.stepBeats <= 4.0) ? input.stepBeats : 0.25;
    const double beatsPerBar = input.beatsPerBar > 0.0 ? input.beatsPerBar : 4.0;
    const int columnsPerBar = std::max(1, static_cast<int>(std::lround(beatsPerBar / stepBeats)));
    const double stepSeconds = 60.0 / bpm * stepBeats;

    bool musical = true;
    for (const auto& note : notes)
        if (note.startBeat < 0.0 || note.endBeat < 0.0) musical = false;

    auto startKey = [musical](const Note& note) { return musical ? note.startBeat : note.start; };
    auto endKey = [musical](const Note& note) { return musical ? note.endBeat : note.end; };

    std::stable_sort(notes.begin(), notes.end(), [&startKey](const Note& a, const Note& b)
    {
        return startKey(a) < startKey(b);
    });

    double origin = startKey(notes.front());
    double scale = musical ? stepBeats : stepSeconds;
    int firstBar = 1;
    if (musical)
    {
        origin = std::floor(origin / beatsPerBar) * beatsPerBar;
        firstBar = static_cast<int>(std::floor(origin / beatsPerBar + 0.5)) + 1;
    }

    struct Placed
    {
        int column = 0;
        int endColumn = 1;
        int stringIndex = 0;
        int fret = 0;
    };

    std::vector<Placed> placed;
    placed.reserve(notes.size());
    std::array<int, 6> lastOnString{{-1, -1, -1, -1, -1, -1}};

    auto ensureColumn = [&layout](int column)
    {
        while (static_cast<int>(layout.columns.size()) <= column)
        {
            std::array<LayoutCell, 6> cells;
            layout.columns.push_back(cells);
        }
    };

    int maxColumn = 0;
    for (const auto& note : notes)
    {
        const int stringIndex = std::min(std::max(note.string, 0), 5);
        int column = std::max(0, static_cast<int>(std::lround((startKey(note) - origin) / scale)));
        int endColumn = std::max(column + 1, static_cast<int>(std::lround((endKey(note) - origin) / scale)));

        // A second attack cannot occupy a string position that is already taken;
        // nudge it to the next free column instead of overwriting.
        for (int guard = 0; guard < 8; ++guard)
        {
            ensureColumn(column);
            if (layout.columns[static_cast<size_t>(column)][static_cast<size_t>(stringIndex)].fret < 0) break;
            ++column;
            ++endColumn;
        }

        // Legato: the engine changed fret on a string that was still ringing, so
        // the previous note ends here and carries the technique marker.
        char marker = 0;
        int markerColumn = -1;
        const int previous = lastOnString[static_cast<size_t>(stringIndex)];
        if (previous >= 0 && note.legato != 0)
        {
            Placed& prev = placed[static_cast<size_t>(previous)];
            if (prev.endColumn > column && prev.fret != note.fret)
            {
                for (int c = column; c < prev.endColumn; ++c)
                {
                    if (c >= static_cast<int>(layout.columns.size())) break;
                    auto& cell = layout.columns[static_cast<size_t>(c)][static_cast<size_t>(stringIndex)];
                    if (cell.sustained) cell.sustained = false;
                }
                prev.endColumn = column;
                if (note.legato >= 2) marker = note.fret > prev.fret ? '/' : '\\';
                else marker = note.fret > prev.fret ? 'h' : 'p';
                markerColumn = prev.column;
            }
        }

        ensureColumn(column);
        ensureColumn(endColumn - 1);

        Placed entry;
        entry.column = column;
        entry.endColumn = std::max(column + 1, endColumn);
        entry.stringIndex = stringIndex;
        entry.fret = note.fret;
        placed.push_back(entry);
        lastOnString[static_cast<size_t>(stringIndex)] = static_cast<int>(placed.size()) - 1;

        layout.columns[static_cast<size_t>(column)][static_cast<size_t>(stringIndex)].fret = note.fret;
        if (markerColumn >= 0 && marker != 0)
            layout.columns[static_cast<size_t>(markerColumn)][static_cast<size_t>(stringIndex)].marker = marker;

        for (int c = column + 1; c < entry.endColumn; ++c)
        {
            ensureColumn(c);
            auto& cell = layout.columns[static_cast<size_t>(c)][static_cast<size_t>(stringIndex)];
            if (cell.fret < 0) cell.sustained = true;
        }

        maxColumn = std::max(maxColumn, entry.endColumn - 1);
    }

    layout.ok = true;
    layout.tuning = input.tuning;
    layout.capo = input.capo;
    layout.bpm = bpm;
    layout.musical = musical;
    layout.firstBar = firstBar;
    layout.columnsPerBar = columnsPerBar;
    layout.bars = maxColumn / columnsPerBar + 1;
    layout.noteCount = notes.size();
    layout.title = input.title;
    layout.capturedAt = input.capturedAt;
    return layout;
}

namespace detail
{
inline constexpr int cellWidth = 4; // fits "24h-"

inline std::string padCell(const std::string& content)
{
    std::string cell = content;
    if (static_cast<int>(cell.size()) >= cellWidth) return cell.substr(0, static_cast<size_t>(cellWidth));
    cell.append(static_cast<size_t>(cellWidth) - cell.size(), '-');
    return cell;
}

inline std::string asciiCell(const LayoutCell& cell)
{
    if (cell.fret < 0) return cell.sustained ? padCell("~") : std::string(static_cast<size_t>(cellWidth), '-');
    std::string content = std::to_string(cell.fret);
    if (cell.marker != 0) content.push_back(cell.marker);
    return padCell(content);
}
} // namespace detail

// Plain-text version, still handy for pasting into notes and for the checks.
inline std::string renderAscii(const Layout& layout)
{
    std::string out;
    out += "# " + layout.title + "\n";

    std::string meta = "# ";
    if (!layout.capturedAt.empty()) meta += layout.capturedAt + "  |  ";
    meta += std::to_string(layout.noteCount) + (layout.noteCount == 1 ? " note" : " notes");
    char tempoText[96];
    std::snprintf(tempoText, sizeof(tempoText), "  |  %.1f BPM  |  1/16 grid", layout.bpm);
    meta += tempoText;
    if (layout.capo > 0) meta += "  |  capo " + std::to_string(layout.capo);
    meta += layout.musical ? "  |  starts at bar " + std::to_string(layout.firstBar)
                           : std::string("  |  relative timing");
    out += meta + "\n";

    std::string tuningLine = "# tuning (low to high):";
    for (int s = 0; s < 6; ++s) tuningLine += " " + pitchName(layout.tuning[static_cast<size_t>(s)]);
    out += tuningLine + "\n";
    out += "# marks: h hammer-on, p pull-off, / slide up, \\ slide down, ~ sustained\n";

    for (int bar = 0; bar < layout.bars; ++bar)
    {
        out += "\n";
        const int firstColumn = bar * layout.columnsPerBar;
        for (int row = 0; row < 6; ++row)
        {
            const int stringIndex = 5 - row;
            std::string line = pitchName(layout.tuning[static_cast<size_t>(stringIndex)]);
            line += " |";
            for (int c = firstColumn; c < firstColumn + layout.columnsPerBar; ++c)
            {
                if (c < static_cast<int>(layout.columns.size()))
                    line += detail::asciiCell(layout.columns[static_cast<size_t>(c)][static_cast<size_t>(stringIndex)]);
                else
                    line += std::string(static_cast<size_t>(detail::cellWidth), '-');
            }
            line += "|";
            out += line + "\n";
        }
    }
    return out;
}

struct Result
{
    bool ok = false;
    std::string text;
    std::string error;
};

inline Result buildTab(const Input& input)
{
    const Layout layout = layoutTab(input);
    Result result;
    result.ok = layout.ok;
    result.error = layout.error;
    if (layout.ok) result.text = renderAscii(layout);
    return result;
}
} // namespace facet_tab
