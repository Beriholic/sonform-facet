#include "FacetEngine.h"
#include "FacetTab.h"
#include "FacetPdf.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#if defined(FACET_CHECK_PROCESSOR_STATE)
#include <juce_audio_utils/juce_audio_utils.h>
#endif

static void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}
static void checkFacetRouting()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    for (int s = 0; s < 6; ++s)
    {
        guitar.inputNote(1, 30 + s, .8f, false);
        const int open = guitar.stringOpenMidi(s);
        require(guitar.selectedString() == s, "String keyswitch");
        require(guitar.inputNote(1, open, .8f, false) == s, "Locked string");
        require(guitar.inputNote(1, open + 25, .8f, false) == -1, "Locked range");
        guitar.inputNote(1, open + 3, .8f, false);
        guitar.off(1, open + 3);
        require(guitar.stringView(s).activeFret == 0, "Locked pull-off");
        guitar.off(1, open);
    }
    guitar.inputNote(1, 29, .8f, false);
    require(guitar.selectedString() == -1, "Auto keyswitch");
    for (int ch = 1; ch <= 6; ++ch)
        require(guitar.inputNote(ch, 64, .8f, true) == 6 - ch, "MIDI guitar channel");
    guitar.pitchWheel(1, 16383);
    guitar.off(2, 64);
    require(guitar.stringView(5).bendSemitones > 1.9f && guitar.stringView(4).bendSemitones == 0,
            "Independent pitch bend");
    require(guitar.stringView(5).held && !guitar.stringView(4).held, "Independent release");
    guitar.setBendRange(24);
    require(std::abs(guitar.stringView(5).bendSemitones - 24.f) < .001f, "Held bend range change");
    guitar.pitchWheel(1, 0);
    require(std::abs(guitar.stringView(5).bendSemitones + 24.f) < .001f, "Downward bend");
    guitar.pitchWheel(1, 8192);
    require(guitar.stringView(5).bendSemitones == 0, "Wheel centre");
    for (int ch = 1; ch <= 6; ++ch)
        require(guitar.inputNote(ch, 64, .8f, true, true) == ch - 1, "Low string first");
    guitar.setStringTuning(0, 38);
    require(guitar.inputNote(1, 38, .8f, true, true) == 0, "Retuned open string");
    require(guitar.inputNote(1, 62, .8f, true, true) == 0, "Retuned fret 24");
    require(guitar.inputNote(1, 63, .8f, true, true) == -1, "Retuned range limit");
    require(guitar.inputNote(7, 64, .8f, true) == -1, "Unmapped channel");

    FacetEngine doubled;
    doubled.prepare(48000);
    for (int s = 4; s <= 5; ++s)
    {
        doubled.inputNote(1, 30 + s, .8f, false);
        doubled.inputNote(1, doubled.stringOpenMidi(s), .8f, false);
        doubled.inputNote(1, 67, .8f, false);
    }
    doubled.off(1, 67);
    for (int s = 4; s <= 5; ++s)
        require(doubled.stringView(s).held && doubled.stringView(s).activeFret == 0,
                "Shared note-off must pull both locked strings back to their open notes");

    FacetEngine retuned;
    retuned.prepare(48000);
    retuned.inputNote(7, 64, .8f, false);
    retuned.inputNote(7, 67, .8f, false);
    retuned.setStringTuning(5, 62);
    retuned.off(7, 67);
    require(retuned.stringView(5).held && retuned.stringView(5).activeFret == 2,
            "Pull-off after retuning must return to the held MIDI pitch");
    retuned.setStringTuning(5, 65);
    require(!retuned.stringView(5).held && retuned.stringView(5).pressedMask == 0,
            "Retuning beyond a held note must release it");
}
static void checkFacetStrum()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    guitar.setStrum(true, 30.f);
    // Deliberately enter the notes out of order. The default chord maps to six open strings.
    for (int pitch : {64, 48, 60, 41, 55, 45})
        guitar.inputNote(1, pitch, .85f, false);
    for (int i = 0; i < 64; ++i)
        require(guitar.tick() == 0.f, "Chord input must be silent before the stroke");
    guitar.inputNote(1, strumDownNote, .9f, false);
    for (int sample = 0; sample <= 1440; ++sample)
    {
        guitar.tick();
        for (int s = 0; s < 6; ++s)
            require(guitar.stringView(s).activeFret == (sample >= s * 288 ? 0 : -1),
                    "Downstroke order or spacing");
    }
    guitar.reset();
    guitar.setStrum(true, 20.f);
    guitar.inputNote(1, 41, .85f, false);
    guitar.inputNote(1, 64, .85f, false);
    guitar.inputNote(5, 57, .85f, false); // G string, second fret.
    guitar.inputNote(1, strumUpNote, .9f, false);
    guitar.tick();
    require(guitar.stringView(5).activeFret == 0 && guitar.stringView(3).activeFret == -1, "Upstroke starts at high E");
    guitar.off(1, 41);
    for (int i = 0; i < 960; ++i) guitar.tick();
    require(guitar.stringView(3).activeFret == 2 && guitar.stringView(0).activeFret == -1,
            "Dedicated voicing and cancellation of released notes");
    guitar.off(5, -1);
    require(!guitar.stringView(3).held, "All Notes Off releases chord tones");
    guitar.silence(1);
    guitar.inputNote(1, strumDownNote, .9f, false);
    guitar.tick();
    require(!guitar.stringView(5).held && !guitar.stringView(3).held, "All Sound Off clears the chord");
    guitar.setStrum(false, 32.f);
    require(guitar.inputNote(1, 41, .85f, false) == 0 && guitar.stringView(0).held, "Normal picking after Strum");
}

