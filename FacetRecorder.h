#pragma once

// Audio-thread note capture for the "export the piano roll as guitar tab"
// feature. The audio thread only appends POD events to a fixed buffer; the
// message thread copies whatever has been published so far and renders it in
// FacetTab.h. Nothing here allocates or locks on the audio thread.

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

struct FacetRecordEvent
{
    double time = 0.0;      // plugin clock, seconds
    double beat = -1.0;     // absolute host ppq at the event, < 0 when unknown
    float velocity = 0.f;
    std::int16_t note = -1;
    std::int16_t openMidi = -1; // the string's open pitch when the note was played
    std::int8_t string = -1;    // 0 = lowest string, 5 = highest
    std::int8_t fret = -1;      // absolute fret, capo included
    std::uint8_t kind = 0;      // 0 = note on, 1 = note off
    std::uint8_t articulation = 0;
    std::uint8_t legato = 0;
    std::uint8_t channel = 1;
    std::uint8_t capo = 0;
};

class FacetRecorder
{
public:
    static constexpr int capacity = 1 << 15;

    // Message thread: start or stop capturing. Starting clears the buffer, so
    // every take begins empty.
    void setArmed(bool shouldRecord) noexcept
    {
        if (shouldRecord)
        {
            requested.store(true, std::memory_order_release);
            pendingArm.store(true, std::memory_order_release);
        }
        else
        {
            requested.store(false, std::memory_order_release);
            pendingDisarm.store(true, std::memory_order_release);
        }
    }

    bool isArmed() const noexcept { return requested.load(std::memory_order_acquire); }
    int eventCount() const noexcept { return eventCountAtomic.load(std::memory_order_acquire); }
    bool overflowed() const noexcept { return overflowAtomic.load(std::memory_order_relaxed); }
    double bpm() const noexcept { return bpmAtomic.load(std::memory_order_relaxed); }
    double startTimeSeconds() const noexcept { return startTimeAtomic.load(std::memory_order_relaxed); }

    // Audio thread: call once at the top of every process block.
    void prepareBlock(double clockSeconds, double tempoBpm, bool beatKnown, double ppqPosition) noexcept
    {
        clock.store(clockSeconds, std::memory_order_relaxed);
        if (tempoBpm > 1.0 && tempoBpm < 1000.0) bpmAtomic.store(tempoBpm, std::memory_order_relaxed);
        beatKnownBlock.store(beatKnown, std::memory_order_relaxed);
        blockPpq.store(ppqPosition, std::memory_order_relaxed);

        if (pendingArm.exchange(false, std::memory_order_acquire))
        {
            eventCountAtomic.store(0, std::memory_order_release);
            overflowAtomic.store(false, std::memory_order_relaxed);
            startTimeAtomic.store(clockSeconds, std::memory_order_relaxed);
            recording.store(true, std::memory_order_release);
        }
        if (pendingDisarm.exchange(false, std::memory_order_acquire))
            recording.store(false, std::memory_order_release);
    }

    void noteOn(double time, int channel, int note, float velocity, int string, int fret,
                int openMidi, int articulation, int legato, int capo, double sampleOffsetSeconds) noexcept
    {
        if (!recording.load(std::memory_order_acquire)) return;
        if (string < 0 || string > 5 || fret < 0 || note < 0 || note > 127) return;

        FacetRecordEvent event{};
        event.time = time;
        event.beat = beatFor(sampleOffsetSeconds);
        event.velocity = velocity;
        event.note = static_cast<std::int16_t>(note);
        event.openMidi = static_cast<std::int16_t>(openMidi);
        event.string = static_cast<std::int8_t>(string);
        event.fret = static_cast<std::int8_t>(fret);
        event.kind = 0;
        event.articulation = static_cast<std::uint8_t>(articulation);
        event.legato = static_cast<std::uint8_t>(legato);
        event.channel = static_cast<std::uint8_t>(channel);
        event.capo = static_cast<std::uint8_t>(capo);
        push(event);
    }

    void noteOff(double time, int channel, int note, double sampleOffsetSeconds) noexcept
    {
        if (!recording.load(std::memory_order_acquire)) return;
        FacetRecordEvent event{};
        event.time = time;
        event.beat = beatFor(sampleOffsetSeconds);
        event.note = static_cast<std::int16_t>(note);
        event.kind = 1;
        event.channel = static_cast<std::uint8_t>(channel);
        push(event);
    }

    struct Snapshot
    {
        std::vector<FacetRecordEvent> events;
        double bpm = 120.0;
        double startTime = 0.0;
        bool overflowed = false;
    };

    // Message thread: copy everything published so far.
    Snapshot copy() const
    {
        Snapshot out;
        out.bpm = bpm();
        out.startTime = startTimeSeconds();
        out.overflowed = overflowed();
        const int count = std::clamp(eventCount(), 0, capacity);
        out.events.reserve(static_cast<size_t>(count));
        for (int i = 0; i < count; ++i)
            out.events.push_back(events[static_cast<size_t>(i)]);
        return out;
    }

    // Audio thread: forget the take (also used from reset()).
    void clear() noexcept
    {
        eventCountAtomic.store(0, std::memory_order_release);
        overflowAtomic.store(false, std::memory_order_relaxed);
    }

private:
    double beatFor(double sampleOffsetSeconds) const noexcept
    {
        if (!beatKnownBlock.load(std::memory_order_relaxed)) return -1.0;
        const double beatsPerSecond = bpmAtomic.load(std::memory_order_relaxed) / 60.0;
        return blockPpq.load(std::memory_order_relaxed) + sampleOffsetSeconds * beatsPerSecond;
    }

    void push(const FacetRecordEvent& event) noexcept
    {
        const int index = eventCountAtomic.load(std::memory_order_relaxed);
        if (index >= capacity)
        {
            overflowAtomic.store(true, std::memory_order_relaxed);
            return;
        }
        events[static_cast<size_t>(index)] = event;
        eventCountAtomic.store(index + 1, std::memory_order_release);
    }

    std::array<FacetRecordEvent, capacity> events{};
    std::atomic<int> eventCountAtomic{0};
    std::atomic<bool> overflowAtomic{false};
    std::atomic<bool> requested{false};
    std::atomic<bool> pendingArm{false};
    std::atomic<bool> pendingDisarm{false};
    std::atomic<bool> recording{false};
    std::atomic<double> clock{0.0};
    std::atomic<double> bpmAtomic{120.0};
    std::atomic<double> startTimeAtomic{0.0};
    std::atomic<bool> beatKnownBlock{false};
    std::atomic<double> blockPpq{0.0};
};