static void checkDeferredStrum()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    guitar.setStrum(true, 20.f);

    guitar.inputNote(1, strumDownNote, .9f, false);
    for (int i = 0; i < 240; ++i)
        require(guitar.tick() == 0.f, "Deferred strum is silent while waiting for a chord");
    guitar.inputNote(1, 41, .85f, false);
    for (int i = 0; i < 72; ++i)
        require(guitar.tick() == 0.f, "Deferred strum waits for chord notes to settle");
    guitar.inputNote(1, 45, .85f, false);
    for (int i = 0; i < 24; ++i) guitar.tick();
    require(guitar.stringView(0).held, "The first chord note starts the settle window");
    for (int i = 0; i < 192; ++i) guitar.tick();
    require(guitar.stringView(1).held, "The deferred stroke includes staggered chord notes");

    for (int earlyNote : {127, 41})
    {
        guitar.reset();
        guitar.inputNote(1, strumDownNote, .9f, false);
        for (int i = 0; i < 48; ++i) guitar.tick();
        guitar.inputNote(1, earlyNote, .85f, false);
        if (earlyNote == 41) guitar.off(1, earlyNote);
        for (int i = 48; i < 288; ++i)
            require(guitar.tick() == 0.f, "Deferred strum keeps waiting without a playable chord");
        guitar.inputNote(1, 41, .85f, false);
        for (int i = 0; i < 96; ++i) guitar.tick();
        require(guitar.stringView(0).held, "Playable chord at 6 ms starts the deferred strum");
    }

    guitar.reset();
    guitar.inputNote(1, strumDownNote, .9f, false);
    for (int i = 0; i < 1200; ++i) guitar.tick();
    guitar.inputNote(1, 41, .85f, false);
    for (int i = 0; i < 960; ++i)
        require(guitar.tick() == 0.f, "Expired stroke must not play a late chord");

    guitar.reset();
    guitar.inputNote(1, strumDownNote, .9f, false);
    guitar.off(1, -1);
    guitar.inputNote(1, 41, .85f, false);
    for (int i = 0; i < 960; ++i)
        require(guitar.tick() == 0.f, "All Notes Off cancels the deferred stroke");
}

static void checkPartialStrokesAndTransitions()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    for (int key = 0; key < 14; ++key)
    {
        guitar.reset();
        guitar.setStrum(true, 30.f);
        for (int s = 0; s < 6; ++s)
            guitar.inputNote(s + 2, guitar.stringOpenMidi(s), .8f, false);
        guitar.inputNote(1, key, .8f, false);
        const int first = (key / 2) % 4;
        const int last = first + (key < 8 ? 2 : 3);
        for (int sample = 0; sample <= 864; ++sample)
        {
            guitar.tick();
            for (int s = 0; s < 6; ++s)
            {
                const int distance = key % 2 ? last - s : s - first;
                require(guitar.stringView(s).held == (s >= first && s <= last && sample >= distance * 288),
                        "Partial stroke range and physical spacing");
            }
        }
    }
    guitar.setStrum(true, 30.f, 1); // 6..4, while the previous high strings ring.
    guitar.inputNote(1, strumDownNote, .8f, false);
    for (int i = 0; i < 600; ++i) guitar.tick();
    require(guitar.stringView(5).held && guitar.stringView(0).held, "Earlier high string rings across low stroke");
    guitar.reset();
    guitar.setStrum(true, 30.f, 6); // 5..2
    for (int s = 0; s < 6; ++s)
        guitar.inputNote(s + 2, guitar.stringOpenMidi(s), .8f, false);
    guitar.inputNote(1, strumUpNote, .8f, false);
    guitar.tick();
    require(guitar.stringView(4).held && !guitar.stringView(5).held, "Selected range starts on string two");
    for (int i = 0; i < 1500; ++i) guitar.tick();
    require(guitar.stringView(1).held && !guitar.stringView(0).held, "Selected range ends on string five");
    guitar.inputNote(1, 0, .8f, false);
    guitar.tick();
    require(guitar.stringView(0).held, "Explicit stroke key overrides selected range");

    guitar.reset();
    guitar.setStrum(true, 30.f, 1); // Strings 6..4.
    guitar.inputNote(1, 55, .8f, false);
    guitar.inputNote(1, strumDownNote, .8f, false);
    for (int i = 0; i <= 576; ++i) guitar.tick();
    require(guitar.stringView(2).activeFret == 7 && guitar.stringView(3).activeFret == -1,
            "Partial-range auto-voicing plays MIDI 55 on string four");

    guitar.setStrum(false, 30.f);
    guitar.reset();
    guitar.inputNote(2, 41, .8f, false);
    guitar.inputNote(7, 69, .8f, false);
    guitar.inputNote(7, 71, .8f, false);
    guitar.inputNote(7, 20, .8f, false);
    guitar.inputNote(7, 73, .8f, false);
    require(guitar.stringView(5).slideFromFret == 7, "One-shot slide from fret seven");
    for (int i = 0; i < 8000; ++i) guitar.tick();
    guitar.off(7, 73);
    require(guitar.stringView(5).activeFret == 7 && guitar.stringView(5).slideFromFret == -1
            && guitar.stringView(0).held, "Return pull with ringing open bass");
}

static void checkKeyboardStringIntent()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    auto play = [&](int note) { return guitar.inputNote(1, note, .8f, false); };
    const int original = play(69);
    guitar.tick();
    require(play(71) != original && guitar.stringView(original).held, "Default keyboard overlap rings");
    guitar.reset();
    guitar.setMelodyFirst(true);
    const int melody = play(69);
    guitar.tick();
    require(play(71) == melody, "Overlapping melody stays on string");
    guitar.off(1, 71);
    require(guitar.stringView(melody).activeFret == 5 && guitar.stringView(melody).held,
            "Keyboard release pulls back to held fret");
    guitar.off(1, 69);
    require(!guitar.stringView(melody).held, "Keyboard release ends melody");
    guitar.reset();
    play(69);
    require(play(71) != melody, "Simultaneous chord notes use separate strings");
    guitar.reset();
    play(69);
    guitar.tick();
    guitar.setLegatoMode(0);
    require(play(71) != melody, "Legato off avoids automatic transitions");
    guitar.reset();
    play(69);
    guitar.tick();
    guitar.selectString(4);
    require(play(71) == 4, "Manual string selection overrides melody");
}

static void checkSingleSlideMode()
{
    for (const int key : {14, 15, 16, 17, 18, 25, 120})
    {
        FacetEngine guitar;
        guitar.prepare(48000);
        guitar.inputNote(1, key, .8f, false);
        require(guitar.activeLegatoMode() == 2, "Slide keys select one legato mode");
        const int string = guitar.inputNote(1, 69, .8f, false);
        require(string >= 0 && guitar.stringView(string).slideFromFret < 0, "No automatic slide on attack");
        for (int i = 0; i < 500; ++i) guitar.tick();
        require(guitar.inputNote(1, 71, .99f, false) == string
                    && guitar.stringView(string).slideFromFret >= 0,
                "Keyboard overlap slides on the original string");
        guitar.off(1, 69);
        for (int i = 0; i < 8000; ++i) guitar.tick();
        const int target = 71 - guitar.stringOpenMidi(string);
        require(guitar.stringView(string).activeFret == target && guitar.stringView(string).slideFromFret < 0,
                "Slide settles at the destination fret");
        guitar.off(1, 71);
        require(!guitar.stringView(string).held && guitar.stringView(string).activeFret == target,
                "Release does not start a slide");
    }
}

static void checkMomentaryLegato()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    guitar.setLegatoMode(2, 190.f);
    guitar.inputNote(1, holdHammerKey, .8f, false);
    require(guitar.baseLegatoMode() == 2 && guitar.activeLegatoMode() == 1 && guitar.activeSlideMs() == 0,
            "Hold hammer overrides the selected slide mode");
    guitar.inputNote(5, 57, .8f, false);
    guitar.inputNote(5, 60, .8f, false);
    require(guitar.stringView(3).slideFromFret < 0, "Hold hammer changes the actual fret transition");
    guitar.off(5, 57);
    guitar.inputNote(2, holdSlideKey, .5f, false);
    require(guitar.activeHoldLegatoKey() == holdSlideKey && guitar.activeSlideMs() == 180.f,
            "Most recently pressed hold key wins with its own slide speed");
    guitar.inputNote(5, 62, .8f, false);
    require(guitar.stringView(3).slideFromFret == 5, "Hold slide starts a slide on the playing channel");
    guitar.off(1, holdSlideKey);
    require(guitar.activeHoldLegatoKey() == holdSlideKey, "Release must match the switch channel");
    guitar.off(2, holdSlideKey);
    require(guitar.activeHoldLegatoKey() == holdHammerKey && guitar.stringView(3).slideFromFret == 5,
            "Releasing slide restores the other held key without cutting off the slide");
    guitar.off(1, holdHammerKey);
    require(guitar.activeHoldLegatoKey() == -1 && guitar.activeLegatoMode() == 2 && guitar.activeSlideMs() == 190.f,
            "Releasing the last hold restores the selected slide mode and speed");

    guitar.inputNote(1, holdSlideKey, .8f, false);
    guitar.inputNote(1, 23, .8f, false);
    require(guitar.baseLegatoMode() == 0 && guitar.activeLegatoMode() == 2, "Mode changes are stored under a hold");
    guitar.off(1, -1);
    require(guitar.activeLegatoMode() == 0, "All Notes Off clears the hold");

    guitar.inputNote(2, holdSlideKey, .8f, false);
    guitar.setStrum(true, 32.f);
    guitar.inputNote(1, holdSlideKey, .8f, false);
    require(guitar.activeLegatoMode() == 0, "Strum mode keeps the MIDI 13 stroke mapping");

    guitar.setStrum(false, 32.f);
    guitar.setLegatoMode(2, 190.f);
    guitar.inputNote(1, 28, .8f, false); // Tapping in single-note mode.
    guitar.inputNote(1, 34, .8f, false); // Lock a string before entering strum mode.
    guitar.setStrum(true, 32.f);
    require(guitar.activeLegatoMode() == 0 && guitar.activeArticulation() == 1,
            "Strum suspends single-note techniques");
    guitar.inputNote(1, 27, .8f, false);
    guitar.inputNote(1, 28, .8f, false);
    guitar.inputNote(1, 24, .8f, false);
    guitar.inputNote(1, 35, .8f, false);
    require(guitar.activeLegatoMode() == 0 && guitar.activeArticulation() == 2 && guitar.selectedString() == 4,
            "Strum suppresses single-note articulations but remembers string selection");
    guitar.setStrum(false, 32.f);
    require(guitar.selectedString() == 4, "Returning to single notes restores the previous string lock");
    guitar.inputNote(1, 29, .8f, false);
    require(guitar.selectedString() == -1, "Automatic string selection clears the lock");
    require(guitar.activeLegatoMode() == 2 && guitar.activeArticulation() == 3 && guitar.activeSlideMs() == 190.f,
            "Returning to single notes restores tapping and legato");
}

static void checkFacetCapo()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    require(guitar.currentCapo() == 0, "Default capo must be off");
    guitar.setCapo(2);
    require(guitar.currentCapo() == 2, "Capo fret 2");
    require(guitar.inputNote(1, 41, .8f, false) == -1 && guitar.inputNote(1, 42, .8f, false) == -1,
            "Notes below capo must be unplayable");
    require(guitar.inputNote(1, 43, .8f, false) == 0 && guitar.stringView(0).activeFret == 2,
            "Capo fret acts as open string");
    require(guitar.inputNote(1, 88, .8f, false) == 5 && guitar.stringView(5).activeFret == 24,
            "Fret 24 remains playable with capo");
    require(guitar.inputNote(1, 89, .8f, false) == -1, "Above fret 24 remains unplayable");

    // Pull-off to capo'd open string on dedicated channel.
    guitar.reset();
    guitar.setCapo(2);
    require(guitar.inputNote(2, 43, .8f, false) == 0, "Dedicated capo open");
    require(guitar.inputNote(2, 46, .8f, false) == 0 && guitar.stringView(0).activeFret == 5, "Hammer above capo");
    guitar.off(2, 46);
    require(guitar.stringView(0).held && guitar.stringView(0).activeFret == 2, "Pull-off returns to capo fret");

    // Moving capo above a held note releases it.
    guitar.setCapo(5);
    require(!guitar.stringView(0).held && guitar.stringView(0).pressedMask == 0,
            "Raising capo past held note must release it");

    // Strum with capo at fret 2 plays capo'd open chord at physical fret 2.
    guitar.reset();
    guitar.setCapo(2);
    guitar.setStrum(true, 20.f);
    for (int pitch : {43, 47, 50, 57, 62, 66})
        guitar.inputNote(1, pitch, .85f, false);
    guitar.inputNote(1, strumDownNote, .9f, false);
    for (int i = 0; i < 1200; ++i) guitar.tick();
    for (int s = 0; s < 6; ++s)
        require(guitar.stringView(s).activeFret == 2, "Strum with capo plays physical capo fret");

    // MPE respects capo.
    guitar.reset();
    guitar.setStrum(false, 20.f);
    guitar.setCapo(3);
    FacetEngine::Expression expr{};
    require(guitar.mpeNoteOn(2, 43, .8f, expr) == -1, "MPE below capo rejected");
    require(guitar.mpeNoteOn(2, 44, .8f, expr) == 0 && guitar.stringView(0).activeFret == 3, "MPE at capo accepted");
}

static void checkFacetPalmMute()
{
    auto renderWindow = [](FacetEngine& g, int samples)
    {
        std::vector<float> out(static_cast<size_t>(samples));
        for (int i = 0; i < samples; ++i) out[static_cast<size_t>(i)] = g.tick();
        return out;
    };
    auto rmsRange = [](const std::vector<float>& buf, int start, int end)
    {
        double sum = 0.0;
        for (int i = start; i < end; ++i) sum += static_cast<double>(buf[i]) * buf[i];
        return std::sqrt(sum / std::max(1, end - start));
    };
    auto diffRatio = [](const std::vector<float>& buf, int start, int end)
    {
        double diffSum = 0.0, sigSum = 1.e-12;
        for (int i = start + 1; i < end; ++i)
        {
            const double d = static_cast<double>(buf[i]) - buf[i - 1];
            diffSum += d * d;
            sigSum += static_cast<double>(buf[i]) * buf[i];
        }
        return std::sqrt(diffSum / sigSum);
    };
    auto normalizedCorr = [](const std::vector<float>& a, const std::vector<float>& b, int n)
    {
        double dot = 0.0, na = 1.e-12, nb = 1.e-12;
        for (int i = 0; i < n; ++i)
        {
            dot += static_cast<double>(a[i]) * b[i];
            na += static_cast<double>(a[i]) * a[i];
            nb += static_cast<double>(b[i]) * b[i];
        }
        return dot / std::sqrt(na * nb);
    };

    // 1. Palm Mute keyswitch respects mute depth knob/CC and Sustain -> knob restores hostControl.
    FacetEngine loose, tight;
    loose.prepare(48000);
    tight.prepare(48000);
    loose.inputNote(1, 27, .8f, false); // Palm Mute keyswitch
    tight.inputNote(1, 27, .8f, false);
    loose.setMute(0.15f);
    tight.setMute(1.0f);
    loose.inputNote(1, 41, .8f, false);
    tight.inputNote(1, 41, .8f, false);
    const auto looseBuf = renderWindow(loose, 9600); // 200 ms
    const auto tightBuf = renderWindow(tight, 9600);
    const double looseTail = rmsRange(looseBuf, 2400, 7200) / (rmsRange(looseBuf, 0, 1200) + 1.e-12);
    const double tightTail = rmsRange(tightBuf, 2400, 7200) / (rmsRange(tightBuf, 0, 1200) + 1.e-12);
    require(looseTail > tightTail * 1.35, "Palm Mute knob must continuously vary damping depth in palmMute mode");

    FacetEngine sustainThenKnob;
    sustainThenKnob.prepare(48000);
    sustainThenKnob.inputNote(1, 26, .8f, false); // Sustain keyswitch
    require(sustainThenKnob.activeArticulation() == 1, "Sustain keyswitch activates sustain");
    sustainThenKnob.setMute(0.75f);
    require(sustainThenKnob.activeArticulation() == 0, "Raising mute knob after Sustain restores continuous hostControl");

    // 2. Velocity meaningfully changes muted timbre (not just linear loudness).
    FacetEngine softMute, hardMute;
    softMute.prepare(48000);
    hardMute.prepare(48000);
    softMute.inputNote(1, 27, .8f, false);
    hardMute.inputNote(1, 27, .8f, false);
    softMute.inputNote(1, 41, .25f, false);
    hardMute.inputNote(1, 41, .98f, false);
    const auto softBuf = renderWindow(softMute, 4800);
    const auto hardBuf = renderWindow(hardMute, 4800);
    require(diffRatio(hardBuf, 0, 1440) > diffRatio(softBuf, 0, 1440) * 1.15,
            "Hard muted pick must have brighter transient bite than soft muted pick");

    // 3. Anti-machine-gun: 8 repeated 16th-note chugs must not repeat in a 4-step cycle.
    FacetEngine chug;
    chug.prepare(48000);
    chug.inputNote(1, 27, .8f, false);
    std::vector<std::vector<float>> hits;
    for (int i = 0; i < 8; ++i)
    {
        chug.inputNote(1, 41, .82f, false);
        hits.push_back(renderWindow(chug, 4800)); // 100 ms per hit (~150 BPM 16ths)
    }
    const double corr04 = normalizedCorr(hits[0], hits[4], 2400);
    const double corr15 = normalizedCorr(hits[1], hits[5], 2400);
    require(corr04 < 0.97 && corr15 < 0.97, "Repeated palm-muted plucks must break 4-step machine-gun periodicity");

    // 4. High-register Palm Mute keeps pitched body rather than collapsing into a dry click.
    FacetEngine highMute;
    highMute.prepare(48000);
    highMute.inputNote(1, 27, .8f, false);
    highMute.inputNote(1, 76, .8f, false); // High E string, 12th fret (659 Hz)
    const auto highBuf = renderWindow(highMute, 4800);
    const double highBodyRatio = rmsRange(highBuf, 1200, 3000) / (rmsRange(highBuf, 0, 1200) + 1.e-12);
    require(highBodyRatio > 0.18, "High-register palm mute must retain pitched body");

    auto mutedNote = [&](int string, int fret, float velocity)
    {
        auto engine = std::make_unique<FacetEngine>();
        auto& g = *engine;
        g.prepare(48000);
        g.inputNote(1, 27, .8f, false);
        g.inputNote(string + 2, g.stringOpenMidi(string) + fret, velocity, false);
        return renderWindow(g, 14400);
    };
    auto relativeTail = [&](const std::vector<float>& audio)
    {
        return rmsRange(audio, 4800, 9600) / rmsRange(audio, 720, 2880);
    };
    const auto bass = mutedNote(0, 0, .70f);
    const auto fretted = mutedNote(0, 14, .70f);
    const auto treble = mutedNote(5, 0, .70f);
    require(relativeTail(bass) > 3. * relativeTail(fretted)
         && relativeTail(bass) > 3. * relativeTail(treble), "Palm contact scales with length and string inertia");

    // Hann-windowed quadrature measures a partial independently of pluck phase.
    auto partial = [](const std::vector<float>& audio, int start, int end, double hz)
    {
        std::complex<double> sum{};
        for (int i = start; i < end; ++i)
        {
            const double window = .5 - .5 * std::cos(6.28318530718 * (i - start) / (end - start));
            sum += double(audio[i]) * window * std::polar(1., 6.28318530718 * hz * i / 48000.);
        }
        return std::abs(sum) / (end - start);
    };
    const double bassHz = 440. * std::exp2((41. - 69.) / 12.);
    auto fourthToFirst = [&](int start, int end)
    {
        return partial(bass, start, end, 4. * bassHz) / partial(bass, start, end, bassHz);
    };
    require(fourthToFirst(4800, 9600) < .5 * fourthToFirst(720, 2880), "Palm absorbs upper partials first");

    const auto soft = mutedNote(2, 5, .48f), hard = mutedNote(2, 5, .94f);
    const double attackShift = diffRatio(hard, 0, 720) / diffRatio(soft, 0, 720);
    const double bodyShift = diffRatio(hard, 960, 2880) / diffRatio(soft, 960, 2880);
    require(attackShift > 1.2 && std::abs(std::log(bodyShift)) < .5 * std::log(attackShift),
            "Velocity should brighten the pick more than the ringing body");

    for (int string = 0; string < 6; ++string)
    {
        const auto ghost = mutedNote(string, 5, .20f), accent = mutedNote(string, 5, .95f);
        require(rmsRange(accent, 0, 4800) > 3.98 * rmsRange(ghost, 0, 4800),
                "Palm-muted ghost notes must sit at least 12 dB below accents");
    }

    const auto plain = mutedNote(3, 3, .80f);
    const double plainHz = 440. * std::exp2((58. - 69.) / 12.);
    auto pitchCents = [&](int start, int end)
    {
        double best = 0.;
        int cents = 0;
        for (int c = -35; c <= 65; ++c)
        {
            const double magnitude = partial(plain, start, end, plainHz * std::exp2(c / 1200.));
            if (magnitude > best) { best = magnitude; cents = c; }
        }
        return cents;
    };
    const int drop = pitchCents(240, 1440) - pitchCents(2880, 6240);
    require(drop > 5 && drop < 50, "The picked plain string relaxes toward its nominal pitch");

    // A zero knob after automation restores the latch's default contact depth.
    auto latch = std::make_unique<FacetEngine>();
    latch->prepare(48000);
    auto host = std::make_unique<FacetEngine>(*latch);
    latch->inputNote(1, 27, .8f, false);
    latch->setMute(.3f);
    latch->setMute(0.f);
    host->setMute(.68f);
    latch->inputNote(2, 46, .8f, false);
    host->inputNote(2, 46, .8f, false);
    for (int i = 0; i < 4800; ++i)
        require(std::abs(latch->tick() - host->tick()) < 1.e-6f, "Zero knob restores the default palm mute");

    for (double rate : {44100., 48000., 96000.})
        for (bool latched : {false, true})
        {
            auto engine = std::make_unique<FacetEngine>();
            auto& automated = *engine;
            automated.prepare(rate);
            if (latched) automated.inputNote(1, 27, .8f, false);
            automated.inputNote(2, 46, .8f, false);
            for (float depth : {.3f, .68f, 1.f, .3f, 0.f})
            {
                for (int i = 0; i < int(.012 * rate); ++i) automated.tick();
                auto reference = std::make_unique<FacetEngine>(automated);
                automated.setMute(depth);
                const float first = automated.tick();
                require(std::isfinite(first) && std::abs(first - reference->tick()) < 1.e-6f,
                        "Moving the palm on a ringing voice preserves instantaneous displacement");
            }
        }
}

static void checkOverlappingNotesAndDecayedSlide()
{
    FacetEngine guitar;
    guitar.prepare(48000);

    // 1. Same-pitch overlapping Note-On/Off on ch 1 must keep the newer note held until final Note-Off.
    const int s = guitar.inputNote(1, 60, .8f, false);
    require(s >= 0, "Initial note on ch 1 allocates a string");
    for (int i = 0; i < 480; ++i) guitar.tick();
    guitar.inputNote(1, 60, .85f, false); // Overlapping second note before first Note-Off.
    guitar.off(1, 60);                    // Stale Note-Off from first note.
    float peak = 0.f;
    for (int i = 0; i < 2400; ++i) peak = std::max(peak, std::abs(guitar.tick()));
    require(guitar.stringView(s).held && peak > 0.01f, "Same-pitch overlap keeps retriggered note held and audible");
    guitar.off(1, 60);                    // Final Note-Off releases the note.
    require(!guitar.stringView(s).held, "Final Note-Off releases overlapping same-pitch note");

    // 2. Same-pitch overlap on a dedicated string channel (ch 2 -> string 6).
    guitar.reset();
    require(guitar.inputNote(2, 45, .8f, false) == 0, "Dedicated ch 2 allocates low string");
    for (int i = 0; i < 240; ++i) guitar.tick();
    guitar.inputNote(2, 45, .85f, false);
    guitar.off(2, 45);
    require(guitar.stringView(0).held, "Dedicated channel same-pitch overlap survives stale Note-Off");
    guitar.off(2, 45);
    require(!guitar.stringView(0).held, "Dedicated channel final Note-Off releases note");

    guitar.reset();
    guitar.setLegatoMode(2, 80.f);
    guitar.inputNote(2, 45, .8f, false);
    guitar.inputNote(2, 45, .8f, false);
    guitar.inputNote(2, 48, .8f, false);
    guitar.off(2, 48);
    require(guitar.stringView(0).activeFret == 4, "Releasing the upper fret returns to the lower fret");
    guitar.off(2, 45);
    require(guitar.stringView(0).held, "Lower fret retains its second hold after a pull-off");
    guitar.off(2, 45);
    require(!guitar.stringView(0).held, "Final release clears the lower fret");

    // 3. Slide mode: normal soft slide still slides; decayed long-held note falls back to pluck.
    guitar.reset();
    guitar.inputNote(1, 25, .8f, false); // Slide mode.
    const int sSoft = guitar.inputNote(1, 62, .2f, false);
    for (int i = 0; i < 4800; ++i) guitar.tick(); // 100 ms
    guitar.inputNote(1, 64, .2f, false);
    require(guitar.stringView(sSoft).slideFromFret >= 0, "Normal soft slide still slides while ringing");

    guitar.reset();
    guitar.inputNote(1, 25, .8f, false); // Slide mode.
    const int sDecayed = guitar.inputNote(1, 62, .8f, false);
    for (int i = 0; i < 48000 * 14; ++i) guitar.tick(); // Decayed well below audible threshold.
    guitar.inputNote(1, 64, .8f, false);
    float decayedPeak = 0.f;
    for (int i = 0; i < 2400; ++i) decayedPeak = std::max(decayedPeak, std::abs(guitar.tick()));
    require(guitar.stringView(sDecayed).held && guitar.stringView(sDecayed).slideFromFret == -1
            && decayedPeak > 0.01f, "Overlapping slide after decayed note falls back to audible pluck");
}

static void checkTappingPullOffs()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    constexpr int string = 4;
    constexpr int channel = 6;
    constexpr int lower = 62;
    constexpr int higher = 67;
    const int lowerFret = lower - guitar.stringOpenMidi(string);
    const int higherFret = higher - guitar.stringOpenMidi(string);

    guitar.inputNote(1, 28, .8f, false); // Tapping.
    guitar.inputNote(channel, higher, .8f, false);
    require(guitar.stringView(string).activeFret == higherFret, "Tapping starts on the higher fret");
    for (int i = 0; i < 240; ++i) guitar.tick();
    guitar.inputNote(channel, lower, .8f, false);
    require(guitar.stringView(string).activeFret == lowerFret, "Overlapping lower tap immediately pulls off");
    float peak = 0.f;
    for (int i = 0; i < 2400; ++i) peak = std::max(peak, std::abs(guitar.tick()));
    require(guitar.stringView(string).held && peak > 0.01f, "Descending tapping pull-off stays held and audible");
    guitar.off(channel, higher);
    require(guitar.stringView(string).held && guitar.stringView(string).activeFret == lowerFret,
            "Releasing the previous higher note keeps the lower tap held");

    guitar.reset();
    guitar.inputNote(1, 28, .8f, false);
    guitar.inputNote(channel, lower, .8f, false);
    for (int i = 0; i < 240; ++i) guitar.tick();
    guitar.inputNote(channel, higher, .8f, false);
    require(guitar.stringView(string).activeFret == higherFret, "Tapping a higher note switches frets");
    for (int i = 0; i < 240; ++i) guitar.tick();
    guitar.off(channel, higher);
    require(guitar.stringView(string).held && guitar.stringView(string).activeFret == lowerFret,
            "Releasing the higher tap pulls off to the held lower note");
}

static void checkSustainPedal()
{
    FacetEngine guitar;
    guitar.prepare(48000);
    guitar.setSustainPedal(1, true);
    const int string = guitar.inputNote(1, 41, .8f, false);
    require(string == 0, "Sustain test starts on the low string");
    guitar.off(1, 41);
    require(guitar.stringView(string).held, "Sustain pedal holds the released note");
    guitar.setSustainPedal(1, false);
    require(!guitar.stringView(string).held, "Pedal up releases the sustained note");

    guitar.setStrum(true, 30.f);
    guitar.setSustainPedal(1, true);
    guitar.inputNote(1, 41, .8f, false);
    guitar.inputNote(1, 46, .8f, false);
    guitar.off(1, 41);
    guitar.off(1, 46);
    guitar.inputNote(1, strumDownNote, .9f, false);
    float peak = 0.f;
    for (int i = 0; i < 512; ++i)
        peak = std::max(peak, std::abs(guitar.tick()));
    require(peak > .01f && guitar.stringView(0).held && guitar.stringView(1).held,
            "Strum sounds the chord held by the sustain pedal");
    guitar.setSustainPedal(1, false);
    require(!guitar.stringView(0).held && !guitar.stringView(1).held,
            "Pedal up releases the strummed voices");
    guitar.inputNote(1, strumDownNote, .9f, false);
    for (int i = 0; i < 2048; ++i) guitar.tick();
    require(!guitar.stringView(0).held && !guitar.stringView(1).held,
            "Pedal up removes released keys from the next strum");

    guitar.reset();
    guitar.setSustainPedal(1, true);
    guitar.inputNote(1, 41, .8f, false);
    guitar.inputNote(1, 41, .8f, false);
    guitar.off(1, 41);
    guitar.inputNote(1, strumDownNote, .9f, false);
    guitar.tick();
    guitar.setSustainPedal(1, false);
    require(guitar.stringView(0).held, "Pedal up keeps the overlapping key in the chord");
    guitar.inputNote(1, strumDownNote, .9f, false);
    guitar.tick();
    require(guitar.stringView(0).held, "The overlapping key still sounds on the next stroke");
    guitar.off(1, 41);
    require(!guitar.stringView(0).held, "Final release damps the overlapping strum key");

    guitar.setStrum(false, 32.f);
    guitar.reset();
    guitar.setSustainPedal(1, true);
    guitar.inputNote(1, 60, .8f, false);
    guitar.off(1, 60);
    guitar.inputNote(1, 60, .8f, false);
    guitar.off(1, 60);
    require(guitar.stringView(4).held, "Pedal holds retriggered same-pitch note");
    guitar.setSustainPedal(1, false);
    require(!guitar.stringView(4).held, "Pedal up releases retriggered same-pitch note");

    guitar.reset();
    guitar.setMelodyFirst(true);
    guitar.inputNote(1, 41, .8f, false);
    guitar.inputNote(1, 41, .85f, false);
    guitar.off(1, 41);
    require(guitar.stringView(0).held, "Melody First same-sample overlap survives first Note-Off");
    guitar.off(1, 41);
    require(!guitar.stringView(0).held, "Melody First final Note-Off releases same-sample overlap");
}

static void checkGuitarSustainModels()
{
    constexpr int sampleRate = 48000;
    const auto render = [sampleRate](bool legacy, int articulation)
    {
        FacetEngine guitar;
        guitar.prepare(sampleRate);
        guitar.setLegacySustain(legacy);
        guitar.inputNote(1, articulation, .8f, false);
        guitar.inputNote(1, 64, .8f, false);
        std::vector<float> audio(12000);
        for (auto& sample : audio) sample = guitar.tick();
        return audio;
    };
    const auto meanSquare = [](const auto& audio, int start, int length)
    {
        double energy = 0.;
        for (int i = start; i < start + length; ++i)
            energy += static_cast<double>(audio[i]) * audio[i];
        return energy / length;
    };
    const auto partialEnergy = [sampleRate](const auto& audio, int harmonic)
    {
        constexpr int start = 960, length = 4096;
        const double phaseStep = 2. * 3.141592653589793 * 440. * std::exp2((64. - 69.) / 12.) * harmonic / sampleRate;
        double real = 0., imag = 0.;
        for (int i = 0; i < length; ++i)
        {
            const double window = .5 - .5 * std::cos(2. * 3.141592653589793 * i / (length - 1));
            const double value = audio[start + i] * window;
            real += value * std::cos(phaseStep * i);
            imag += value * std::sin(phaseStep * i);
        }
        return real * real + imag * imag;
    };

    const auto modern = render(false, 26);
    const auto legacy = render(true, 26);
    const double modernFundamental = partialEnergy(modern, 1);
    const double legacyFundamental = partialEnergy(legacy, 1);
    require(modernFundamental > 0. && legacyFundamental > 0., "Both Sustain models must render a fundamental");
    const double modernSpectrum = partialEnergy(modern, 5) / modernFundamental;
    const double legacySpectrum = partialEnergy(legacy, 5) / legacyFundamental;
    require(std::abs(modernSpectrum - legacySpectrum) > .05 * std::max(modernSpectrum, legacySpectrum),
            "Sustain models must have distinct relative harmonic levels");
    const double modernDecay = meanSquare(modern, 9600, 2400) / meanSquare(modern, 960, 2400);
    const double legacyDecay = meanSquare(legacy, 9600, 2400) / meanSquare(legacy, 960, 2400);
    require(std::abs(modernDecay - legacyDecay) > .025 * std::max(modernDecay, legacyDecay),
            "Sustain models must have distinct decay envelopes");

    const auto palm = render(false, 27);
    require(meanSquare(palm, 0, 2400) > 0. && palm == render(true, 27),
            "Full Palm Mute must be sample-identical on both guitars");
    require(render(false, 28) == render(true, 28), "Tapping must be sample-identical on both guitars");
}

#if defined(FACET_CHECK_PROCESSOR_STATE)
static void checkGuitarModelState()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto findModel = [](juce::AudioProcessor& processor) -> juce::AudioParameterChoice&
    {
        for (auto* parameter : processor.getParameters())
            if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(parameter);
                choice && choice->paramID == "guitarModel")
                return *choice;
        throw std::runtime_error("Missing guitarModel choice parameter");
    };

    std::unique_ptr<juce::AudioProcessor> source(createPluginFilter()), restored(createPluginFilter());
    auto& sourceModel = findModel(*source);
    auto& restoredModel = findModel(*restored);
    require(sourceModel.choices.size() == 2 && sourceModel.getIndex() == 0 && sourceModel.isAutomatable(),
            "Guitar model must be an automatable two-choice parameter defaulting to Guitar 1");
    sourceModel.setValueNotifyingHost(1.f);
    require(sourceModel.getIndex() == 1, "Host parameter change must select Guitar 2");
    juce::MemoryBlock data;
    source->getStateInformation(data);
    restored->setStateInformation(data.getData(), static_cast<int>(data.getSize()));
    require(restoredModel.getIndex() == 1, "Saved state must restore Guitar 2");

    auto xml = juce::AudioProcessor::getXmlFromBinary(data.getData(), static_cast<int>(data.getSize()));
    require(xml != nullptr, "Guitar model state must contain valid XML");
    auto oldState = juce::ValueTree::fromXml(*xml);
    auto model = oldState.getChildWithProperty("id", "guitarModel");
    require(model.isValid(), "Saved state must include the guitarModel parameter");
    oldState.removeChild(model, nullptr);
    juce::AudioProcessor::copyXmlToBinary(*oldState.createXml(), data);
    restored->setStateInformation(data.getData(), static_cast<int>(data.getSize()));
    require(restoredModel.getIndex() == 0, "Older state must reset a previously selected Guitar 2 to Guitar 1");
}
#endif

static void checkRecorderAndTab()
{
    FacetRecorder recorder;
    recorder.setArmed(true);
    recorder.prepareBlock(0.0, 120.0, true, 0.0);
    recorder.noteOn(0.0, 1, 64, 0.9f, 5, 0, 64, 0, 0, 0, 0.0);
    recorder.noteOn(0.125, 1, 67, 0.9f, 5, 3, 64, 0, 1, 0, 0.125);
    recorder.noteOff(0.5, 1, 67, 0.5);
    recorder.noteOff(1.0, 1, 64, 1.0);

    const auto take = recorder.copy();
    require(take.events.size() == 4, "recorder should publish one event per captured message");
    require(take.events[0].kind == 0 && take.events[0].string == 5 && take.events[0].fret == 0,
            "recorder should keep the string and fret the engine chose");
    require(take.bpm == 120.0, "recorder should follow the host tempo");
    require(take.events[1].beat == 0.25, "recorded beats should follow the host transport position");

    const auto notes = facet_tab::notesFromEvents(take.events);
    require(notes.size() == 2, "each note-on needs a matching note");
    require(notes[0].startBeat == 0.0 && notes[0].endBeat == 2.0, "the first note should end where its note-off landed");
    require(notes[1].legato == 1, "the second note should keep its legato mode");

    facet_tab::Input input;
    input.notes = notes;
    input.capturedAt = "2026-12-13 19:00";
    const auto tab = facet_tab::buildTab(input);
    require(tab.ok, "a two note take should produce a tab");
    require(tab.text.find("# tuning (low to high): F2 A2 C3 G3 C4 E4") != std::string::npos,
            "the tab should print the tuning it captured");
    require(tab.text.find("0h--") != std::string::npos, "a legato fret change should be marked as a hammer-on");
    require(tab.text.find("starts at bar 1") != std::string::npos, "musical time should be aligned to the first bar");
    require(tab.text.find("\nE4 |") != std::string::npos && tab.text.find("\nF2 |") != std::string::npos,
            "the tab should render one row per string");

    facet_tab::Input empty;
    const auto noTake = facet_tab::buildTab(empty);
    require(!noTake.ok && !noTake.error.empty(), "an empty take should be rejected with a message");

    // Without a transport position the tab falls back to relative timing.
    FacetRecorder freeTime;
    freeTime.setArmed(true);
    freeTime.prepareBlock(0.0, 120.0, false, 0.0);
    freeTime.noteOn(0.0, 1, 40, 0.8f, 0, 4, 36, 0, 0, 0, 0.0);
    freeTime.noteOff(0.5, 1, 40, 0.5);
    const auto freeTake = freeTime.copy();
    const auto freeNotes = facet_tab::notesFromEvents(freeTake.events);
    require(freeNotes.size() == 1 && freeNotes[0].startBeat < 0.0, "a free running take has no host beats");
    facet_tab::Input freeInput;
    freeInput.notes = freeNotes;
    const auto freeTab = facet_tab::buildTab(freeInput);
    require(freeTab.ok && freeTab.text.find("relative timing") != std::string::npos,
            "a take without transport should still export using relative timing");

    // Disarming stops capture but keeps the take on screen.
    recorder.setArmed(false);
    recorder.prepareBlock(2.0, 120.0, true, 4.0);
    recorder.noteOn(2.0, 1, 60, 0.9f, 2, 1, 59, 0, 0, 0, 0.0);
    require(recorder.copy().events.size() == 4, "disarming should stop capturing new events");

    // The printed score is a real PDF, not ASCII art.
    const auto layout = facet_tab::layoutTab(input);
    const auto pdf = facet_pdf::render(layout);
    require(!pdf.empty(), "a recorded take should render a PDF");
    require(pdf.rfind("%PDF-1.4", 0) == 0, "the export should start with a PDF header");
    require(pdf.find("%%EOF") != std::string::npos, "the export should end with a PDF trailer");
    require(pdf.find("/Type /Page") != std::string::npos, "the PDF should contain at least one page");
    require(pdf.find("/BaseFont /Helvetica") != std::string::npos, "the PDF should embed standard Helvetica");
    require(pdf.find("Tuning F2  A2  C3  G3  C4  E4") != std::string::npos, "the PDF should print the tuning");
    require(pdf.find("(3) Tj") != std::string::npos, "the PDF should draw the fretted note as text");
    require(facet_pdf::render(facet_tab::Layout{}).empty(), "an empty layout should not produce a PDF");
}

int main()
{
    try
    {
        checkGuitarSustainModels();
#if defined(FACET_CHECK_PROCESSOR_STATE)
        checkGuitarModelState();
#endif
        checkFacetRouting();
        checkFacetStrum();
        checkDeferredStrum();
        checkPartialStrokesAndTransitions();
        checkKeyboardStringIntent();
        checkSingleSlideMode();
        checkMomentaryLegato();
        checkFacetCapo();
        checkFacetPalmMute();
        checkSustainPedal();
        checkOverlappingNotesAndDecayedSlide();
        checkTappingPullOffs();
        checkRecorderAndTab();
    }
    catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
