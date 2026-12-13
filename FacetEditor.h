#pragma once

#include "FretboardState.h"
#include "FacetKeyswitchMap.h"
#include "FacetL10n.h"
#include "FacetRecorder.h"
#include "FacetTab.h"
#include "FacetPdf.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>

namespace guitar_ui
{
// Windows ships Segoe UI / Consolas / Segoe Script; macOS ships Helvetica Neue / Menlo /
// Snell Roundhand. Chinese still falls back to the system CJK font on both platforms.
#if JUCE_MAC
inline constexpr const char* uiFontFamily     = "Helvetica Neue";
inline constexpr const char* monoFontFamily   = "Menlo";
inline constexpr const char* scriptFontFamily = "Snell Roundhand";
#else
inline constexpr const char* uiFontFamily     = "Segoe UI";
inline constexpr const char* monoFontFamily   = "Consolas";
inline constexpr const char* scriptFontFamily = "Segoe Script";
#endif

struct Palette
{
    static constexpr uint32_t bgTop          = 0xfff7f6f3;
    static constexpr uint32_t bgBottom       = 0xffeceae4;
    static constexpr uint32_t cardBg         = 0xffffffff;
    static constexpr uint32_t cardSubtle     = 0xfff4f2ed;
    static constexpr uint32_t border         = 0xffdcd8cf;
    static constexpr uint32_t borderStrong   = 0xffc4bfb4;

    static constexpr uint32_t inkPrimary     = 0xff1e232b;
    static constexpr uint32_t inkSecondary   = 0xff5a616e;
    static constexpr uint32_t inkMuted       = 0xff8d94a0;

    static constexpr uint32_t amber          = 0xffd97706;
    static constexpr uint32_t amberBright    = 0xfff59e0b;
    static constexpr uint32_t amberSoft      = 0xfffef3c7;
    static constexpr uint32_t sky            = 0xff0284c7;
    static constexpr uint32_t skyBright      = 0xff38bdf8;
    static constexpr uint32_t emerald        = 0xff059669;
    static constexpr uint32_t emeraldBright  = 0xff10b981;
    static constexpr uint32_t rose           = 0xffe11d48;
    static constexpr uint32_t roseBright     = 0xfff43f5e;

    static constexpr uint32_t bodyLight      = 0xffdfd8d1;
    static constexpr uint32_t bodyMid        = 0xffcfc6be;
    static constexpr uint32_t bodyShade      = 0xffb9afa6;
    static constexpr uint32_t cyanBodyLight  = 0xff7ac2c6;
    static constexpr uint32_t cyanBodyMid    = 0xff6fb9be;
    static constexpr uint32_t cyanBodyShade  = 0xff65afb4;
    static constexpr uint32_t cyanBodyEdge   = 0xff4d9298;
    static constexpr uint32_t whitePgLight   = 0xfffdfcf9;
    static constexpr uint32_t whitePgMid     = 0xfff3f1ea;
    static constexpr uint32_t whitePgShade   = 0xffe4e1d7;
    static constexpr uint32_t whitePgPly     = 0xff3b4750;
    static constexpr uint32_t mapleLight     = 0xffe8dac2;
    static constexpr uint32_t mapleMid       = 0xffd8c4a4;
    static constexpr uint32_t mapleEdge      = 0xffbda785;
    static constexpr uint32_t rosewoodTop    = 0xff352823;
    static constexpr uint32_t rosewoodMid    = 0xff281e1a;
    static constexpr uint32_t rosewoodBot    = 0xff1e1613;
    static constexpr uint32_t nutIvory       = 0xfff2ede2;
    static constexpr uint32_t inlayPearl     = 0xffe3ddd0;
    static constexpr uint32_t chromeLight    = 0xfff6f8fb;
    static constexpr uint32_t chromeMid      = 0xffcdd3dd;
    static constexpr uint32_t chromeDark     = 0xff8f97a5;
};

struct GuitarModelInfo
{
    juce::String title;
    juce::String tuningLabel;
    std::array<int, 6> openMidi{}; // index 0 = string 6 (lowest), index 5 = string 1 (highest)
    int lowMidi = 40;
    int highMidi = 88;
};

// Kontakt numbers MIDI 60 (middle C) as C3.
inline constexpr int octaveForMiddleC = 3;

inline juce::String noteName(int note, bool includeOctave = true)
{
    return juce::MidiMessage::getMidiNoteName(note, true, includeOctave, octaveForMiddleC);
}

using l10n::Language;
using l10n::tr;

inline juce::String keyswitchFullName(int midiNote, Language language)
{
    if (midiNote >= 0 && midiNote < 12)
        return l10n::fixedStrum(language, midiNote % 2 == 0, midiNote / 2, false);
    if (midiNote == FacetKeyswitchMap::strumDownHigh || midiNote == FacetKeyswitchMap::strumUpHigh)
        return l10n::fixedStrum(language, midiNote == FacetKeyswitchMap::strumDownHigh, 6, false);
    if (midiNote == 19) return tr(language, l10n::nextHammer);
    if (midiNote == 20) return tr(language, l10n::nextSlide);
    if (midiNote == 29) return tr(language, l10n::automaticString);
    if (midiNote >= 30 && midiNote <= 35) return l10n::lockString(language, 36 - midiNote);

    l10n::Text action;
    switch (midiNote)
    {
        case holdHammerKey: action = l10n::hammerHold; break;
        case holdSlideKey: action = l10n::slideHold; break;
        case strumDownNote: action = l10n::strumDownMode; break;
        case strumUpNote: action = l10n::strumUpMode; break;
        case 23: action = l10n::legatoOffAction; break;
        case 24: action = l10n::legatoHammerAction; break;
        case 25: action = l10n::legatoSlideAction; break;
        case 26: action = l10n::sustainAction; break;
        case 27: action = l10n::palmMuteAction; break;
        case 28: action = l10n::tappingAction; break;
        default: return {};
    }
    return noteName(midiNote) + "  |  " + tr(language, action);
}

inline juce::String keyswitchActionName(int action, Language language)
{
    const auto full = keyswitchFullName(action, language);
    return full.contains("  |  ") ? full.fromFirstOccurrenceOf("  |  ", false, false) : full;
}

template <typename Populate>
void rebuildCombo(juce::ComboBox& box, Populate populate)
{
    const int selectedId = box.getSelectedId();
    box.hidePopup();
    box.clear(juce::dontSendNotification);
    populate(box);
    box.setSelectedId(selectedId, juce::dontSendNotification);
}

inline void drawSettingsCard(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& heading)
{
    g.setColour(juce::Colour(Palette::cardBg));
    g.fillRoundedRectangle(bounds, 10.f);
    g.setColour(juce::Colour(Palette::border));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 10.f, 1.f);
    g.setColour(juce::Colour(Palette::inkPrimary));
    g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 12.f, juce::Font::bold)));
    g.drawText(heading, bounds.withHeight(34.f).reduced(18.f, 0.f).toNearestInt(), juce::Justification::centredLeft);
    g.setColour(juce::Colour(Palette::border));
    g.drawHorizontalLine(static_cast<int>(bounds.getY() + 34.f), bounds.getX() + 16.f, bounds.getRight() - 16.f);
}

class LightGuitarLook final : public juce::LookAndFeel_V4
{
public:
    LightGuitarLook()
    {
        setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(Palette::bgTop));
        setColour(juce::Label::textColourId, juce::Colour(Palette::inkPrimary));
        setColour(juce::TextButton::buttonColourId, juce::Colour(Palette::cardBg));
        setColour(juce::TextButton::textColourOffId, juce::Colour(Palette::inkPrimary));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(Palette::cardBg));
        setColour(juce::ComboBox::textColourId, juce::Colour(Palette::inkPrimary));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(Palette::border));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(Palette::inkSecondary));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(Palette::cardBg));
        setColour(juce::PopupMenu::textColourId, juce::Colour(Palette::inkPrimary));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(Palette::amberSoft));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colour(Palette::inkPrimary));
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(Palette::inkPrimary));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    }

    juce::Font getComboBoxFont(juce::ComboBox& combo) override
    {
        if (combo.getProperties().contains("keyswitchNote"))
            return juce::Font(juce::FontOptions(monoFontFamily, 13.5f, juce::Font::bold));
        return LookAndFeel_V4::getComboBoxFont(combo);
    }

    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        g.setColour(juce::Colour(Palette::cardBg));
        g.fillRoundedRectangle(0.5f, 0.5f, static_cast<float>(w) - 1.f, static_cast<float>(h) - 1.f, 5.f);
        g.setColour(juce::Colour(Palette::border));
        g.drawRoundedRectangle(0.5f, 0.5f, static_cast<float>(w) - 1.f, static_cast<float>(h) - 1.f, 5.f, 1.f);
        juce::Path arrow;
        arrow.startNewSubPath(static_cast<float>(w - 16), h * 0.42f);
        arrow.lineTo(static_cast<float>(w - 11), h * 0.60f);
        arrow.lineTo(static_cast<float>(w - 6), h * 0.42f);
        g.setColour(juce::Colour(Palette::inkSecondary));
        g.strokePath(arrow, juce::PathStrokeType(1.4f));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float startAngle, float endAngle, juce::Slider& slider) override
    {
        const float size = static_cast<float>(std::min(width, height));
        const float radius = std::max(8.f, size * 0.5f - 6.f);
        const float cx = x + width * 0.5f;
        const float cy = y + height * 0.5f;
        const float angle = startAngle + sliderPos * (endAngle - startAngle);
        const float alpha = slider.isEnabled() ? 1.f : 0.4f;

        const juce::Colour accent = slider.getProperties().contains("accentColour")
            ? juce::Colour(static_cast<uint32_t>(static_cast<int>(slider.getProperties()["accentColour"])))
            : juce::Colour(Palette::amber);

        g.setColour(juce::Colour(Palette::borderStrong).withMultipliedAlpha(alpha));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startAngle + (static_cast<float>(i) / 10.f) * (endAngle - startAngle);
            const float r0 = radius + 2.f;
            const float r1 = radius + (i % 5 == 0 ? 5.f : 3.2f);
            g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0,
                       cx + std::sin(a) * r1, cy - std::cos(a) * r1, i % 5 == 0 ? 1.3f : 0.9f);
        }

        juce::Path track;
        track.addCentredArc(cx, cy, radius, radius, 0.f, startAngle, endAngle, true);
        g.setColour(juce::Colour(Palette::border).withMultipliedAlpha(alpha));
        g.strokePath(track, juce::PathStrokeType(3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valueArc;
        valueArc.addCentredArc(cx, cy, radius, radius, 0.f, startAngle, angle, true);
        g.setColour(accent.withMultipliedAlpha(alpha));
        g.strokePath(valueArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float capR = radius * 0.72f;
        g.setColour(juce::Colours::black.withAlpha(0.10f * alpha));
        g.fillEllipse(cx - capR, cy - capR + 2.f, capR * 2.f, capR * 2.f);

        juce::ColourGradient capGrad(juce::Colour(0xffffffff), cx, cy - capR,
                                     juce::Colour(0xffe5e2dc), cx, cy + capR, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.f, capR * 2.f);
        g.setColour(juce::Colour(Palette::borderStrong).withMultipliedAlpha(alpha));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.f, capR * 2.f, 1.f);

        g.setColour(accent.withMultipliedAlpha(alpha));
        g.drawLine(cx + std::sin(angle) * (capR * 0.25f), cy - std::cos(angle) * (capR * 0.25f),
                   cx + std::sin(angle) * (capR * 0.84f), cy - std::cos(angle) * (capR * 0.84f), 2.2f);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        const float cy = static_cast<float>(y) + static_cast<float>(h) * 0.5f;
        const float alpha = slider.isEnabled() ? 1.f : 0.4f;
        const auto accent = juce::Colour(static_cast<uint32_t>(static_cast<int>(
            slider.getProperties().getWithDefault("accentColour", static_cast<int>(Palette::sky)))));
        g.setColour(juce::Colour(Palette::border).withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(static_cast<float>(x), cy - 2.f, static_cast<float>(w), 4.f, 2.f);
        g.setColour(accent.withMultipliedAlpha(alpha));
        g.fillRoundedRectangle(static_cast<float>(x), cy - 2.f, std::max(0.f, pos - static_cast<float>(x)), 4.f, 2.f);
        g.setColour(juce::Colour(Palette::cardBg).withMultipliedAlpha(alpha));
        g.fillEllipse(pos - 6.5f, cy - 6.5f, 13.f, 13.f);
        g.setColour(accent.withMultipliedAlpha(alpha));
        g.drawEllipse(pos - 6.5f, cy - 6.5f, 13.f, 13.f, 2.f);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour&,
                              bool isOver, bool isDown) override
    {
        if (button.getProperties().contains("gearIcon")) return;

        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        const bool toggled = button.getToggleState();
        const bool isTab = button.getProperties().contains("navTab");
        const juce::Colour accent = button.getProperties().contains("accentColour")
            ? juce::Colour(static_cast<uint32_t>(static_cast<int>(button.getProperties()["accentColour"])))
            : juce::Colour(Palette::amber);

        juce::Colour bg = isTab ? juce::Colour(Palette::cardSubtle) : juce::Colour(Palette::cardBg);
        if (isTab && toggled) bg = juce::Colour(Palette::cardBg);
        else if (isDown) bg = accent.withAlpha(0.22f);
        else if (toggled) bg = accent.withAlpha(0.12f);
        else if (isOver) bg = juce::Colour(Palette::cardSubtle);

        g.setColour(bg);
        g.fillRoundedRectangle(bounds, 6.f);
        g.setColour(toggled ? accent.withAlpha(0.85f)
                            : juce::Colour(isOver ? Palette::borderStrong : Palette::border));
        g.drawRoundedRectangle(bounds, 6.f, toggled ? 1.4f : 1.f);

        if (button.getProperties().contains("ledPill"))
        {
            auto led = juce::Rectangle<float>(bounds.getCentreX() - 12.f, bounds.getBottom() - 4.5f, 24.f, 2.4f);
            g.setColour(toggled ? accent : juce::Colour(Palette::border));
            g.fillRoundedRectangle(led, 1.2f);
        }
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button, bool isOver, bool isDown) override
    {
        const bool toggled = button.getToggleState();
        const bool hasKey = button.getProperties().contains("keyLabel");
        const int sidePadding = button.getWidth() <= 30 ? 3 : 8;
        auto area = button.getLocalBounds().reduced(sidePadding, 2);
        const juce::Colour accent = button.getProperties().contains("accentColour")
            ? juce::Colour(static_cast<uint32_t>(static_cast<int>(button.getProperties()["accentColour"])))
            : juce::Colour(Palette::amber);

        g.setColour(juce::Colour(toggled ? Palette::inkPrimary : Palette::inkSecondary)
                        .withAlpha(button.isEnabled() ? 1.f : 0.38f));

        if (button.getProperties().contains("gearIcon"))
        {
            const auto centre = button.getLocalBounds().toFloat().getCentre();
            juce::Path gear;
            for (int point = 0; point < 32; ++point)
            {
                const float angle = juce::MathConstants<float>::twoPi * point / 32.f;
                const float radius = point % 4 < 2 ? 9.f : 7.1f;
                const auto edge = centre + juce::Point<float>{std::cos(angle), std::sin(angle)} * radius;
                if (point == 0) gear.startNewSubPath(edge);
                else gear.lineTo(edge);
            }
            gear.closeSubPath();
            gear.addEllipse(centre.x - 2.9f, centre.y - 2.9f, 5.8f, 5.8f);
            gear.setUsingNonZeroWinding(false);
            if (toggled || isOver || isDown || button.hasKeyboardFocus(false)) g.setColour(accent);
            g.fillPath(gear);
            return;
        }

        if (button.getProperties().contains("guitarSwatch"))
        {
            const auto chip = button.getLocalBounds().toFloat().reduced(4.5f);
            juce::Path chipPath;
            chipPath.addRoundedRectangle(chip, 4.f);
            {
                juce::Graphics::ScopedSaveState clip(g);
                g.reduceClipRegion(chipPath);

                // Upper-left triangle: guitar body lacquer finish
                juce::ColourGradient bodySw(
                    juce::Colour(toggled ? Palette::cyanBodyLight : Palette::bodyLight), chip.getTopLeft(),
                    juce::Colour(toggled ? Palette::cyanBodyMid : Palette::bodyMid), chip.getBottomRight(), false);
                g.setGradientFill(bodySw);
                g.fillRect(chip);

                // Lower-right triangle: pickguard material (white vs tortoiseshell)
                juce::Path pgTri;
                pgTri.startNewSubPath(chip.getRight(), chip.getY());
                pgTri.lineTo(chip.getRight(), chip.getBottom());
                pgTri.lineTo(chip.getX(), chip.getBottom());
                pgTri.closeSubPath();
                g.setColour(juce::Colour(toggled ? Palette::whitePgLight : 0xff7b200c));
                g.fillPath(pgTri);

                // Subtle diagonal ply divider
                g.setColour(juce::Colour(toggled ? Palette::whitePgPly : 0xfff1ebe0).withAlpha(0.70f));
                g.drawLine(chip.getX(), chip.getBottom(), chip.getRight(), chip.getY(), 0.9f);
                if (!toggled)
                {
                    juce::ColourGradient gloss(juce::Colours::white.withAlpha(0.24f), chip.getTopLeft(),
                                               juce::Colours::transparentWhite, chip.getCentre(), false);
                    g.setGradientFill(gloss);
                    g.fillRect(chip);
                }
            }
            g.setColour(juce::Colour(toggled ? Palette::cyanBodyEdge : Palette::borderStrong)
                            .withAlpha(isOver || isDown ? 0.95f : 0.72f));
            g.drawRoundedRectangle(chip, 4.f, 1.0f);
            return;
        }

        if (hasKey)
        {
            g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 12.f, toggled ? juce::Font::bold : juce::Font::plain)));
            g.drawText(button.getButtonText(), area.removeFromLeft(area.getWidth() - 34), juce::Justification::centredLeft);
            g.setColour(toggled ? accent : juce::Colour(Palette::inkMuted));
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 10.5f, juce::Font::bold)));
            g.drawText(button.getProperties()["keyLabel"].toString(), area, juce::Justification::centredRight);
        }
        else
        {
            g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 11.f, toggled ? juce::Font::bold : juce::Font::plain)));
            g.drawText(button.getButtonText(), area, juce::Justification::centred);
        }
    }
};

class StudioKnob final : public juce::Component
{
public:
    StudioKnob(juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
               uint32_t accentHex,
               std::function<juce::String(double)> formatter)
        : formatValue(std::move(formatter))
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                   juce::MathConstants<float>::pi * 2.75f, true);
        slider.getProperties().set("accentColour", static_cast<int>(accentHex));
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible(slider);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, paramId, slider);
    }

    void paint(juce::Graphics& g) override
    {
        auto area = getLocalBounds();
        g.setColour(juce::Colour(Palette::inkSecondary));
        g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 10.f, juce::Font::bold)));
        g.drawText(title, area.removeFromTop(16), juce::Justification::centred);

        auto valueBox = area.removeFromBottom(16);
        g.setColour(juce::Colour(Palette::inkPrimary));
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 11.f, juce::Font::bold)));
        g.drawText(formatValue ? formatValue(slider.getValue()) : juce::String(slider.getValue(), 2),
                   valueBox, juce::Justification::centred);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        area.removeFromTop(16);
        area.removeFromBottom(16);
        slider.setBounds(area.reduced(4, 0));
    }

    void setTitle(const juce::String& text)
    {
        title = text;
        slider.setTitle(text);
        repaint();
    }

    juce::Slider slider;

private:
    juce::String title;
    std::function<juce::String(double)> formatValue;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Interactive keyboard with hover labels for technique keys.
class BrightGuitarKeyboard final : public juce::MidiKeyboardComponent, public juce::SettableTooltipClient
{
public:
    BrightGuitarKeyboard(juce::MidiKeyboardState& state, const GuitarModelInfo& info)
        : MidiKeyboardComponent(state, horizontalKeyboard), model(info)
    {
        setOctaveForMiddleC(octaveForMiddleC);
        setScrollButtonsVisible(false);
        setColour(whiteNoteColourId, juce::Colour(0xffffffff));
        setColour(blackNoteColourId, juce::Colour(0xff2b303a));
        setColour(keySeparatorLineColourId, juce::Colour(Palette::border));
        setColour(mouseOverKeyOverlayColourId, juce::Colour(Palette::amberBright).withAlpha(0.24f));
        setColour(keyDownOverlayColourId, juce::Colour(Palette::amberBright).withAlpha(0.85f));
        setColour(textLabelColourId, juce::Colour(Palette::inkMuted));
    }

    std::function<void(int hoveredKey, float keyCenterX)> onHoverKeyChanged;

    void setLanguage(Language selected)
    {
        language = selected;
        refreshTooltip();
        repaint();
    }

    void setKeyswitches(const FacetKeyswitchMap::Notes& notes)
    {
        if (keyswitchNotes == notes) return;
        keyswitchNotes = notes;
        refreshTooltip();
        repaint();
    }

    juce::String keyswitchTooltip(int note, bool strumming) const
    {
        const int action = FacetKeyswitchMap::actionFor(keyswitchNotes, note, strumming);
        return action >= 0 ? noteName(note) + "  |  " + keyswitchActionName(action, language)
                           : juce::String{};
    }

    void setPerformanceState(int art, int legMode, int holdKey, int stringLock, int lowNote, int highNote, bool strumming)
    {
        if (selectedString != stringLock || activeArt != art || activeLegato != legMode || activeHoldKey != holdKey
            || lowPlayable != lowNote || highPlayable != highNote || strumMode != strumming)
        {
            selectedString = stringLock;
            activeArt = art;
            activeLegato = legMode;
            activeHoldKey = holdKey;
            strumMode = strumming;
            refreshTooltip();
            lowPlayable = lowNote;
            highPlayable = highNote;
            repaint();
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        MidiKeyboardComponent::mouseMove(e);
        updateHoveredKey(e.position);
    }

    void mouseExit(const juce::MouseEvent& e) override
    {
        MidiKeyboardComponent::mouseExit(e);
        if (hoveredMidi != -1)
        {
            hoveredMidi = -1;
            setTooltip({});
            if (onHoverKeyChanged) onHoverKeyChanged(-1, 0.f);
        }
    }

private:
    void updateHoveredKey(juce::Point<float> pos)
    {
        const int note = getNoteAtPosition(pos);
        if (note != hoveredMidi)
        {
            hoveredMidi = note;
            refreshTooltip();

            if (onHoverKeyChanged)
            {
                const float cx = note >= 0 ? getRectangleForKey(note).getCentreX() : 0.f;
                onHoverKeyChanged(note, cx);
            }
        }
    }

    int actionFor(int note) const
    {
        return FacetKeyswitchMap::actionFor(keyswitchNotes, note, strumMode);
    }

    void refreshTooltip()
    {
        const auto tooltip = keyswitchTooltip(hoveredMidi, strumMode);
        setTooltip(tooltip.isNotEmpty() ? tooltip : hoveredMidi >= 0 ? noteName(hoveredMidi) : juce::String{});
    }

    void drawKeyOverlay(int note, juce::Graphics& g, juce::Rectangle<float> area) const
    {
        if (const int midiNote = actionFor(note); midiNote >= 0)
        {
            const int slideMode = legatoForKey(midiNote);
            const bool holdKey = isHoldLegatoKey(midiNote);
            const bool isLegatoSwitch = slideMode >= 0 || (holdKey && !strumMode);
            const bool active =
                (holdKey && !strumMode && midiNote == activeHoldKey) ||
                (midiNote >= 29 && midiNote <= 35 && selectedString == midiNote - 30) ||
                (midiNote == 23 && activeLegato == 0) ||
                (midiNote == 24 && activeLegato == 1) ||
                (midiNote == 25 && activeLegato == 2) ||
                (midiNote == 26 && (activeArt == 1 || activeArt == 0)) ||
                (midiNote == 27 && activeArt == 2) ||
                (midiNote == 28 && activeArt == 3);

            const juce::Colour c = (FacetKeyswitchMap::isStrumAction(midiNote) || (midiNote < 23 && !isLegatoSwitch)) ? juce::Colour(Palette::emerald)
                : (midiNote == 23) ? juce::Colour(Palette::inkSecondary)
                : (isLegatoSwitch ? juce::Colour(Palette::sky)
                : (midiNote == 28 ? juce::Colour(Palette::emerald)
                : (midiNote == 27 ? juce::Colour(Palette::rose) : juce::Colour(Palette::amber))));

            g.setColour(c.withAlpha(active ? 0.90f : 0.28f));
            g.fillRect(area.reduced(1.f, 0.f));
            g.setColour(active ? juce::Colours::white : juce::Colour(Palette::inkPrimary));
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 9.f, juce::Font::bold)));
            const char* labels[] = {"DN", "UP", "OF", "HP", "SL", "SU", "PM", "TP", "AU", "S6", "S5", "S4", "S3", "S2", "S1"};
            const auto* label = holdKey ? (midiNote == holdHammerKey ? "HP*" : "SL*")
                : midiNote == FacetKeyswitchMap::strumDownHigh ? "DN"
                : midiNote == FacetKeyswitchMap::strumUpHigh ? "UP"
                : midiNote < 12 ? (midiNote % 2 == 0 ? "DN" : "UP")
                : midiNote == 19 ? "HP" : midiNote == 20 ? "SL"
                : labels[midiNote - strumDownNote];
            g.drawText(label, area.toNearestInt().removeFromBottom(16), juce::Justification::centred);
            return;
        }

        if (note < lowPlayable || note > highPlayable)
        {
            g.setColour(juce::Colour(0xffdfd9ce).withAlpha(0.65f));
            g.fillRect(area);
        }
    }

    void drawWhiteNote(int note, juce::Graphics& g, juce::Rectangle<float> area,
                       bool isDown, bool isOver, juce::Colour line, juce::Colour text) override
    {
        const bool inRange = note >= lowPlayable && note <= highPlayable;
        g.setColour(juce::Colour(inRange ? 0xffffffff : 0xfff0ece4));
        g.fillRect(area);
        if (isDown)
        {
            g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.88f));
            g.fillRect(area.reduced(1.f, 0.f));
        }
        else if (isOver && inRange)
        {
            g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.24f));
            g.fillRect(area);
        }
        drawKeyOverlay(note, g, area);
        g.setColour(line);
        g.drawRect(area, 0.7f);
        if (note % 12 == 0 && actionFor(note) < 0)
        {
            g.setColour(isDown ? juce::Colours::white : text);
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 9.5f, juce::Font::plain)));
            g.drawText(noteName(note),
                       area.toNearestInt().removeFromBottom(14), juce::Justification::centred);
        }
    }

    void drawBlackNote(int note, juce::Graphics& g, juce::Rectangle<float> area,
                       bool isDown, bool isOver, juce::Colour) override
    {
        const bool inRange = note >= lowPlayable && note <= highPlayable;
        g.setColour(juce::Colour(inRange ? 0xff2b303a : 0xff7e8490));
        g.fillRect(area);
        if (isDown)
        {
            g.setColour(juce::Colour(Palette::amberBright));
            g.fillRect(area.reduced(1.f, 0.f));
        }
        else if (isOver && inRange)
        {
            g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.35f));
            g.fillRect(area);
        }
        drawKeyOverlay(note, g, area);
        g.setColour(juce::Colour(0xff1e222a));
        g.drawRect(area, 0.7f);
    }

    Language language = Language::en;
    GuitarModelInfo model;
    int selectedString = -1;
    int activeArt = 0;
    int activeLegato = 1;
    int activeHoldKey = -1;
    bool strumMode = false;
    int lowPlayable = 40;
    int highPlayable = 88;
    int hoveredMidi = -1;
    FacetKeyswitchMap::Notes keyswitchNotes = FacetKeyswitchMap::defaults;
};

// Full-body guitar view with a draggable hand-position bracket.
class FullGuitarStage final : public juce::Component
{
public:
    static constexpr int kNumFrets = 24;

    FullGuitarStage(const GuitarModelInfo& info,
                    juce::AudioProcessorValueTreeState& apvts,
                    std::function<void(int stringIdx, int fret, float velocity)> onPluck,
                    std::function<void(int stringIdx, int fret)> onRelease)
        : model(info), state(apvts), pluckCallback(std::move(onPluck)), releaseCallback(std::move(onRelease))
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void setSnapshot(const FretboardSnapshot& snap, float pickupVal,
                     float volumeVal, float toneVal, float muteAmt, int handPos, int ccHand, int capo, double phase)
    {
        snapshot = snap;
        pickupValue = pickupVal;
        volumeValue = volumeVal;
        toneValue = toneVal;
        palmMute = muteAmt;
        handPosition = std::clamp(handPos, 0, 20);
        handPosCc = ccHand;
        capoFret = std::clamp(capo, 0, 12);
        animPhase = phase;
        repaint();
    }

    void setLanguage(Language selected)
    {
        language = selected;
        repaint();
    }

    void setShowNoteNames(bool showNotes)
    {
        showNoteNames = showNotes;
        repaint();
    }

    void setHeadstockLeft(bool left)
    {
        if (headstockLeft == left) return;
        headstockLeft = left;
        if (!getLocalBounds().isEmpty())
            computeGeometry(getLocalBounds().toFloat());
        repaint();
    }

    bool isHeadstockLeft() const noexcept { return headstockLeft; }

    // Guitar 1 (false, default): Natural finish, New Sustain.
    // Guitar 2 (true): Cyan lacquer & white pickguard Telecaster, Legacy Sustain.
    void setLegacyGuitarFinish(bool legacy)
    {
        if (legacyGuitarFinish == legacy) return;
        legacyGuitarFinish = legacy;
        repaint();
    }

    bool isLegacyGuitarFinish() const noexcept { return legacyGuitarFinish; }

    void resized() override
    {
        if (!getLocalBounds().isEmpty())
            computeGeometry(getLocalBounds().toFloat());
    }

    void paint(juce::Graphics& g) override
    {
        auto full = getLocalBounds().toFloat();
        computeGeometry(full);

        g.setColour(juce::Colour(Palette::cardBg));
        g.fillRoundedRectangle(full, 10.f);
        g.setColour(juce::Colour(Palette::border));
        g.drawRoundedRectangle(full.reduced(0.5f), 10.f, 1.f);

        juce::ColourGradient stageBg(juce::Colour(0xfffbfaf8), full.getX(), full.getY(),
                                     juce::Colour(0xfff2f0ea), full.getX(), full.getBottom(), false);
        g.setGradientFill(stageBg);
        g.fillRoundedRectangle(full.reduced(1.5f), 9.f);

        drawGuitarBody(g);
        drawPickguard(g);
        drawHeadstock(g);
        drawFretboardWood(g);
        drawInlaysAndFrets(g);
        drawPickupsAndBridge(g);
        drawControlPlate(g);
        drawFretRuler(g);
        drawExternalHandPositionBracket(g);
        drawHoverHighlight(g);
        drawStrings(g);
        drawCapo(g);
        drawActiveFretMarkers(g);
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        const auto pos = e.position;
        HoverControl hc = hitTestHardware(pos);
        int s = -1, f = -1;
        if (hc == HoverControl::none)
            hitTestFretOrBodyString(pos, s, f);

        if (hc != hoverControl || s != hoverString || f != hoverFret)
        {
            hoverControl = hc;
            hoverString = s;
            hoverFret = f;
            if (hc == HoverControl::pickupSwitch || hc == HoverControl::handPosBracket || hc == HoverControl::capoBar)
                setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
            else if (hc == HoverControl::volumeKnob || hc == HoverControl::toneKnob)
                setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
            else
                setMouseCursor(juce::MouseCursor::PointingHandCursor);
            repaint();
        }
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        hoverControl = HoverControl::none;
        hoverString = hoverFret = -1;
        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!e.mods.isLeftButtonDown()) return;
        const auto pos = e.position;

        const auto hc = hitTestHardware(pos);
        if (hc != HoverControl::none)
        {
            activeDrag = hc;
            dragStartY = pos.y;
            if (hc == HoverControl::pickupSwitch)
            {
                beginParamGesture("pickup");
                updateSwitchFromX(pos.x);
            }
            else if (hc == HoverControl::handPosBracket)
            {
                beginParamGesture("handPos");
                updateHandPosFromX(pos.x);
            }
            else if (hc == HoverControl::capoBar)
            {
                beginParamGesture("capoFret");
                updateCapoFromX(pos.x);
            }
            else if (hc == HoverControl::volumeKnob)
            {
                beginParamGesture("volume");
                dragStartValue = volumeValue;
            }
            else if (hc == HoverControl::toneKnob)
            {
                beginParamGesture("tone");
                dragStartValue = toneValue;
            }
            repaint();
            return;
        }

        int s = -1, f = -1;
        if (hitTestFretOrBodyString(pos, s, f))
        {
            dragString = s;
            dragFret = f;
            if (pluckCallback) pluckCallback(s, f, 0.84f);
            repaint();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        const auto pos = e.position;
        if (activeDrag == HoverControl::pickupSwitch)
        {
            updateSwitchFromX(pos.x);
            repaint();
            return;
        }
        if (activeDrag == HoverControl::handPosBracket)
        {
            updateHandPosFromX(pos.x);
            repaint();
            return;
        }
        if (activeDrag == HoverControl::capoBar)
        {
            updateCapoFromX(pos.x);
            repaint();
            return;
        }
        if (activeDrag == HoverControl::volumeKnob || activeDrag == HoverControl::toneKnob)
        {
            const float delta = (dragStartY - pos.y) / 110.f;
            const float next = std::clamp(dragStartValue + delta, 0.f, 1.f);
            setParamNormalized(activeDrag == HoverControl::volumeKnob ? "volume" : "tone", next);
            repaint();
            return;
        }

        if (dragString < 0) return;
        int s = -1, f = -1;
        if (hitTestFretOrBodyString(pos, s, f) && (s != dragString || f != dragFret))
        {
            if (releaseCallback) releaseCallback(dragString, dragFret);
            dragString = s;
            dragFret = f;
            hoverString = s;
            hoverFret = f;
            if (pluckCallback) pluckCallback(s, f, 0.78f);
            repaint();
        }
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (activeDrag != HoverControl::none)
        {
            if (activeDrag == HoverControl::pickupSwitch) endParamGesture("pickup");
            else if (activeDrag == HoverControl::handPosBracket) endParamGesture("handPos");
            else if (activeDrag == HoverControl::capoBar) endParamGesture("capoFret");
            else if (activeDrag == HoverControl::volumeKnob) endParamGesture("volume");
            else if (activeDrag == HoverControl::toneKnob) endParamGesture("tone");
            activeDrag = HoverControl::none;
            repaint();
            return;
        }
        if (dragString >= 0)
        {
            if (releaseCallback) releaseCallback(dragString, dragFret);
            dragString = dragFret = -1;
            repaint();
        }
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        const auto hc = hitTestHardware(e.position);
        if (hc == HoverControl::volumeKnob) setParamComplete("volume", 0.85f);
        else if (hc == HoverControl::toneKnob) setParamComplete("tone", 1.0f);
        else if (hc == HoverControl::pickupSwitch) setParamComplete("pickup", 0.0f);
        else if (hc == HoverControl::handPosBracket) setParamComplete("handPos", 0.0f);
    }

private:
    Language language = Language::en;
    enum class HoverControl { none, pickupSwitch, volumeKnob, toneKnob, handPosBracket, capoBar };

    GuitarModelInfo model;
    juce::AudioProcessorValueTreeState& state;
    std::function<void(int, int, float)> pluckCallback;
    std::function<void(int, int)> releaseCallback;

    FretboardSnapshot snapshot{};
    float pickupValue = 0.f;
    float volumeValue = 0.85f;
    float toneValue = 1.f;
    float palmMute = 0.f;
    int handPosition = 0;
    int handPosCc = 20;
    int capoFret = 0;
    double animPhase = 0.0;
    bool showNoteNames = true;
    bool headstockLeft = true;
    bool legacyGuitarFinish = false;

    HoverControl hoverControl = HoverControl::none;
    HoverControl activeDrag = HoverControl::none;
    float dragStartY = 0.f;
    float dragStartValue = 0.f;
    int hoverString = -1, hoverFret = -1;
    int dragString = -1, dragFret = -1;

    juce::Rectangle<float> gRect;
    juce::Path bodyPath, pickguardPath, fretboardPath, headstockPath, facetDecal;
    juce::Rectangle<float> bridgePlate, controlPlate, switchSlotRect, volKnobRect, toneKnobRect;
    juce::Rectangle<float> handBracketHitTop, handBracketHitBot, capoHitRect;
    std::array<float, kNumFrets + 1> fretX{};
    std::array<juce::Point<float>, 6> tunerPostPos{};
    float nutX = 0.f, neckEndX = 0.f, bridgeSaddleX = 0.f, bridgePickupX = 0.f, neckPickupX = 0.f;
    float neckCenterY = 0.f, nutHalfH = 0.f, bodyEndHalfH = 0.f;

    float nutDir() const noexcept { return headstockLeft ? -1.f : 1.f; }
    float gx(float nx) const noexcept
    {
        return gRect.getX() + (headstockLeft ? (1.f - nx) : nx) * gRect.getWidth();
    }
    float gy(float ny) const noexcept
    {
        return gRect.getY() + (headstockLeft ? (1.f - ny) : ny) * gRect.getHeight();
    }

    static juce::Rectangle<float> rectFromEdges(float xA, float yA, float xB, float yB) noexcept
    {
        return {std::min(xA, xB), std::min(yA, yB), std::abs(xB - xA), std::abs(yB - yA)};
    }

    int currentOpenMidi(int s) const noexcept
    {
        const int live = snapshot.openMidi[static_cast<size_t>(s)];
        return live > 0 ? live : model.openMidi[static_cast<size_t>(s)];
    }

    void beginParamGesture(const char* id) { if (auto* p = state.getParameter(id)) p->beginChangeGesture(); }
    void setParamNormalized(const char* id, float norm) { if (auto* p = state.getParameter(id)) p->setValueNotifyingHost(std::clamp(norm, 0.f, 1.f)); }
    void endParamGesture(const char* id) { if (auto* p = state.getParameter(id)) p->endChangeGesture(); }
    void setParamComplete(const char* id, float norm)
    {
        if (auto* p = state.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(std::clamp(norm, 0.f, 1.f));
            p->endChangeGesture();
        }
    }

    void updateSwitchFromX(float x)
    {
        float t = std::clamp((x - switchSlotRect.getX()) / std::max(1.f, switchSlotRect.getWidth()), 0.f, 1.f);
        if (headstockLeft) t = 1.f - t;
        float target = 0.5f;
        if (t < 0.33f) target = 0.0f;
        else if (t > 0.67f) target = 1.0f;
        setParamNormalized("pickup", target);
    }

    void updateHandPosFromX(float x)
    {
        // Map x along fretboard (right = 0, left = 20) to nearest fret start position
        int bestPos = 0;
        float bestDist = 1e9f;
        for (int pos = 0; pos <= 20; ++pos)
        {
            const int endFret = std::min(kNumFrets, pos + 4);
            const float xRight = (pos == 0) ? nutX : fretX[static_cast<size_t>(pos - 1)];
            const float xLeft = fretX[static_cast<size_t>(endFret)];
            const float cx = 0.5f * (xLeft + xRight);
            const float d = std::abs(x - cx);
            if (d < bestDist) { bestDist = d; bestPos = pos; }
        }
        setParamNormalized("handPos", static_cast<float>(bestPos) / 20.f);
    }

    void updateCapoFromX(float x)
    {
        int bestFret = 1;
        float bestDist = 1e9f;
        for (int f = 1; f <= 12; ++f)
        {
            const float cx = capoBarCenterX(f);
            const float d = std::abs(x - cx);
            if (d < bestDist) { bestDist = d; bestFret = f; }
        }
        setParamNormalized("capoFret", static_cast<float>(bestFret - 1) / 11.f);
    }

    float capoBarCenterX(int fret) const noexcept
    {
        const int clamped = std::clamp(fret, 1, 12);
        const float xWire = fretX[static_cast<size_t>(clamped)];
        const float xPrev = fretX[static_cast<size_t>(clamped - 1)];
        return xWire + 0.34f * (xPrev - xWire);
    }

    int currentSwitchStep() const noexcept
    {
        if (pickupValue < 0.28f) return 0; // BRIDGE
        if (pickupValue > 0.72f) return 2; // NECK
        return 1;                          // MIDDLE
    }

    static float normalizedFretPosition(int fret) noexcept
    {
        if (fret <= 0) return 0.f;
        const float logPos = (1.f - std::pow(2.f, -static_cast<float>(fret) / 12.f)) / 0.75f;
        const float linPos = static_cast<float>(fret) / static_cast<float>(kNumFrets);
        return logPos * 0.68f + linPos * 0.32f;
    }

    float neckHalfHeightAtX(float x) const noexcept
    {
        const float denom = neckEndX - nutX;
        const float t = std::clamp((x - nutX) / (std::abs(denom) < 1.f ? 1.f : denom), 0.f, 1.f);
        return nutHalfH + t * (bodyEndHalfH - nutHalfH);
    }

    float stringYAtX(int s, float x) const noexcept
    {
        const float lo = std::min(bridgeSaddleX, nutX);
        const float hi = std::max(bridgeSaddleX, nutX);
        const float clampedX = std::clamp(x, lo, hi);
        const bool onNeck = headstockLeft ? (clampedX <= neckEndX) : (clampedX >= neckEndX);
        const float halfH = onNeck
            ? neckHalfHeightAtX(clampedX) * 0.80f
            : bodyEndHalfH * 0.80f + std::abs(clampedX - neckEndX) / std::max(1.f, std::abs(bridgeSaddleX - neckEndX)) * (bodyEndHalfH * 0.16f);
        const float t = headstockLeft ? (1.f - static_cast<float>(s) / 5.f) : (static_cast<float>(s) / 5.f);
        return (neckCenterY - halfH) + t * (halfH * 2.f);
    }

    template <size_t N>
    juce::Path buildSmoothContour(const std::array<float, N>& pts, float tension = 0.42f) const
    {
        juce::Path p;
        constexpr size_t count = N / 2;
        if (count < 3) return p;
        auto pt = [&](size_t i) -> juce::Point<float>
        {
            const size_t idx = (i % count) * 2;
            return {gx(pts[idx]), gy(pts[idx + 1])};
        };
        p.startNewSubPath(pt(0));
        for (size_t i = 0; i < count; ++i)
        {
            const auto p0 = pt((i + count - 1) % count);
            const auto p1 = pt(i);
            const auto p2 = pt((i + 1) % count);
            const auto p3 = pt((i + 2) % count);
            const auto c1 = p1 + (p2 - p0) * (tension / 3.f);
            const auto c2 = p2 - (p3 - p1) * (tension / 3.f);
            p.cubicTo(c1, c2, p2);
        }
        p.closeSubPath();
        return p;
    }

    void computeGeometry(juce::Rectangle<float> full)
    {
        const float availW = full.getWidth() - 24.f;
        const float availH = full.getHeight() - 18.f;
        const float aspect = 1024.f / 345.f;
        float gw = availW;
        float gh = gw / aspect;
        if (gh > availH)
        {
            gh = availH;
            gw = gh * aspect;
        }
        gRect = {full.getCentreX() - gw * 0.5f, full.getY() + (full.getHeight() - gh) * 0.5f, gw, gh};

        neckCenterY = gy(0.492f);
        nutX = gx(0.8037f);
        neckEndX = gx(0.3350f);
        nutHalfH = gRect.getHeight() * 0.064f;
        bodyEndHalfH = gRect.getHeight() * 0.081f;

        for (int f = 0; f <= kNumFrets; ++f)
            fretX[static_cast<size_t>(f)] = nutX - normalizedFretPosition(f) * (nutX - neckEndX);

        fretboardPath.clear();
        fretboardPath.startNewSubPath(neckEndX, neckCenterY - bodyEndHalfH);
        fretboardPath.lineTo(nutX, neckCenterY - nutHalfH);
        fretboardPath.lineTo(nutX, neckCenterY + nutHalfH);
        fretboardPath.lineTo(neckEndX, neckCenterY + bodyEndHalfH);
        fretboardPath.closeSubPath();

        static constexpr std::array<float, 102> kBodyPts {
            0.0967f, 0.0145f,  0.1260f, 0.0174f,  0.1621f, 0.0406f,  0.1836f, 0.0638f,  0.2344f, 0.1391f,
            0.2529f, 0.1536f,  0.2842f, 0.1478f,  0.3232f, 0.0986f,  0.3535f, 0.0754f,  0.3682f, 0.0754f,
            0.3877f, 0.0899f,  0.4053f, 0.1275f,  0.4141f, 0.1971f,  0.4141f, 0.2580f,  0.4062f, 0.3188f,
            0.3965f, 0.3652f,  0.3955f, 0.3920f,  0.3990f, 0.4058f,  0.3809f, 0.4058f,  0.3809f, 0.5710f,
            0.3574f, 0.5768f,  0.3457f, 0.6029f,  0.3418f, 0.6290f,  0.3477f, 0.6841f,  0.3604f, 0.7217f,
            0.4004f, 0.7681f,  0.4082f, 0.7971f,  0.4092f, 0.8290f,  0.4053f, 0.8551f,  0.3945f, 0.8783f,
            0.3770f, 0.8899f,  0.3662f, 0.8957f,  0.3496f, 0.8928f,  0.3311f, 0.8812f,  0.2842f, 0.8290f,
            0.2549f, 0.8261f,  0.2334f, 0.8464f,  0.1953f, 0.9072f,  0.1738f, 0.9333f,  0.1289f, 0.9681f,
            0.0889f, 0.9652f,  0.0566f, 0.9362f,  0.0479f, 0.9159f,  0.0254f, 0.8319f,  0.0137f, 0.7304f,
            0.0088f, 0.5942f,  0.0078f, 0.4435f,  0.0107f, 0.2696f,  0.0205f, 0.1652f,  0.0312f, 0.1130f,
            0.0547f, 0.0522f
        };
        bodyPath = buildSmoothContour(kBodyPts, 0.45f);

        static constexpr std::array<float, 70> kPickguardPts {
            0.2148f, 0.2696f,  0.2230f, 0.2520f,  0.2471f, 0.2435f,  0.2871f, 0.2493f,  0.3311f, 0.2812f,
            0.3545f, 0.3130f,  0.3682f, 0.3449f,  0.3760f, 0.3740f,  0.3809f, 0.4087f,  0.3350f, 0.4087f,
            0.3350f, 0.5710f,  0.3430f, 0.5780f,  0.3340f, 0.6116f,  0.3350f, 0.6754f,  0.3428f, 0.7159f,
            0.3525f, 0.7449f,  0.3711f, 0.7739f,  0.3896f, 0.7855f,  0.3994f, 0.8087f,  0.4004f, 0.8290f,
            0.3955f, 0.8493f,  0.3867f, 0.8638f,  0.3740f, 0.8696f,  0.3379f, 0.8638f,  0.2969f, 0.8203f,
            0.2578f, 0.8029f,  0.2334f, 0.8203f,  0.2175f, 0.8380f,  0.2175f, 0.8050f,  0.2320f, 0.7850f,
            0.2320f, 0.7150f,  0.2158f, 0.7043f,  0.2158f, 0.6348f,  0.2275f, 0.6319f,  0.2275f, 0.3760f
        };
        pickguardPath = buildSmoothContour(kPickguardPts, 0.25f);

        static constexpr std::array<float, 42> kHeadstockPts {
            0.8037f, 0.4310f,  0.8130f, 0.4220f,  0.8252f, 0.3855f,  0.8400f, 0.3960f,  0.8818f, 0.4360f,
            0.9229f, 0.4740f,  0.9580f, 0.5043f,  0.9678f, 0.5188f,  0.9727f, 0.5391f,  0.9717f, 0.5797f,
            0.9619f, 0.6116f,  0.9512f, 0.6174f,  0.9414f, 0.6087f,  0.9326f, 0.5884f,  0.9199f, 0.5884f,
            0.9033f, 0.6058f,  0.8887f, 0.6087f,  0.8750f, 0.6000f,  0.8467f, 0.5652f,  0.8223f, 0.5536f,
            0.8037f, 0.5536f
        };
        headstockPath = buildSmoothContour(kHeadstockPts, 0.35f);
        juce::GlyphArrangement lettering;
        lettering.addLineOfText(juce::Font(juce::FontOptions(scriptFontFamily, 48.f, juce::Font::bold)),
                                "Facet", 0.f, 0.f);
        facetDecal.clear();
        lettering.createPath(facetDecal);
        const float decalX = std::min(gx(0.871f), gx(0.871f + 0.074f));
        const float decalY = std::min(gy(0.532f), gy(0.532f + 0.052f));
        facetDecal.applyTransform(facetDecal.getTransformToScaleToFit(
            decalX, decalY, gRect.getWidth() * .074f, gRect.getHeight() * .052f, true));

        bridgePlate = rectFromEdges(gx(0.1245f), gy(0.3770f), gx(0.2275f), gy(0.6260f));
        bridgeSaddleX = gx(0.1450f);
        bridgePickupX = gx(0.2015f);
        neckPickupX = gx(0.3175f);

        controlPlate = rectFromEdges(gx(0.0680f), gy(0.7120f), gx(0.2315f), gy(0.8080f));
        const float knobD = controlPlate.getHeight() * 0.68f;
        const float cpCy = controlPlate.getCentreY();
        toneKnobRect = {gx(0.0910f) - knobD * 0.5f, cpCy - knobD * 0.5f, knobD, knobD};
        volKnobRect = {gx(0.1550f) - knobD * 0.5f, cpCy - knobD * 0.5f, knobD, knobD};
        switchSlotRect = rectFromEdges(gx(0.1760f), cpCy - knobD * 0.42f, gx(0.2140f), cpCy + knobD * 0.42f);

        for (int s = 0; s < 6; ++s)
        {
            const float t = static_cast<float>(s) / 5.f;
            tunerPostPos[static_cast<size_t>(s)] = {gx(0.841f + t * 0.110f), gy(0.432f + t * 0.102f)};
        }

        // External Hand Position Bracket hit areas (above and below the neck)
        const int startFret = handPosition == 0 ? capoFret : std::max(handPosition, capoFret);
        const int endFret = std::min(kNumFrets, startFret + 4);
        const float xStart = (startFret == 0) ? nutX + 6.f * nutDir() : fretX[static_cast<size_t>(startFret - 1)];
        const float xEnd = fretX[static_cast<size_t>(endFret)];
        const float xMin = std::min(xStart, xEnd);
        const float xMax = std::max(xStart, xEnd);
        const float yAbove = neckCenterY - bodyEndHalfH - 42.f;
        const float yBelow = neckCenterY + bodyEndHalfH + 8.f;
        handBracketHitTop = {xMin - 6.f, yAbove, (xMax - xMin) + 12.f, 22.f};
        handBracketHitBot = {xMin - 6.f, yBelow, (xMax - xMin) + 12.f, 22.f};

        if (capoFret > 0)
        {
            const float cx = capoBarCenterX(capoFret);
            const float halfH = neckHalfHeightAtX(cx);
            capoHitRect = {cx - 7.f, neckCenterY - halfH - 12.f, 14.f, (halfH + 12.f) * 2.f};
        }
        else
        {
            capoHitRect = {};
        }
    }

    HoverControl hitTestHardware(juce::Point<float> p) const noexcept
    {
        if (switchSlotRect.expanded(7.f).contains(p)) return HoverControl::pickupSwitch;
        if (volKnobRect.expanded(5.f).contains(p)) return HoverControl::volumeKnob;
        if (toneKnobRect.expanded(5.f).contains(p)) return HoverControl::toneKnob;
        if (capoFret > 0 && capoHitRect.expanded(4.f).contains(p)) return HoverControl::capoBar;
        if (handBracketHitTop.contains(p) || handBracketHitBot.contains(p)) return HoverControl::handPosBracket;
        return HoverControl::none;
    }

    float fretCenterX(int fret) const noexcept
    {
        if (fret <= 0) return nutX + 12.f * nutDir();
        const int clamped = std::clamp(fret, 1, kNumFrets);
        return 0.5f * (fretX[static_cast<size_t>(clamped - 1)] + fretX[static_cast<size_t>(clamped)]);
    }

    bool hitTestFretOrBodyString(juce::Point<float> p, int& outString, int& outFret) const noexcept
    {
        const float minX = headstockLeft ? (nutX - 24.f) : bridgeSaddleX;
        const float maxX = headstockLeft ? bridgeSaddleX : (nutX + 24.f);
        if (p.x < minX || p.x > maxX) return false;
        const bool onBody = headstockLeft ? (p.x > neckEndX) : (p.x < neckEndX);
        const float halfH = onBody ? bodyEndHalfH + 9.f : neckHalfHeightAtX(p.x) + 7.f;
        if (std::abs(p.y - neckCenterY) > halfH) return false;

        int bestS = 0;
        float bestDist = 1e9f;
        for (int s = 0; s < 6; ++s)
        {
            const float d = std::abs(p.y - stringYAtX(s, p.x));
            if (d < bestDist) { bestDist = d; bestS = s; }
        }

        if (onBody)
        {
            outString = bestS;
            const int af = snapshot.strings[static_cast<size_t>(bestS)].activeFret;
            outFret = af >= capoFret ? af : capoFret;
            return true;
        }
        const bool onNut = headstockLeft ? (p.x <= nutX + 2.f) : (p.x >= nutX - 2.f);
        if (onNut)
        {
            if (capoFret > 0) return false;
            outString = bestS;
            outFret = 0;
            return true;
        }
        for (int f = 1; f <= kNumFrets; ++f)
        {
            const bool inFret = headstockLeft ? (p.x <= fretX[static_cast<size_t>(f)])
                                              : (p.x >= fretX[static_cast<size_t>(f)]);
            if (inFret)
            {
                if (f < capoFret) return false;
                outString = bestS;
                outFret = f;
                return true;
            }
        }
        return false;
    }

    static bool isMarkedFret(int fret) noexcept
    {
        return fret == 3 || fret == 5 || fret == 7 || fret == 9 ||
               fret == 12 || fret == 15 || fret == 17 || fret == 19 || fret == 21 || fret == 24;
    }

    void drawGuitarBody(juce::Graphics& g) const
    {
        g.setColour(juce::Colours::black.withAlpha(0.11f));
        g.fillPath(bodyPath, juce::AffineTransform::translation(2.f, 7.f));
        g.setColour(juce::Colours::black.withAlpha(0.05f));
        g.fillPath(bodyPath, juce::AffineTransform::translation(4.f, 13.f));

        if (legacyGuitarFinish)
        {
            // Plain solid-color cyan paint finish (flat, non-metallic)
            juce::ColourGradient bodyGrad(juce::Colour(Palette::cyanBodyLight), gx(0.06f), gy(0.08f),
                                          juce::Colour(Palette::cyanBodyShade), gx(0.32f), gy(0.92f), false);
            bodyGrad.addColour(0.55, juce::Colour(Palette::cyanBodyMid));
            g.setGradientFill(bodyGrad);
            g.fillPath(bodyPath);

            {
                juce::Graphics::ScopedSaveState clip(g);
                g.reduceClipRegion(bodyPath);
                g.setColour(juce::Colours::white.withAlpha(0.16f));
                g.strokePath(bodyPath, juce::PathStrokeType(2.4f), juce::AffineTransform::translation(0.f, 2.0f));
                g.setColour(juce::Colour(Palette::cyanBodyEdge).withAlpha(0.22f));
                g.strokePath(bodyPath, juce::PathStrokeType(3.5f), juce::AffineTransform::translation(0.f, -2.2f));
            }

            g.setColour(juce::Colour(Palette::cyanBodyEdge).withAlpha(0.85f));
            g.strokePath(bodyPath, juce::PathStrokeType(1.2f));
        }
        else
        {
            juce::ColourGradient bodyGrad(juce::Colour(Palette::bodyLight), gx(0.06f), gy(0.08f),
                                          juce::Colour(Palette::bodyMid), gx(0.32f), gy(0.92f), false);
            bodyGrad.addColour(0.55, juce::Colour(0xffd7cfc7));
            g.setGradientFill(bodyGrad);
            g.fillPath(bodyPath);

            {
                juce::Graphics::ScopedSaveState clip(g);
                g.reduceClipRegion(bodyPath);
                g.setColour(juce::Colour(0xff9e9389).withAlpha(0.16f));
                for (int i = 0; i < 24; ++i)
                {
                    const float y = gy(0.03f + static_cast<float>(i) * 0.040f);
                    juce::Path grain;
                    grain.startNewSubPath(gx(0.0f), y);
                    grain.cubicTo(gx(0.14f), y + std::sin(i * 0.65f) * 3.5f,
                                  gx(0.28f), y - std::cos(i * 0.5f) * 4.f,
                                  gx(0.42f), y + 1.5f);
                    g.strokePath(grain, juce::PathStrokeType(1.0f));
                }
                g.setColour(juce::Colours::white.withAlpha(0.40f));
                g.strokePath(bodyPath, juce::PathStrokeType(3.5f), juce::AffineTransform::translation(0.f, 2.5f));
                g.setColour(juce::Colour(Palette::bodyShade).withAlpha(0.35f));
                g.strokePath(bodyPath, juce::PathStrokeType(4.5f), juce::AffineTransform::translation(0.f, -2.5f));
            }

            g.setColour(juce::Colour(Palette::bodyShade));
            g.strokePath(bodyPath, juce::PathStrokeType(1.2f));
        }

        g.setColour(juce::Colour(Palette::chromeMid));
        g.fillEllipse(gx(0.4175f) - 3.2f, gy(0.228f) - 3.8f, 6.4f, 7.6f);
        g.setColour(juce::Colour(0xff6b7280));
        g.drawEllipse(gx(0.4175f) - 3.2f, gy(0.228f) - 3.8f, 6.4f, 7.6f, 0.8f);
    }

    void drawPickguard(juce::Graphics& g) const
    {
        juce::Graphics::ScopedSaveState bodyClip(g);
        g.reduceClipRegion(bodyPath);

        if (legacyGuitarFinish)
        {
            // Classic 3-ply Vintage White / Black / White Telecaster pickguard
            g.setColour(juce::Colour(Palette::whitePgPly).withAlpha(0.82f));
            g.strokePath(pickguardPath, juce::PathStrokeType(2.2f));
            g.setColour(juce::Colour(Palette::whitePgLight));
            g.strokePath(pickguardPath, juce::PathStrokeType(0.9f));

            const auto b = pickguardPath.getBounds();
            juce::ColourGradient pgGrad(juce::Colour(Palette::whitePgLight), b.getTopLeft(),
                                        juce::Colour(Palette::whitePgShade), b.getBottomRight(), false);
            pgGrad.addColour(0.50, juce::Colour(Palette::whitePgMid));
            g.setGradientFill(pgGrad);
            g.fillPath(pickguardPath);

            {
                juce::Graphics::ScopedSaveState pgClip(g);
                g.reduceClipRegion(pickguardPath);
                juce::ColourGradient gloss(juce::Colours::white.withAlpha(0.28f), b.getX(), b.getY(),
                                           juce::Colours::transparentWhite, b.getRight(), b.getBottom(), false);
                g.setGradientFill(gloss);
                g.fillRect(b);
            }

            g.setColour(juce::Colour(0xffb5b1a6).withAlpha(0.85f));
            g.strokePath(pickguardPath, juce::PathStrokeType(0.85f));
        }
        else
        {
            g.setColour(juce::Colour(0xfff1ebe0));
            g.strokePath(pickguardPath, juce::PathStrokeType(2.2f));
            g.setColour(juce::Colour(0xff380804));
            g.fillPath(pickguardPath);

            {
                juce::Graphics::ScopedSaveState pgClip(g);
                g.reduceClipRegion(pickguardPath);
                auto b = pickguardPath.getBounds();
                juce::Random rng(77412);
                for (int i = 0; i < 82; ++i)
                {
                    const float rx = b.getX() + rng.nextFloat() * b.getWidth();
                    const float ry = b.getY() + rng.nextFloat() * b.getHeight();
                    const float rw = 7.f + rng.nextFloat() * 22.f;
                    const float rh = 5.f + rng.nextFloat() * 15.f;
                    const float pick = rng.nextFloat();
                    juce::Colour c = pick < 0.36f ? juce::Colour(0xff8a220b).withAlpha(0.58f)
                                   : (pick < 0.68f ? juce::Colour(0xffc24d12).withAlpha(0.42f)
                                                   : juce::Colour(0xff140302).withAlpha(0.68f));
                    g.setColour(c);
                    g.fillEllipse(rx - rw * 0.5f, ry - rh * 0.5f, rw, rh);
                }
                juce::ColourGradient gloss(juce::Colours::white.withAlpha(0.14f), b.getX(), b.getY(),
                                           juce::Colours::transparentWhite, b.getRight(), b.getBottom(), false);
                g.setGradientFill(gloss);
                g.fillRect(b);
            }

            g.setColour(juce::Colour(0xff200503).withAlpha(0.75f));
            g.strokePath(pickguardPath, juce::PathStrokeType(0.9f));
        }

        const std::array<juce::Point<float>, 7> screws{{
            {gx(0.220f), gy(0.268f)}, {gx(0.308f), gy(0.268f)},
            {gx(0.368f), gy(0.365f)}, {gx(0.224f), gy(0.676f)},
            {gx(0.225f), gy(0.806f)}, {gx(0.315f), gy(0.830f)},
            {gx(0.376f), gy(0.840f)}
        }};
        for (const auto& pt : screws)
        {
            g.setColour(juce::Colour(Palette::chromeLight));
            g.fillEllipse(pt.x - 1.9f, pt.y - 1.9f, 3.8f, 3.8f);
            g.setColour(juce::Colour(legacyGuitarFinish ? 0xff47505c : 0xff525866));
            g.drawEllipse(pt.x - 1.9f, pt.y - 1.9f, 3.8f, 3.8f, 0.65f);
        }
    }

    void drawHeadstock(juce::Graphics& g) const
    {
        g.setColour(juce::Colours::black.withAlpha(0.10f));
        g.fillPath(headstockPath, juce::AffineTransform::translation(1.f, 5.f));

        const float dir = nutDir();
        for (int s = 0; s < 6; ++s)
        {
            const auto post = tunerPostPos[static_cast<size_t>(s)];
            const float bx = post.x + 8.f * dir;
            const float by = post.y - 16.f * dir;
            g.setColour(juce::Colour(Palette::chromeDark));
            g.drawLine(post.x, post.y, bx, by, 2.5f);
            juce::Path btn;
            btn.addRoundedRectangle(-6.f, -4.2f, 12.f, 8.4f, 3.2f);
            btn.applyTransform(juce::AffineTransform::rotation(0.42f).translated(bx + 2.f * dir, by - 3.f * dir));
            juce::ColourGradient pegGrad(juce::Colour(Palette::chromeLight), bx - 4.f, by - 8.f,
                                         juce::Colour(Palette::chromeDark), bx + 6.f, by + 2.f, false);
            g.setGradientFill(pegGrad);
            g.fillPath(btn);
            g.setColour(juce::Colour(0xff6b7280));
            g.strokePath(btn, juce::PathStrokeType(0.75f));
        }

        juce::ColourGradient mapleGrad(juce::Colour(Palette::mapleLight), gx(0.81f), gy(0.41f),
                                       juce::Colour(Palette::mapleMid), gx(0.97f), gy(0.60f), false);
        g.setGradientFill(mapleGrad);
        g.fillPath(headstockPath);
        g.setColour(juce::Colour(Palette::mapleEdge));
        g.strokePath(headstockPath, juce::PathStrokeType(1.1f));

        for (int s = 0; s < 6; ++s)
        {
            const auto post = tunerPostPos[static_cast<size_t>(s)];
            g.setColour(juce::Colour(Palette::chromeMid));
            g.fillEllipse(post.x - 4.2f, post.y - 4.2f, 8.4f, 8.4f);
            g.setColour(juce::Colour(0xff6b7280));
            g.drawEllipse(post.x - 4.2f, post.y - 4.2f, 8.4f, 8.4f, 0.8f);
            g.setColour(juce::Colour(Palette::chromeLight));
            g.fillEllipse(post.x - 1.8f, post.y - 1.8f, 3.6f, 3.6f);
        }

        g.setColour(juce::Colour(0xff493020));
        g.fillPath(facetDecal);

        const float tx = gx(0.865f);
        const float ty = gy(0.515f);
        g.setColour(juce::Colour(Palette::chromeLight));
        g.fillRoundedRectangle(tx - 3.f, ty - 2.5f, 6.f, 5.f, 1.5f);
        g.setColour(juce::Colour(0xff6b7280));
        g.drawRoundedRectangle(tx - 3.f, ty - 2.5f, 6.f, 5.f, 1.5f, 0.7f);
    }

    void drawFretboardWood(juce::Graphics& g) const
    {
        g.setColour(juce::Colours::black.withAlpha(0.11f));
        g.fillPath(fretboardPath, juce::AffineTransform::translation(0.f, 4.f));

        juce::ColourGradient wood(juce::Colour(Palette::rosewoodTop), neckEndX, neckCenterY - bodyEndHalfH,
                                  juce::Colour(Palette::rosewoodBot), neckEndX, neckCenterY + bodyEndHalfH, false);
        wood.addColour(0.45, juce::Colour(Palette::rosewoodMid));
        g.setGradientFill(wood);
        g.fillPath(fretboardPath);

        {
            juce::Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(fretboardPath);
            g.setColour(juce::Colours::black.withAlpha(0.16f));
            for (int i = -4; i <= 4; ++i)
            {
                const float y = neckCenterY + static_cast<float>(i) * (bodyEndHalfH * 0.22f);
                g.drawHorizontalLine(static_cast<int>(y), std::min(neckEndX, nutX), std::max(neckEndX, nutX));
            }
        }

        g.setColour(juce::Colour(Palette::mapleEdge).withAlpha(0.55f));
        g.strokePath(fretboardPath, juce::PathStrokeType(0.9f));

        const float nutLeft = headstockLeft ? (nutX - 4.5f) : (nutX - 1.f);
        juce::Rectangle<float> nutRect(nutLeft, neckCenterY - nutHalfH, 5.5f, nutHalfH * 2.f);
        g.setColour(juce::Colour(Palette::nutIvory));
        g.fillRect(nutRect);
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawRect(nutRect, 0.7f);
    }

    void drawInlaysAndFrets(juce::Graphics& g) const
    {
        for (int f = 1; f <= kNumFrets; ++f)
        {
            if (!isMarkedFret(f)) continue;
            const float cx = fretCenterX(f);
            const float halfH = neckHalfHeightAtX(cx);
            const float r = f >= 15 ? 2.2f : 2.8f;
            g.setColour(juce::Colour(Palette::inlayPearl).withAlpha(0.85f));
            if (f == 12 || f == 24)
            {
                g.fillEllipse(cx - r, neckCenterY - halfH * 0.44f - r, r * 2.f, r * 2.f);
                g.fillEllipse(cx - r, neckCenterY + halfH * 0.44f - r, r * 2.f, r * 2.f);
            }
            else
            {
                g.fillEllipse(cx - r, neckCenterY - r, r * 2.f, r * 2.f);
            }
        }

        for (int s = 0; s < 6; ++s)
        {
            const int af = snapshot.strings[static_cast<size_t>(s)].activeFret;
            if (af > 0 && af <= kNumFrets)
            {
                const float x0 = fretX[static_cast<size_t>(af)];
                const float x1 = fretX[static_cast<size_t>(af - 1)];
                const float halfH = neckHalfHeightAtX(0.5f * (x0 + x1));
                g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.18f));
                g.fillRect(std::min(x0, x1), neckCenterY - halfH, std::abs(x1 - x0), halfH * 2.f);
            }
        }

        for (int f = 1; f <= kNumFrets; ++f)
        {
            const float x = fretX[static_cast<size_t>(f)];
            const float halfH = neckHalfHeightAtX(x);
            g.setColour(juce::Colour(0xffcfd5df).withAlpha(0.82f));
            g.drawLine(x, neckCenterY - halfH, x, neckCenterY + halfH, f == 12 ? 1.7f : 1.2f);
            g.setColour(juce::Colours::black.withAlpha(0.45f));
            g.drawLine(x - 1.1f * nutDir(), neckCenterY - halfH, x - 1.1f * nutDir(), neckCenterY + halfH, 0.7f);
        }

        if (capoFret > 0)
        {
            const float xCapo = fretX[static_cast<size_t>(capoFret)];
            const float halfHCapo = neckHalfHeightAtX(xCapo);
            juce::Path deadZone;
            deadZone.startNewSubPath(xCapo, neckCenterY - halfHCapo);
            deadZone.lineTo(nutX, neckCenterY - nutHalfH);
            deadZone.lineTo(nutX, neckCenterY + nutHalfH);
            deadZone.lineTo(xCapo, neckCenterY + halfHCapo);
            deadZone.closeSubPath();
            g.setColour(juce::Colours::black.withAlpha(0.28f));
            g.fillPath(deadZone);
        }
    }

    // Draw the hand-position bracket outside the neck.
    void drawExternalHandPositionBracket(juce::Graphics& g) const
    {
        const int startFret = handPosition == 0 ? capoFret : std::max(handPosition, capoFret);
        const int endFret = std::min(kNumFrets, startFret + 4);
        const float xStart = (startFret == 0) ? nutX + 4.f * nutDir() : fretX[static_cast<size_t>(startFret - 1)];
        const float xEnd = fretX[static_cast<size_t>(endFret)];
        const float xLeft = std::min(xStart, xEnd);
        const float xRight = std::max(xStart, xEnd);
        const float topEdge = neckCenterY - bodyEndHalfH - 28.f;
        const float botEdge = neckCenterY + bodyEndHalfH + 14.f;
        const bool hot = hoverControl == HoverControl::handPosBracket || activeDrag == HoverControl::handPosBracket;
        const juce::Colour col = hot ? juce::Colour(Palette::amber) : juce::Colour(Palette::sky);

        // Top external bracket rail
        juce::Path topBracket;
        topBracket.startNewSubPath(xLeft, topEdge + 7.f);
        topBracket.lineTo(xLeft, topEdge);
        topBracket.lineTo(xRight, topEdge);
        topBracket.lineTo(xRight, topEdge + 7.f);
        g.setColour(col.withAlpha(hot ? 0.95f : 0.78f));
        g.strokePath(topBracket, juce::PathStrokeType(2.2f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));

        // Bottom external bracket rail
        juce::Path botBracket;
        botBracket.startNewSubPath(xLeft, botEdge - 7.f);
        botBracket.lineTo(xLeft, botEdge);
        botBracket.lineTo(xRight, botEdge);
        botBracket.lineTo(xRight, botEdge - 7.f);
        g.strokePath(botBracket, juce::PathStrokeType(2.2f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));

        // Floating pill badge anchored to the top bracket (shows position & CC assignment)
        const juce::String posLabel = (handPosition == 0
                ? (capoFret > 0
                    ? tr(language, {"CAPO ", "变调夹 "}) + juce::String(capoFret) + " (" + juce::String(startFret) + "-" + juce::String(endFret) + ")"
                    : tr(language, {"OPEN (0-4)", "空弦把位 (0-4)"}))
                : tr(language, {"POS ", "把位 "}) + juce::String(startFret) + "-" + juce::String(endFret))
            + (handPosCc > 0 ? " | CC" + juce::String(handPosCc) : "");
        const juce::Font font(juce::FontOptions(monoFontFamily, 8.8f, juce::Font::bold));
        const float pillW = std::max({94.f, xRight - xLeft, juce::GlyphArrangement::getStringWidth(font, posLabel) + 12.f});
        const float cx = 0.5f * (xLeft + xRight);
        const float neckMinX = std::min(neckEndX, nutX);
        const float neckMaxX = std::max(neckEndX, nutX);
        juce::Rectangle<float> pill(std::clamp(cx - pillW * 0.5f, neckMinX - 10.f, neckMaxX + 12.f - pillW),
                                    topEdge - 18.f, pillW, 16.f);
        g.setColour(col.withAlpha(hot ? 1.f : 0.90f));
        g.fillRoundedRectangle(pill, 4.f);
        g.setColour(juce::Colours::white);
        g.setFont(font);
        g.drawText(posLabel, pill.toNearestInt(), juce::Justification::centred);
    }

    void drawPickupsAndBridge(juce::Graphics& g) const
    {
        const int sw = currentSwitchStep(); // 0=BRIDGE, 1=MIDDLE, 2=NECK
        const float bridgeGlow = sw == 0 ? 1.0f : (sw == 1 ? 0.72f : 0.f);
        const float neckGlow = sw == 2 ? 1.0f : (sw == 1 ? 0.72f : 0.f);

        {
            const float ph = bodyEndHalfH * 2.15f;
            juce::Rectangle<float> neckBox(neckPickupX - 8.5f, neckCenterY - ph * 0.5f, 17.f, ph);
            if (neckGlow > 0.f)
            {
                g.setColour(juce::Colour(Palette::skyBright).withAlpha(0.32f * neckGlow));
                g.fillRoundedRectangle(neckBox.expanded(3.5f), 8.f);
            }
            g.setColour(juce::Colour(0xff191c22));
            g.fillRoundedRectangle(neckBox, 7.f);
            g.setColour(neckGlow > 0.f ? juce::Colour(Palette::skyBright) : juce::Colour(Palette::chromeMid));
            g.drawRoundedRectangle(neckBox, 7.f, 1.2f);

            for (int s = 0; s < 6; ++s)
            {
                const float sy = stringYAtX(s, neckPickupX);
                g.setColour(juce::Colour(Palette::chromeLight));
                g.fillEllipse(neckPickupX - 2.3f, sy - 2.3f, 4.6f, 4.6f);
            }
        }

        {
            g.setColour(juce::Colours::black.withAlpha(0.14f));
            g.fillRoundedRectangle(bridgePlate.translated(1.5f, 2.5f), 4.f);

            juce::ColourGradient plateGrad(juce::Colour(Palette::chromeLight), bridgePlate.getX(), bridgePlate.getY(),
                                           juce::Colour(Palette::chromeMid), bridgePlate.getRight(), bridgePlate.getBottom(), false);
            plateGrad.addColour(0.45, juce::Colour(0xffe7ecf3));
            g.setGradientFill(plateGrad);
            g.fillRoundedRectangle(bridgePlate, 4.f);
            g.setColour(juce::Colour(0xff8a92a0));
            g.drawRoundedRectangle(bridgePlate, 4.f, 1.1f);

            for (int s = 0; s < 6; ++s)
            {
                const float sy = stringYAtX(s, bridgeSaddleX);
                const float saddleX = headstockLeft ? (bridgePlate.getRight() - 5.f - 22.f) : (bridgePlate.getX() + 5.f);
                juce::Rectangle<float> saddle(saddleX, sy - 4.2f, 22.f, 8.4f);
                juce::ColourGradient sg(juce::Colour(0xffffffff), saddle.getX(), saddle.getY(),
                                        juce::Colour(0xffa9b1bf), saddle.getX(), saddle.getBottom(), false);
                g.setGradientFill(sg);
                g.fillRoundedRectangle(saddle, 1.5f);
                g.setColour(juce::Colour(0xff77808f));
                g.drawRoundedRectangle(saddle, 1.5f, 0.7f);
            }

            const float ph = bridgePlate.getHeight() * 0.84f;
            const float slant = 0.24f;
            juce::Rectangle<float> bCoil(bridgePickupX - 9.5f, neckCenterY - ph * 0.5f, 19.f, ph);
            juce::Path coilPath;
            coilPath.addRoundedRectangle(bCoil, 8.5f);
            coilPath.applyTransform(juce::AffineTransform::rotation(slant, bCoil.getCentreX(), bCoil.getCentreY()));

            if (bridgeGlow > 0.f)
            {
                g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.35f * bridgeGlow));
                g.fillPath(coilPath, juce::AffineTransform::scale(1.18f, 1.06f, bCoil.getCentreX(), bCoil.getCentreY()));
            }
            g.setColour(juce::Colour(0xff171a20));
            g.fillPath(coilPath);
            g.setColour(bridgeGlow > 0.f ? juce::Colour(Palette::amberBright) : juce::Colour(0xff4a515e));
            g.strokePath(coilPath, juce::PathStrokeType(1.2f));

            for (int s = 0; s < 6; ++s)
            {
                const float sy = stringYAtX(s, bridgePickupX);
                const float dx = -std::tan(slant) * (sy - bCoil.getCentreY());
                g.setColour(juce::Colour(Palette::chromeLight));
                g.fillEllipse(bridgePickupX + dx - 2.3f, sy - 2.3f, 4.6f, 4.6f);
            }
        }

        const bool isMuted = palmMute > 0.02f || (snapshot.articulation == 2);
        if (isMuted)
        {
            const float amt = snapshot.articulation == 2
                ? (palmMute > 0.001f ? 0.28f + 0.72f * palmMute : 0.68f)
                : palmMute;
            const float mw = 28.f * amt;
            const float mx = headstockLeft ? (bridgeSaddleX - mw) : bridgeSaddleX;
            juce::Rectangle<float> mz(mx, neckCenterY - bodyEndHalfH * 1.15f, mw, bodyEndHalfH * 2.3f);
            juce::ColourGradient mg(juce::Colour(Palette::roseBright).withAlpha(0.35f * amt), bridgeSaddleX, 0.f,
                                    juce::Colour(Palette::roseBright).withAlpha(0.0f),
                                    headstockLeft ? mz.getX() : mz.getRight(), 0.f, false);
            g.setGradientFill(mg);
            g.fillRect(mz);
        }

    }

    void drawControlPlate(juce::Graphics& g) const
    {
        const float r = controlPlate.getHeight() * 0.5f;
        g.setColour(juce::Colours::black.withAlpha(0.14f));
        g.fillRoundedRectangle(controlPlate.translated(1.f, 2.5f), r);

        juce::ColourGradient plateGrad(juce::Colour(Palette::chromeLight), controlPlate.getX(), controlPlate.getY(),
                                       juce::Colour(Palette::chromeMid), controlPlate.getX(), controlPlate.getBottom(), false);
        plateGrad.addColour(0.42, juce::Colour(0xffeef2f7));
        g.setGradientFill(plateGrad);
        g.fillRoundedRectangle(controlPlate, r);
        g.setColour(juce::Colour(0xff8a92a0));
        g.drawRoundedRectangle(controlPlate, r, 1.1f);

        for (float sx : {controlPlate.getX() + 8.f, controlPlate.getRight() - 8.f})
        {
            g.setColour(juce::Colour(0xff7d8594));
            g.fillEllipse(sx - 2.f, controlPlate.getCentreY() - 2.f, 4.f, 4.f);
        }

        auto drawChromeKnob = [&](juce::Rectangle<float> rect, float value, const juce::String& caption, bool hot)
        {
            const float cx = rect.getCentreX();
            const float cy = rect.getCentreY();
            const float kr = rect.getWidth() * 0.5f;

            if (hot)
            {
                g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.35f));
                g.fillEllipse(cx - kr - 3.5f, cy - kr - 3.5f, (kr + 3.5f) * 2.f, (kr + 3.5f) * 2.f);
            }
            g.setColour(juce::Colours::black.withAlpha(0.22f));
            g.fillEllipse(cx - kr, cy - kr + 1.8f, kr * 2.f, kr * 2.f);

            juce::ColourGradient kg(juce::Colour(0xffffffff), cx - kr * 0.4f, cy - kr * 0.6f,
                                    juce::Colour(0xff8a92a2), cx + kr * 0.5f, cy + kr * 0.7f, false);
            g.setGradientFill(kg);
            g.fillEllipse(cx - kr, cy - kr, kr * 2.f, kr * 2.f);
            g.setColour(hot ? juce::Colour(Palette::amber) : juce::Colour(0xff6b7280));
            g.drawEllipse(cx - kr, cy - kr, kr * 2.f, kr * 2.f, hot ? 1.4f : 0.9f);

            const float ir = kr * 0.72f;
            juce::ColourGradient ig(juce::Colour(0xfff3f6fa), cx, cy - ir,
                                    juce::Colour(0xffcfd6e2), cx, cy + ir, false);
            g.setGradientFill(ig);
            g.fillEllipse(cx - ir, cy - ir, ir * 2.f, ir * 2.f);

            const float angle = (-135.f + value * 270.f) * juce::MathConstants<float>::pi / 180.f;
            g.setColour(hot ? juce::Colour(Palette::amber) : juce::Colour(0xff1e222a));
            g.drawLine(cx + std::sin(angle) * (ir * 0.25f), cy - std::cos(angle) * (ir * 0.25f),
                       cx + std::sin(angle) * (ir * 0.92f), cy - std::cos(angle) * (ir * 0.92f), 1.9f);

            const float labelY = headstockLeft ? (controlPlate.getY() - 14.f) : (controlPlate.getBottom() + 2.f);
            g.setColour(hot ? juce::Colour(Palette::amber) : juce::Colour(Palette::inkSecondary));
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 8.5f, juce::Font::bold)));
            g.drawText(caption + " " + juce::String(juce::roundToInt(value * 100.f)),
                       juce::Rectangle<float>(cx - 24.f, labelY, 48.f, 12.f).toNearestInt(),
                       juce::Justification::centred);
        };

        drawChromeKnob(toneKnobRect, toneValue, tr(language, {"TONE", "音色"}),
                       hoverControl == HoverControl::toneKnob || activeDrag == HoverControl::toneKnob);
        drawChromeKnob(volKnobRect, volumeValue, tr(language, {"VOL", "音量"}),
                       hoverControl == HoverControl::volumeKnob || activeDrag == HoverControl::volumeKnob);

        {
            const bool hot = hoverControl == HoverControl::pickupSwitch || activeDrag == HoverControl::pickupSwitch;
            juce::Rectangle<float> slot(switchSlotRect.getX() + 2.f, switchSlotRect.getCentreY() - 2.f,
                                        switchSlotRect.getWidth() - 4.f, 4.f);
            g.setColour(juce::Colour(0xff1e222a));
            g.fillRoundedRectangle(slot, 2.f);

            const int step = currentSwitchStep(); // 0=BRIDGE, 1=MIDDLE, 2=NECK
            const float frac = headstockLeft ? (1.f - static_cast<float>(step) * 0.5f) : (static_cast<float>(step) * 0.5f);
            const float tipX = slot.getX() + frac * slot.getWidth();
            const float tipY = switchSlotRect.getCentreY();

            if (hot)
            {
                g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.35f));
                g.fillEllipse(tipX - 9.f, tipY - 9.f, 18.f, 18.f);
            }
            g.setColour(juce::Colour(0xff1b1f26));
            g.fillRoundedRectangle(tipX - 5.f, tipY - 7.f, 10.f, 14.f, 3.5f);
            g.setColour(hot ? juce::Colour(Palette::amberBright) : juce::Colour(0xff525866));
            g.drawRoundedRectangle(tipX - 5.f, tipY - 7.f, 10.f, 14.f, 3.5f, 1.f);

            const float labelY = headstockLeft ? (controlPlate.getY() - 14.f) : (controlPlate.getBottom() + 2.f);
            constexpr l10n::Text posNames[] = {{"BRIDGE", "琴桥"}, {"MIDDLE", "中档"}, {"NECK", "琴颈"}};
            g.setColour(hot ? juce::Colour(Palette::amber) : juce::Colour(Palette::inkSecondary));
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 8.5f, juce::Font::bold)));
            g.drawText(tr(language, posNames[step]),
                       juce::Rectangle<float>(switchSlotRect.getCentreX() - 24.f, labelY, 48.f, 12.f).toNearestInt(),
                       juce::Justification::centred);
        }
    }

    void drawFretRuler(juce::Graphics& g) const
    {
        const float yTop = neckCenterY - bodyEndHalfH - 18.f;
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 8.5f, juce::Font::bold)));
        g.setColour(juce::Colour(Palette::inkSecondary));
        g.drawText("0", juce::Rectangle<float>(fretCenterX(0) - 8.f, yTop, 16.f, 13.f).toNearestInt(),
                   juce::Justification::centred);

        for (int f = 1; f <= kNumFrets; ++f)
        {
            const bool major = isMarkedFret(f) || f == 1;
            bool anyActive = false;
            for (int s = 0; s < 6; ++s)
                if (snapshot.strings[static_cast<size_t>(s)].activeFret == f) anyActive = true;

            if (!major && !anyActive && f > 12) continue;
            const float cx = fretCenterX(f);
            if (f >= 23)
            {
                g.setColour(juce::Colour(Palette::cardBg).withAlpha(0.86f));
                g.fillRoundedRectangle(cx - 8.f, yTop + 1.f, 16.f, 11.f, 3.f);
            }
            g.setColour(anyActive ? juce::Colour(Palette::amber)
                        : juce::Colour(major ? Palette::inkPrimary : Palette::inkMuted));
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, major || anyActive ? 9.5f : 8.2f,
                                                   major || anyActive ? juce::Font::bold : juce::Font::plain)));
            g.drawText(juce::String(f),
                       juce::Rectangle<float>(cx - 10.f, yTop, 20.f, 13.f).toNearestInt(),
                       juce::Justification::centred);
        }
    }

    void drawHoverHighlight(juce::Graphics& g) const
    {
        if (hoverControl != HoverControl::none || hoverString < 0 || hoverFret < 0) return;
        const float cx = fretCenterX(hoverFret);
        const float cy = stringYAtX(hoverString, cx);
        g.setColour(juce::Colour(Palette::amberBright).withAlpha(0.28f));
        g.fillEllipse(cx - 8.f, cy - 8.f, 16.f, 16.f);
        g.setColour(juce::Colour(Palette::amberBright));
        g.drawEllipse(cx - 8.f, cy - 8.f, 16.f, 16.f, 1.2f);
    }

    void drawStrings(juce::Graphics& g) const
    {
        static constexpr std::array<float, 6> gauges{2.1f, 1.8f, 1.55f, 1.25f, 1.05f, 0.85f};

        for (int s = 0; s < 6; ++s)
        {
            const auto& sv = snapshot.strings[static_cast<size_t>(s)];
            const float thick = gauges[static_cast<size_t>(s)];
            const bool active = sv.activeFret >= 0;
            const bool wound = s < 3;
            juce::Colour baseCol = wound ? juce::Colour(0xff9f9486) : juce::Colour(0xffbcc3ce);

            const float yNut = stringYAtX(s, nutX);
            const auto post = tunerPostPos[static_cast<size_t>(s)];
            g.setColour(baseCol.withAlpha(0.82f));
            g.drawLine(nutX + 2.f * nutDir(), yNut, post.x, post.y, std::max(0.75f, thick * 0.72f));

            const float openAnchorX = capoFret > 0 ? fretX[static_cast<size_t>(capoFret)] : nutX;
            float fretAnchorX = openAnchorX;
            if (active && sv.activeFret > capoFret)
            {
                if (sv.slideFromFret >= capoFret)
                {
                    const float x0 = fretX[static_cast<size_t>(sv.slideFromFret)];
                    const float x1 = fretX[static_cast<size_t>(sv.activeFret)];
                    fretAnchorX = x0 + (x1 - x0) * sv.slideProgress;
                }
                else
                {
                    fretAnchorX = fretX[static_cast<size_t>(sv.activeFret)];
                }
            }

            const float yBridge = stringYAtX(s, bridgeSaddleX);
            const float yOpenAnchor = stringYAtX(s, openAnchorX);
            const float yAnchor = stringYAtX(s, fretAnchorX);

            if (capoFret > 0)
            {
                g.setColour(baseCol.withAlpha(0.42f));
                g.drawLine(nutX, yNut, openAnchorX, yOpenAnchor, thick);
                if (headstockLeft ? (fretAnchorX > openAnchorX) : (fretAnchorX < openAnchorX))
                {
                    g.setColour(baseCol.withAlpha(active ? 0.55f : 0.85f));
                    g.drawLine(openAnchorX, yOpenAnchor, fretAnchorX, yAnchor, thick);
                }
            }
            else
            {
                g.setColour(baseCol.withAlpha(active ? 0.55f : 0.85f));
                g.drawLine(nutX, yNut, fretAnchorX, yAnchor, thick);
            }

            const float bendDir = headstockLeft ? (s < 3 ? -1.f : 1.f) : (s >= 3 ? -1.f : 1.f);
            const float bendPx = active ? std::clamp(sv.bendSemitones, -2.f, 2.f) * 3.2f * bendDir : 0.f;

            if (active)
            {
                const float vibAmp = sv.level * (1.8f + 0.25f * static_cast<float>(5 - s));
                const float freq = 1.f + static_cast<float>(s) * 0.45f;
                const float phase = static_cast<float>(animPhase * (18.0 + s * 4.5));

                juce::Path wave;
                constexpr int steps = 40;
                for (int i = 0; i <= steps; ++i)
                {
                    const float t = static_cast<float>(i) / static_cast<float>(steps);
                    const float px = fretAnchorX + t * (bridgeSaddleX - fretAnchorX);
                    const float baseY = yAnchor + t * (yBridge - yAnchor);
                    const float env = std::sin(t * juce::MathConstants<float>::pi);
                    const float bendCurve = bendPx * (1.f - t);
                    const float vib = std::sin(phase + t * juce::MathConstants<float>::pi * freq) * vibAmp * env;
                    const float py = baseY + bendCurve + vib;
                    if (i == 0) wave.startNewSubPath(px, py);
                    else wave.lineTo(px, py);
                }

                if (vibAmp > 0.15f)
                {
                    g.setColour(juce::Colour(Palette::amberBright).withAlpha(std::min(0.45f, sv.level * 0.45f)));
                    g.strokePath(wave, juce::PathStrokeType(thick + 2.4f));
                }
                g.setColour(baseCol.interpolatedWith(juce::Colour(Palette::amberSoft), std::min(1.f, sv.level * 0.85f)));
                g.strokePath(wave, juce::PathStrokeType(thick));
            }
            else
            {
                g.setColour(baseCol.withAlpha(0.88f));
                g.drawLine(fretAnchorX, yAnchor, bridgeSaddleX, yBridge, thick);
            }
        }
    }

    void drawCapo(juce::Graphics& g) const
    {
        if (capoFret <= 0) return;

        const float cx = capoBarCenterX(capoFret);
        const float halfH = neckHalfHeightAtX(cx);
        const float topY = neckCenterY - halfH - 7.f;
        const float botY = neckCenterY + halfH + 7.f;
        const float barW = 8.5f;
        const bool hot = hoverControl == HoverControl::capoBar || activeDrag == HoverControl::capoBar;

        juce::Rectangle<float> bar(cx - barW * 0.5f, topY, barW, botY - topY);

        // Soft drop shadow on fretboard and strings
        g.setColour(juce::Colours::black.withAlpha(0.28f));
        g.fillRoundedRectangle(bar.translated(1.5f, 2.5f), 3.f);

        // Rubber clamping pad slightly protruding on the fretwire side
        const float padX = headstockLeft ? (bar.getRight() - 1.0f) : (bar.getX() - 1.2f);
        juce::Rectangle<float> pad(padX, neckCenterY - halfH - 1.f, 2.2f, (halfH + 1.f) * 2.f);
        g.setColour(juce::Colour(0xff14161b));
        g.fillRoundedRectangle(pad, 1.f);

        // Brushed dark metal clamp bar
        juce::ColourGradient barGrad(juce::Colour(hot ? 0xff464d5b : 0xff323844), bar.getX(), bar.getY(),
                                     juce::Colour(hot ? 0xff222730 : 0xff191d24), bar.getRight(), bar.getBottom(), false);
        g.setGradientFill(barGrad);
        g.fillRoundedRectangle(bar, 3.f);

        g.setColour(hot ? juce::Colour(Palette::amberBright) : juce::Colour(Palette::chromeDark));
        g.drawRoundedRectangle(bar, 3.f, hot ? 1.4f : 0.9f);

        // Specular highlight spine
        g.setColour(juce::Colours::white.withAlpha(hot ? 0.30f : 0.18f));
        g.fillRoundedRectangle(cx - 1.2f, topY + 2.f, 2.2f, (botY - topY) - 4.f, 1.f);

        // Lower tension lever / hinge stub
        juce::Rectangle<float> lever(cx - 3.5f, botY - 1.f, 7.f, 7.f);
        g.setColour(juce::Colour(0xff232832));
        g.fillRoundedRectangle(lever, 2.2f);
        g.setColour(hot ? juce::Colour(Palette::amberBright) : juce::Colour(Palette::chromeDark));
        g.drawRoundedRectangle(lever, 2.2f, 0.9f);

        // Crisp capo fret badge above top clamp edge when hovered/dragged
        if (hot)
        {
            juce::Rectangle<float> tag(cx - 22.f, topY - 17.f, 44.f, 14.f);
            g.setColour(juce::Colour(Palette::amber));
            g.fillRoundedRectangle(tag, 3.5f);
            g.setColour(juce::Colours::white);
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 8.5f, juce::Font::bold)));
            g.drawText(tr(language, {"CAPO ", "变调夹 "}) + juce::String(capoFret), tag.toNearestInt(), juce::Justification::centred);
        }
    }

    void drawActiveFretMarkers(juce::Graphics& g) const
    {
        for (int s = 0; s < 6; ++s)
        {
            const auto& sv = snapshot.strings[static_cast<size_t>(s)];
            const int openNote = currentOpenMidi(s);

            if (sv.pressedMask != 0)
            {
                for (int f = 0; f <= kNumFrets; ++f)
                {
                    if ((sv.pressedMask & (1u << static_cast<unsigned>(f))) == 0) continue;
                    if (f == sv.activeFret) continue;
                    const float cx = fretCenterX(f);
                    const float cy = stringYAtX(s, cx);
                    const float r = 6.5f;
                    g.setColour(juce::Colour(Palette::skyBright).withAlpha(0.32f));
                    g.fillEllipse(cx - r, cy - r, r * 2.f, r * 2.f);
                    g.setColour(juce::Colour(Palette::skyBright));
                    g.drawEllipse(cx - r, cy - r, r * 2.f, r * 2.f, 1.5f);
                    const juce::String txt = showNoteNames
                        ? noteName(openNote + f, false)
                        : juce::String(f);
                    g.setColour(juce::Colours::white);
                    g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 7.2f, juce::Font::bold)));
                    g.drawText(txt, juce::Rectangle<float>(cx - r, cy - r, r * 2.f, r * 2.f).toNearestInt(),
                               juce::Justification::centred);
                }
            }

            if (sv.activeFret < 0) continue;

            float markerX = fretCenterX(sv.activeFret);
            if (sv.slideFromFret >= 0)
            {
                const float fromX = fretCenterX(sv.slideFromFret);
                const float toX = fretCenterX(sv.activeFret);
                markerX = fromX + (toX - fromX) * sv.slideProgress;
                const float y0 = stringYAtX(s, fromX);
                const float y1 = stringYAtX(s, markerX);
                g.setColour(juce::Colour(Palette::skyBright).withAlpha(0.85f));
                g.drawLine(fromX, y0, markerX, y1, 3.2f);
            }

            const float bendDir = headstockLeft ? (s < 3 ? -1.f : 1.f) : (s >= 3 ? -1.f : 1.f);
            const float bendPx = std::clamp(sv.bendSemitones, -2.f, 2.f) * 3.0f * bendDir;
            const float markerY = stringYAtX(s, markerX) + bendPx;

            juce::Colour dotColor = juce::Colour(Palette::amberBright);
            if (snapshot.articulation == 2) dotColor = juce::Colour(Palette::roseBright);
            else if (snapshot.articulation == 3) dotColor = juce::Colour(Palette::emeraldBright);

            const float r = 7.5f;
            g.setColour(dotColor.withAlpha(0.35f));
            g.fillEllipse(markerX - r * 1.48f, markerY - r * 1.48f, r * 2.96f, r * 2.96f);

            if (sv.activeFret == capoFret)
            {
                g.setColour(juce::Colour(Palette::cardBg));
                g.fillEllipse(markerX - r, markerY - r, r * 2.f, r * 2.f);
                g.setColour(dotColor);
                g.drawEllipse(markerX - r, markerY - r, r * 2.f, r * 2.f, 2.1f);
                g.setColour(juce::Colour(Palette::inkPrimary));
            }
            else
            {
                g.setColour(dotColor);
                g.fillEllipse(markerX - r, markerY - r, r * 2.f, r * 2.f);
                g.setColour(juce::Colours::white.withAlpha(0.85f));
                g.drawEllipse(markerX - r, markerY - r, r * 2.f, r * 2.f, 1.f);
                g.setColour(juce::Colours::white);
            }

            const int midiNote = openNote + sv.activeFret;
            const juce::String label = showNoteNames
                ? noteName(midiNote, false)
                : juce::String(sv.activeFret);
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, label.length() > 2 ? 7.f : 8.f, juce::Font::bold)));
            g.drawText(label, juce::Rectangle<float>(markerX - r, markerY - r, r * 2.f, r * 2.f).toNearestInt(),
                       juce::Justification::centred);

            if (std::abs(sv.bendSemitones) > 0.08f)
            {
                const juce::String bText = (sv.bendSemitones > 0 ? "+" : "") + juce::String(sv.bendSemitones, 1) + tr(language, {"st", " 半音"});
                juce::Rectangle<float> tag(markerX - 16.f, markerY + r + 3.f, 32.f, 12.f);
                g.setColour(juce::Colour(Palette::inkPrimary));
                g.fillRoundedRectangle(tag, 3.f);
                g.setColour(juce::Colour(Palette::amberSoft));
                g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 7.8f, juce::Font::bold)));
                g.drawText(bText, tag.toNearestInt(), juce::Justification::centred);
            }
        }
    }
};

// Subpage 1: Detailed Techniques, Legato (including Off), and Engine Parameters
class SettingsSubpage final : public juce::Component
{
public:
    SettingsSubpage(juce::AudioProcessorValueTreeState& apvts,
                    const GuitarModelInfo& info,
                    std::function<void(int keyswitchMidi, float velocity)> onKeyswitch)
        : state(apvts), model(info), keyswitchCallback(std::move(onKeyswitch)),
          muteKnob(apvts, "mute", Palette::rose,
                   [](double v) { return juce::String(juce::roundToInt(v * 100.0)) + " %"; }),
          volKnob(apvts, "volume", Palette::amber,
                  [](double v) { return juce::String(juce::roundToInt(v * 100.0)) + " %"; }),
          toneKnob(apvts, "tone", Palette::sky,
                   [](double v) { return juce::String(juce::roundToInt(v * 100.0)) + " %"; }),
          posKnob(apvts, "handPos", Palette::emerald,
                  [this](double v)
                  {
                      const int p = juce::roundToInt(v);
                      return p == 0 ? tr(language, l10n::openShort) : l10n::fret(language, p);
                  })
    {
        addAndMakeVisible(muteKnob);
        addAndMakeVisible(volKnob);
        addAndMakeVisible(toneKnob);
        addAndMakeVisible(posKnob);

        // 3-way pickup selector buttons (Bridge / Middle / Neck)
        auto setupPickupBtn = [&](juce::TextButton& b, float targetNorm)
        {
            b.getProperties().set("accentColour", static_cast<int>(Palette::amber));
            b.getProperties().set("ledPill", true);
            b.onClick = [this, targetNorm]
            {
                if (auto* p = state.getParameter("pickup"))
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost(targetNorm);
                    p->endChangeGesture();
                }
            };
            addAndMakeVisible(b);
        };
        setupPickupBtn(pkBridge, 0.0f);
        setupPickupBtn(pkMiddle, 0.5f);
        setupPickupBtn(pkNeck, 1.0f);

        addAndMakeVisible(intentChoice);
        lowFirst.setClickingTogglesState(true);
        addAndMakeVisible(lowFirst);
        orderAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "lowFirst", lowFirst);
        addAndMakeVisible(bendChoice);
        addChildComponent(mpeBendChoice);
        mpeStringToggle.setClickingTogglesState(true);
        addChildComponent(mpeStringToggle);
        mpeStringAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            apvts, "mpeByString", mpeStringToggle);
        stringChoice.onChange = [this]
        {
            if (keyswitchCallback && stringChoice.isVisible() && stringChoice.isEnabled())
                keyswitchCallback(28 + stringChoice.getSelectedId(), 1.f);
        };
        addAndMakeVisible(stringChoice);
        setupSwitchBtn(artSustain, Palette::amber, 26, 0.8f);
        setupSwitchBtn(artMute, Palette::rose, 27, 0.8f);
        setupSwitchBtn(artTap, Palette::emerald, 28, 0.8f);
        setupSwitchBtn(legOff, Palette::inkSecondary, 23, 0.8f);
        setupSwitchBtn(legHammer, Palette::sky, 24, 0.8f);
        setupSwitchBtn(legSlide, Palette::sky, 25, 0.7f);

        slideSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        slideSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slideSlider.onValueChange = [this] { repaint(); };
        slideAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "slideTime", slideSlider);
        addAndMakeVisible(slideSlider);

        addAndMakeVisible(rangeChoice);
        strumToggle.setClickingTogglesState(true);
        strumToggle.getProperties().set("accentColour", static_cast<int>(Palette::emerald));
        addAndMakeVisible(strumToggle);
        strumAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "strum", strumToggle);
        setupSwitchBtn(strumDown, Palette::emerald, strumDownNote, 0.85f);
        setupSwitchBtn(strumUp, Palette::emerald, strumUpNote, 0.85f);
        strumSlider.setSliderStyle(juce::Slider::LinearHorizontal);
        strumSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        strumSlider.getProperties().set("accentColour", static_cast<int>(Palette::emerald));
        strumSlider.onValueChange = [this] { repaint(); };
        addAndMakeVisible(strumSlider);
        strumTimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "strumTime", strumSlider);

        setLanguage(Language::en);
        intentAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "stringIntent", intentChoice);
        bendAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "bendRange", bendChoice);
        mpeBendAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, "mpeBendRange", mpeBendChoice);
        rangeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "strumRange", rangeChoice);
    }

    void setLanguage(Language selected)
    {
        language = selected;
        muteKnob.setTitle(tr(language, {"PALM MUTE", "手掌闷音"}));
        volKnob.setTitle(tr(language, {"VOLUME", "音量"}));
        toneKnob.setTitle(tr(language, {"TONE", "音色"}));
        posKnob.setTitle(tr(language, {"HAND POSITION", "左手把位"}));

        pkBridge.setButtonText(tr(language, {"Bridge", "琴桥"}));
        pkMiddle.setButtonText(tr(language, {"Middle", "中档"}));
        pkNeck.setButtonText(tr(language, {"Neck", "琴颈"}));
        artSustain.setButtonText(tr(language, l10n::sustain));
        artMute.setButtonText(tr(language, l10n::palmMute));
        artTap.setButtonText(tr(language, l10n::tapping));
        legOff.setButtonText(tr(language, l10n::off));
        legHammer.setButtonText(tr(language, l10n::hammerPull));
        legSlide.setButtonText(tr(language, l10n::legatoSlide));
        strumDown.setButtonText(tr(language, l10n::downstroke));
        strumUp.setButtonText(tr(language, l10n::upstroke));
        strumToggle.setButtonText(tr(language, {"Strum mode", "扫弦模式"}));
        strumSlider.setTitle(tr(language, {"Strum duration", "扫弦时长"}));
        slideSlider.setTitle(tr(language, {"Slide duration", "滑音时长"}));

        intentChoice.setTitle(tr(language, l10n::autoStringIntent));
        rebuildCombo(intentChoice, [this](auto& box)
        {
            box.addItem(tr(language, l10n::letRing), 1);
            box.addItem(tr(language, l10n::melodyFirst), 2);
        });
        stringChoice.setTitle(tr(language, {"String selection", "选弦"}));
        rebuildCombo(stringChoice, [this](auto& box)
        {
            box.addItem(tr(language, l10n::autoString), 1);
            for (int s = 0; s < 6; ++s)
                box.addItem(l10n::lockString(language, 6 - s), s + 2);
        });
        rangeChoice.setTitle(tr(language, l10n::strumStrings));
        rebuildCombo(rangeChoice, [this](auto& box) { box.addItemList(l10n::strumRanges(language), 1); });

        bendChoice.setTitle(tr(language, {"Pitch bend range", "弯音范围"}));
        rebuildCombo(bendChoice, [this](auto& box)
        {
            for (int n = 1; n <= 24; ++n)
                box.addItem(tr(language, {"Bend +/- ", "弯音 ±"}) + juce::String(n) + tr(language, l10n::semitones), n);
        });
        mpeBendChoice.setTitle(tr(language, {"MPE member bend range", "MPE 成员通道弯音范围"}));
        mpeBendChoice.setTooltip(tr(language, {"Default MPE member bend range. Incoming MIDI RPN can override it.",
                                               "MPE 成员通道的默认弯音范围。收到的 MIDI RPN 可覆盖此设置。"}));
        rebuildCombo(mpeBendChoice, [this](auto& box)
        {
            for (int n = 1; n <= 96; ++n)
                box.addItem(tr(language, {"MPE Bend +/- ", "MPE 弯音 ±"}) + juce::String(n) + tr(language, l10n::semitones), n);
        });
        mpeStringToggle.setButtonText(tr(language, l10n::mpePerString));
        mpeStringToggle.setTooltip(tr(language, {"Assign MPE channels 2-7 to fixed strings. Channel 1 controls the whole zone.",
                                                 "将 MPE 通道 2–7 分配给固定琴弦。通道 1 控制整个区域。"}));
        updateChannelOrderLabel();
        repaint();
    }

    void placeMidiSetup(juce::Component& page)
    {
        page.addAndMakeVisible(lowFirst);
        page.addAndMakeVisible(bendChoice);
        page.addChildComponent(mpeBendChoice);
        page.addChildComponent(mpeStringToggle);
        mpeStringToggle.setBounds(312, 38, 140, 30);
        lowFirst.setBounds(464, 38, 155, 30);
        bendChoice.setBounds(631, 38, 186, 30);
        mpeBendChoice.setBounds(bendChoice.getBounds());
    }

    void syncKeyswitchLabels(const FacetKeyswitchMap::Notes& mapping)
    {
        const std::pair<juce::TextButton*, int> switches[] = {
            {&artSustain, 26}, {&artMute, 27}, {&artTap, 28},
            {&legOff, 23}, {&legHammer, 24}, {&legSlide, 25},
            {&strumDown, strumDownNote}, {&strumUp, strumUpNote},
        };
        for (const auto& [button, action] : switches)
        {
            const auto& actions = FacetKeyswitchMap::actions;
            const auto index = static_cast<size_t>(std::find(actions.begin(), actions.end(), action) - actions.begin());
            const int note = mapping[index];
            auto& props = button->getProperties();
            if (note == FacetKeyswitchMap::unassigned)
            {
                if (props.remove("keyLabel")) button->repaint();
            }
            else if (props.set("keyLabel", noteName(note)))
                button->repaint();
        }
    }

    void syncState(const FretboardSnapshot& snap, float pickupVal, float muteVal)
    {
        pkBridge.setToggleState(pickupVal < 0.28f, juce::dontSendNotification);
        pkMiddle.setToggleState(pickupVal >= 0.28f && pickupVal <= 0.72f, juce::dontSendNotification);
        pkNeck.setToggleState(pickupVal > 0.72f, juce::dontSendNotification);

        // A ComboBox popup delivers onChange asynchronously. Leave a new local
        // choice alone while the timer still sees the previous selection.
        if (lastDisplayedString != snap.selectedString)
        {
            lastDisplayedString = snap.selectedString;
            stringChoice.setSelectedId(snap.selectedString + 2, juce::dontSendNotification);
        }
        const bool mpe = state.getRawParameterValue("mpe")->load() >= 0.5f;
        const bool mpeByString = mpe && mpeStringToggle.getToggleState();
        const bool channelMode = !mpe && state.getRawParameterValue("midiGuitar")->load() >= 0.5f;
        const bool keyboardMode = !mpe && !channelMode;
        const bool strumming = keyboardMode && strumToggle.getToggleState();
        intentChoice.setEnabled(keyboardMode && !strumming && snap.selectedString < 0);
        lowFirst.setEnabled(channelMode || mpeByString);
        updateChannelOrderLabel();
        stringChoice.setVisible(!strumming);
        stringChoice.setEnabled(keyboardMode && !strumming);
        artTap.setVisible(!strumming);
        legOff.setVisible(!strumming);
        legHammer.setVisible(!strumming);
        legSlide.setVisible(!strumming);
        slideSlider.setVisible(!strumming);
        strumToggle.setEnabled(keyboardMode);
        bendChoice.setVisible(!mpe);
        mpeBendChoice.setVisible(mpe);
        mpeStringToggle.setVisible(mpe);
        rangeChoice.setEnabled(strumming);
        strumDown.setEnabled(strumming);
        strumUp.setEnabled(strumming);
        strumSlider.setEnabled(strumming);
        const bool isSustain = snap.articulation == 1 || (snap.articulation == 0 && muteVal < 0.5f);
        const bool isMute = snap.articulation == 2 || (snap.articulation == 0 && muteVal >= 0.5f);
        artSustain.setToggleState(isSustain, juce::dontSendNotification);
        artMute.setToggleState(isMute, juce::dontSendNotification);
        artTap.setToggleState(snap.articulation == 3, juce::dontSendNotification);
        legOff.setToggleState(snap.baseLegatoMode == 0, juce::dontSendNotification);
        legHammer.setToggleState(snap.baseLegatoMode == 1, juce::dontSendNotification);
        legSlide.setToggleState(snap.baseLegatoMode == 2, juce::dontSendNotification);
        slideSlider.setEnabled(snap.baseLegatoMode >= 2);
    }

    void paint(juce::Graphics& g) override
    {
        drawSettingsCard(g, {0.f, 0.f, 560.f, 436.f}, artTap.isVisible() ? tr(language, {"ARTICULATION & LEGATO", "演奏法与连奏"})
                                                                     : tr(language, {"STRUM ARTICULATION", "扫弦演奏法"}));
        drawSettingsCard(g, {578.f, 0.f, 594.f, 308.f}, tr(language, {"PLAYING CONTROLS", "演奏控制"}));
        drawSettingsCard(g, {578.f, 320.f, 594.f, 116.f}, tr(language, l10n::strum));

        g.setColour(juce::Colour(Palette::inkSecondary));
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 10.5f, juce::Font::bold)));

        g.drawText(tr(language, l10n::articulation), 20, 52, 400, 18, juce::Justification::centredLeft);
        if (slideSlider.isVisible())
        {
            g.drawText(tr(language, {"LEGATO MODE", "连奏模式"}), 20, 146, 400, 18, juce::Justification::centredLeft);
            g.drawText(tr(language, {"SLIDE DURATION", "滑音时长"}), 20, 224, 200, 18, juce::Justification::centredLeft);
            g.setColour(juce::Colour(Palette::sky));
            g.drawText(juce::String(juce::roundToInt(slideSlider.getValue())) + " ms", 460, 224, 80, 18, juce::Justification::centredRight);
            g.setColour(juce::Colour(Palette::inkSecondary));
        }
        g.drawText(tr(language, {"PICKUP SELECTOR (3-WAY)", "拾音器选择（三档）"}), 20, 320, 300, 18, juce::Justification::centredLeft);
        const auto duration = strumSlider.getBounds().withY(367).withHeight(18);
        g.drawText(tr(language, {"DURATION", "时长"}), duration, juce::Justification::centredLeft);
        g.setColour(juce::Colour(strumSlider.isEnabled() ? Palette::emerald : Palette::inkSecondary));
        g.drawText(juce::String(juce::roundToInt(strumSlider.getValue())) + " ms",
                   duration, juce::Justification::centredRight);
    }

    void resized() override
    {
        stringChoice.setBounds(20, 396, 166, 30);
        intentChoice.setBounds(197, 396, 166, 30);
        rangeChoice.setBounds(844, 324, 166, 26);
        strumToggle.setBounds(1024, 324, 128, 26);
        strumDown.setBounds(598, 371, 134, 44);
        strumUp.setBounds(744, 371, 134, 44);
        strumSlider.setBounds(906, 386, 246, 29);
        artSustain.setBounds(20, 78, 166, 42);
        artMute.setBounds(197, 78, 166, 42);
        artTap.setBounds(374, 78, 166, 42);

        legOff.setBounds(20, 172, 166, 42);
        legHammer.setBounds(197, 172, 166, 42);
        legSlide.setBounds(374, 172, 166, 42);

        slideSlider.setBounds(20, 241, 520, 32);

        pkBridge.setBounds(20, 346, 166, 40);
        pkMiddle.setBounds(197, 346, 166, 40);
        pkNeck.setBounds(374, 346, 166, 40);

        const int topKnob = 44;
        const int bottomKnob = 176;
        const int knobHeight = 118;
        volKnob.setBounds(650, topKnob, 180, knobHeight);
        toneKnob.setBounds(910, topKnob, 180, knobHeight);
        muteKnob.setBounds(650, bottomKnob, 180, knobHeight);
        posKnob.setBounds(910, bottomKnob, 180, knobHeight);
    }

private:
    void updateChannelOrderLabel()
    {
        const bool mpeByString = state.getRawParameterValue("mpe")->load() >= 0.5f && mpeStringToggle.getToggleState();
        lowFirst.setButtonText(mpeByString ? tr(language, {"Ch 2 = low string", "通道 2 = 最低音弦"})
                                          : tr(language, {"Ch 1 = low string", "通道 1 = 最低音弦"}));
    }

    void setupSwitchBtn(juce::TextButton& b, uint32_t accent, int midiKey, float vel)
    {
        b.getProperties().set("keyLabel", noteName(midiKey));
        b.getProperties().set("accentColour", static_cast<int>(accent));
        b.getProperties().set("ledPill", true);
        b.onClick = [this, midiKey, vel]
        {
            if (keyswitchCallback) keyswitchCallback(midiKey, vel);
        };
        addAndMakeVisible(b);
    }

    Language language = Language::en;
    juce::AudioProcessorValueTreeState& state;
    GuitarModelInfo model;
    std::function<void(int, float)> keyswitchCallback;

    StudioKnob muteKnob, volKnob, toneKnob, posKnob;
    juce::TextButton pkBridge, pkMiddle, pkNeck;
    juce::TextButton artSustain, artMute, artTap, legOff, legHammer, legSlide;
    juce::ComboBox intentChoice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> intentAttachment;
    juce::ComboBox stringChoice;
    int lastDisplayedString = -2;
    juce::TextButton lowFirst;
    juce::TextButton mpeStringToggle;
    juce::ComboBox bendChoice, mpeBendChoice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> orderAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> bendAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> mpeBendAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mpeStringAttachment;
    juce::Slider slideSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> slideAttachment;
    juce::ComboBox rangeChoice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rangeAttachment;
    juce::TextButton strumToggle, strumDown, strumUp;
    juce::Slider strumSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> strumAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> strumTimeAttachment;
};

class KeyswitchSettings final : public juce::Component
{
    struct Row
    {
        int action;
        l10n::Text name;
        l10n::Text behavior;
        l10n::Text group;
    };

    static constexpr std::array<Row, 10> techniqueRows{{
        {23, l10n::retrigger, l10n::latch, l10n::legato},
        {24, l10n::hammerPull, l10n::latch},
        {25, l10n::legatoSlide, l10n::latch},
        {holdHammerKey, l10n::hammerHold, l10n::hold},
        {holdSlideKey, l10n::slideHold, l10n::hold},
        {19, l10n::nextHammer, l10n::nextNote},
        {20, l10n::nextSlide, l10n::nextNote},
        {26, l10n::sustain, l10n::latch, l10n::articulation},
        {27, {"Palm mute", "手掌闷音"}, l10n::latch},
        {28, l10n::tapping, l10n::latch},
    }};

    static constexpr std::array<Row, 7> stringRows{{
        {29, l10n::automaticString, l10n::latch, l10n::stringSelection},
        {30, {}, l10n::latch},
        {31, {}, l10n::latch},
        {32, {}, l10n::latch},
        {33, {}, l10n::latch},
        {34, {}, l10n::latch},
        {35, {}, l10n::latch},
    }};

    static constexpr std::array<Row, 8> strumLeftRows{{
        {strumDownNote, l10n::downstroke, l10n::trigger, l10n::selectedRange},
        {strumUpNote, l10n::upstroke, l10n::trigger},
        {0, {}, l10n::trigger, l10n::fixedRanges},
        {1, {}, l10n::trigger},
        {2, {}, l10n::trigger},
        {3, {}, l10n::trigger},
        {4, {}, l10n::trigger},
        {5, {}, l10n::trigger},
    }};

    static constexpr std::array<Row, 8> strumRightRows{{
        {6, {}, l10n::trigger, l10n::fixedRanges},
        {7, {}, l10n::trigger},
        {8, {}, l10n::trigger},
        {9, {}, l10n::trigger},
        {10, {}, l10n::trigger},
        {11, {}, l10n::trigger},
        {FacetKeyswitchMap::strumDownHigh, {}, l10n::trigger},
        {FacetKeyswitchMap::strumUpHigh, {}, l10n::trigger},
    }};

    static constexpr int unassignedItem = 129;
    static constexpr int tableTop = 99, rowHeight = 34, rowStep = 38, groupHeight = 25;
    static constexpr int padding = 18, gutter = 18, noteWidth = 104, behaviorWidth = 112;
    static constexpr int noteInset = noteWidth + behaviorWidth + 25;

public:
    static constexpr int generalHeight = tableTop + 2 * groupHeight + static_cast<int>(techniqueRows.size()) * rowStep + 14;
    static constexpr int strumTop = generalHeight + 14;
    static constexpr int strumHeight = tableTop + 2 * groupHeight + static_cast<int>(strumLeftRows.size()) * rowStep + 14;
    static constexpr int preferredHeight = strumTop + strumHeight;

    explicit KeyswitchSettings(FacetKeyswitchMap* mapping) : map(mapping)
    {
        if (!map) return;
        visitRows([this](const Row& row, juce::Rectangle<int>)
        {
            const auto index = indexFor(row.action);
            auto& note = notes[index];
            note.setComponentID("keyswitchNote_" + juce::String(row.action));
            note.setJustificationType(juce::Justification::centred);
            note.getProperties().set("keyswitchNote", true);
            note.setColour(juce::ComboBox::textColourId, juce::Colour(Palette::amber));
            note.onChange = [this, index]
            {
                const auto item = notes[index].getSelectedId();
                if (item == 0) return;
                map->assign(index, item == unassignedItem ? FacetKeyswitchMap::unassigned : item - 1);
                refresh(map->snapshot());
            };
            addAndMakeVisible(note);
        });
        reset.onClick = [this] { map->reset(); refresh(map->snapshot()); };
        addAndMakeVisible(reset);
        setLanguage(Language::en);
        refresh(map->snapshot());
    }

    void setLanguage(Language selected)
    {
        language = selected;
        if (!map) return;
        reset.setButtonText(tr(language, {"Reset Keyswitches", "重置键位开关"}));
        visitRows([this](const Row& row, juce::Rectangle<int>)
        {
            auto& note = notes[indexFor(row.action)];
            const auto name = rowName(row);
            note.setTitle(language == Language::zh ? name + tr(language, {"", "的键位开关音符"})
                                                   : name + " keyswitch note");
            rebuildCombo(note, [this](auto& box)
            {
                box.addItem(tr(language, l10n::unassigned), unassignedItem);
                box.addSectionHeading(tr(language, {"Below ", "低于 "}) + noteName(36));
                for (int midi = 0; midi < 128; ++midi)
                {
                    if (midi == 97) box.addSectionHeading(tr(language, {"Above ", "高于 "}) + noteName(96));
                    if (FacetKeyswitchMap::isAssignable(midi)) box.addItem(noteName(midi), midi + 1);
                }
            });
        });
        repaint();
    }

    void refresh(const FacetKeyswitchMap::Notes& mapping)
    {
        // Keep an asynchronous edit in the combo box until its callback applies it.
        for (size_t i = 0; i < notes.size(); ++i)
            if (displayedNotes[i] != mapping[i])
            {
                const bool assigned = mapping[i] != FacetKeyswitchMap::unassigned;
                notes[i].setColour(juce::ComboBox::textColourId, juce::Colour(assigned ? Palette::amber : Palette::inkSecondary));
                notes[i].setSelectedId(assigned ? mapping[i] + 1 : unassignedItem, juce::dontSendNotification);
            }
        displayedNotes = mapping;
    }

    void resized() override
    {
        reset.setBounds(getWidth() - padding - 145, 42, 145, 26);
        visitRows([this](const Row& row, juce::Rectangle<int> bounds)
        {
            notes[indexFor(row.action)].setBounds(bounds.getRight() - noteInset, bounds.getY() + 4, noteWidth, 26);
        });
    }

    void paint(juce::Graphics& g) override
    {
        drawSettingsCard(g, getLocalBounds().withHeight(generalHeight).toFloat(), tr(language, {"KEYSWITCH MAP", "键位开关映射"}));
        drawSettingsCard(g, getLocalBounds().withY(strumTop).withHeight(strumHeight).toFloat(), tr(language, {"STRUM MODE KEYSWITCHES", "扫弦模式键位开关"}));
        g.setColour(juce::Colour(Palette::inkSecondary));
        g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 12.f, juce::Font::plain)));
        g.drawText(tr(language, {"String selection applies to single notes. Assigning an occupied note swaps bindings.", "选弦仅用于单音演奏。分配已占用的音符时，两个键位开关将交换绑定。"}),
                   padding, 42, getWidth() - 2 * padding - 164, 26, juce::Justification::centredLeft);

        g.drawText(tr(language, {"Active only in Strum mode.", "仅在扫弦模式下生效。"}), padding, strumTop + 42, getWidth() - 2 * padding, 26,
                   juce::Justification::centredLeft);
        const auto drawHeaders = [&](int top, int height)
        {
            g.setColour(juce::Colour(Palette::border));
            g.drawVerticalLine(getWidth() / 2, static_cast<float>(top + 76), static_cast<float>(top + height - 16));
            for (const auto column : columns())
            {
                g.setColour(juce::Colour(Palette::inkMuted));
                g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 11.f, juce::Font::bold)));
                g.drawText(tr(language, {"ACTION", "动作"}), column.getX() + 12, top + 76, 120, 20, juce::Justification::centredLeft);
                g.drawText(tr(language, {"NOTE", "音符"}), column.getRight() - noteInset, top + 76, noteWidth, 20, juce::Justification::centred);
                g.drawText(tr(language, {"BEHAVIOR", "触发方式"}), column.getRight() - behaviorWidth - 8, top + 76, behaviorWidth, 20, juce::Justification::centred);
                g.setColour(juce::Colour(Palette::border));
                g.drawHorizontalLine(top + 97, static_cast<float>(column.getX()), static_cast<float>(column.getRight()));
            }
        };
        drawHeaders(0, generalHeight);
        drawHeaders(strumTop, strumHeight);

        visitRows([&](const Row& row, juce::Rectangle<int> bounds)
        {
            const int x = bounds.getX();
            const int y = bounds.getY();
            if (row.group.en)
            {
                g.setColour(juce::Colour(Palette::inkSecondary));
                g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 11.f, juce::Font::bold)));
                g.drawText(tr(language, row.group), x + 12, y - groupHeight, bounds.getWidth() - 24, groupHeight,
                           juce::Justification::centredLeft);
            }

            g.setColour(juce::Colour(Palette::cardSubtle));
            g.fillRoundedRectangle(bounds.toFloat(), 6.f);
            g.setColour(juce::Colour(Palette::border));
            g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f), 6.f, 1.f);
            g.setColour(juce::Colour(Palette::inkSecondary));
            g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 12.f, juce::Font::bold)));
            const int textWidth = bounds.getWidth() - noteInset - 22;
            g.drawText(rowName(row), x + 12, y, textWidth, rowHeight, juce::Justification::centredLeft);
            g.setColour(juce::Colour(Palette::inkSecondary));
            g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 11.f, juce::Font::plain)));
            g.drawText(tr(language, row.behavior), bounds.getRight() - behaviorWidth - 8, y, behaviorWidth, rowHeight,
                       juce::Justification::centred);
        });
    }

private:
    juce::String rowName(const Row& row) const
    {
        if (row.name.en) return tr(language, row.name);
        const int action = row.action;
        if (action >= 30 && action <= 35) return l10n::lockString(language, 36 - action);
        if (action < 12) return l10n::fixedStrum(language, action % 2 == 0, action / 2, true);
        return l10n::fixedStrum(language, action == FacetKeyswitchMap::strumDownHigh, 6, true);
    }

    static size_t indexFor(int action)
    {
        const auto& defaults = FacetKeyswitchMap::actions;
        const auto match = std::find(defaults.begin(), defaults.end(), action);
        jassert(match != defaults.end());
        return static_cast<size_t>(match - defaults.begin());
    }

    std::array<juce::Rectangle<int>, 2> columns() const
    {
        const int width = (getWidth() - 2 * padding - gutter) / 2;
        return {juce::Rectangle<int>{padding, 0, width, getHeight()},
                juce::Rectangle<int>{getWidth() - padding - width, 0, width, getHeight()}};
    }

    template <typename Visitor>
    void visitRows(Visitor visit) const
    {
        const auto bounds = columns();
        auto visitColumn = [&](const auto& rows, juce::Rectangle<int> column, int top)
        {
            int y = top + tableTop;
            for (const auto& row : rows)
            {
                if (row.group.en) y += groupHeight;
                visit(row, column.withY(y).withHeight(rowHeight));
                y += rowStep;
            }
        };
        visitColumn(techniqueRows, bounds[0], 0);
        visitColumn(stringRows, bounds[1], 0);
        visitColumn(strumLeftRows, bounds[0], strumTop);
        visitColumn(strumRightRows, bounds[1], strumTop);
    }

    Language language = Language::en;
    FacetKeyswitchMap* map;
    FacetKeyswitchMap::Notes displayedNotes = []
    {
        FacetKeyswitchMap::Notes empty;
        empty.fill(-2);
        return empty;
    }();
    std::array<juce::ComboBox, FacetKeyswitchMap::defaults.size()> notes;
    juce::TextButton reset;
};

// Subpage 2: 6-String Tuning & MIDI CC Control Mapping
class TuningAndCcSubpage final : public juce::Component
{
public:
    TuningAndCcSubpage(juce::AudioProcessorValueTreeState& apvts, const GuitarModelInfo& info)
        : state(apvts), model(info)
    {
        auto addPreset = [&](juce::TextButton& b, const juce::String& name, std::array<int, 6> targetMidi)
        {
            b.setButtonText(name);
            b.onClick = [this, targetMidi]
            {
                for (int s = 0; s < 6; ++s)
                {
                    const int delta = std::clamp(targetMidi[static_cast<size_t>(s)] - model.openMidi[static_cast<size_t>(s)], -5, 5);
                    if (auto* p = state.getParameter("tune" + juce::String(s)))
                    {
                        p->beginChangeGesture();
                        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(delta)));
                        p->endChangeGesture();
                    }
                }
                repaint();
            };
            addAndMakeVisible(b);
        };

        addPreset(presetStandard, tr(language, l10n::standard), {40, 45, 50, 55, 59, 64});
        addPreset(presetDropD, "Drop D", {38, 45, 50, 55, 59, 64});
        addPreset(presetFacgce, "FACGCE", {41, 45, 48, 55, 60, 64});
        addPreset(presetDadgad, "DADGAD", {38, 45, 50, 55, 57, 62});

        for (int s = 0; s < 6; ++s)
        {
            downBtns[static_cast<size_t>(s)].setButtonText("-");
            upBtns[static_cast<size_t>(s)].setButtonText("+");
            downBtns[static_cast<size_t>(s)].onClick = [this, s] { nudgeString(s, -1); };
            upBtns[static_cast<size_t>(s)].onClick = [this, s] { nudgeString(s, +1); };
            addAndMakeVisible(downBtns[static_cast<size_t>(s)]);
            addAndMakeVisible(upBtns[static_cast<size_t>(s)]);
        }

        capoToggle.setClickingTogglesState(true);
        capoToggle.getProperties().set("accentColour", static_cast<int>(Palette::amber));
        capoToggle.getProperties().set("ledPill", true);
        capoToggle.onStateChange = [this]
        {
            const bool on = capoToggle.getToggleState();
            capoToggle.setButtonText(tr(language, on ? l10n::capoOn : l10n::capoOff));
            capoDownBtn.setEnabled(on);
            capoUpBtn.setEnabled(on);
            repaint();
        };
        addAndMakeVisible(capoToggle);
        capoToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "capoOn", capoToggle);
        capoDownBtn.setButtonText("-");
        capoUpBtn.setButtonText("+");
        capoDownBtn.onClick = [this] { nudgeCapo(-1); };
        capoUpBtn.onClick = [this] { nudgeCapo(+1); };
        addAndMakeVisible(capoDownBtn);
        addAndMakeVisible(capoUpBtn);
        capoDownBtn.setEnabled(capoToggle.getToggleState());
        capoUpBtn.setEnabled(capoToggle.getToggleState());

        const std::array<const char*, 4> ccIds{"ccHandPos", "ccMute", "ccVolume", "ccTone"};
        for (size_t i = 0; i < 4; ++i)
        {
            auto& box = ccBoxes[i];
            const char* pid = ccIds[i];
            box.onChange = [this, &box, pid]
            {
                const int val = std::max(0, box.getSelectedId() - 1);
                if (auto* p = state.getParameter(pid))
                {
                    p->beginChangeGesture();
                    p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(val)));
                    p->endChangeGesture();
                }
            };
            addAndMakeVisible(box);
        }
        setLanguage(Language::en);
        syncState({});
    }

    void setLanguage(Language selected)
    {
        language = selected;
        presetStandard.setButtonText(tr(language, l10n::standard));
        capoToggle.setButtonText(tr(language, capoToggle.getToggleState() ? l10n::capoOn : l10n::capoOff));
        for (auto& box : ccBoxes)
        {
            rebuildCombo(box, [this](auto& menu)
            {
                menu.addItem(tr(language, l10n::off), 1);
                for (int cc = 1; cc <= 119; ++cc)
                    menu.addItem("CC " + juce::String(cc) + ccHint(cc), cc + 1);
            });
        }
        repaint();
    }

    void syncState(const FretboardSnapshot& snap)
    {
        lastSnap = snap;
        const std::array<const char*, 4> ccIds{"ccHandPos", "ccMute", "ccVolume", "ccTone"};
        for (size_t i = 0; i < 4; ++i)
        {
            if (auto* raw = state.getRawParameterValue(ccIds[i]))
            {
                const int cc = std::clamp(static_cast<int>(std::lround(raw->load(std::memory_order_relaxed))), 0, 119);
                if (ccBoxes[i].getSelectedId() != cc + 1)
                    ccBoxes[i].setSelectedId(cc + 1, juce::dontSendNotification);
            }
        }
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        drawSettingsCard(g, {0.f, 0.f, 560.f, 436.f}, tr(language, {"6-STRING TUNING", "六弦调弦"}));
        drawSettingsCard(g, {578.f, 0.f, 594.f, 436.f}, tr(language, {"MIDI CC CONTROL", "MIDI CC 控制"}));

        const bool capoActive = state.getRawParameterValue("capoOn") != nullptr
            && state.getRawParameterValue("capoOn")->load(std::memory_order_relaxed) >= 0.5f;
        const int capoFret = std::clamp(readIntParam("capoFret", 2), 1, 12);

        // Tuning rows (String 1 top .. String 6 bottom)
        for (int row = 0; row < 6; ++row)
        {
            const int s = 5 - row;
            const float y = 94.f + static_cast<float>(row) * 43.f;
            juce::Rectangle<float> rowBox(20.f, y, 520.f, 36.f);
            g.setColour(juce::Colour(Palette::cardSubtle));
            g.fillRoundedRectangle(rowBox, 6.f);
            g.setColour(juce::Colour(Palette::border));
            g.drawRoundedRectangle(rowBox, 6.f, 1.f);

            const int offset = readIntParam("tune" + juce::String(s), 0);
            const int midi = model.openMidi[static_cast<size_t>(s)] + offset;
            const auto openNoteName = noteName(midi);
            const auto offStr = (offset > 0 ? "+" : "") + juce::String(offset) + tr(language, l10n::semitones);

            g.setColour(juce::Colour(Palette::inkSecondary));
            g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 12.f, juce::Font::bold)));
            g.drawText(l10n::stringNumber(language, 6 - s), 34, static_cast<int>(y), 90, 36, juce::Justification::centredLeft);

            g.setColour(juce::Colour(Palette::amber));
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 13.5f, juce::Font::bold)));
            if (capoActive)
            {
                const juce::String capoNote = noteName(midi + capoFret);
                g.drawText(openNoteName + " -> " + capoNote, 130, static_cast<int>(y), 115, 36, juce::Justification::centred);
            }
            else
            {
                g.drawText(openNoteName, 160, static_cast<int>(y), 70, 36, juce::Justification::centred);
            }

            g.setColour(juce::Colour(Palette::inkMuted));
            g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 11.f, juce::Font::plain)));
            g.drawText(offStr, 255, static_cast<int>(y), 70, 36, juce::Justification::centred);
        }

        // Physical Capo control bar
        juce::Rectangle<float> capoBox(20.f, 362.f, 520.f, 54.f);
        g.setColour(juce::Colour(Palette::cardSubtle));
        g.fillRoundedRectangle(capoBox, 7.f);
        g.setColour(capoActive ? juce::Colour(Palette::amber).withAlpha(0.65f) : juce::Colour(Palette::border));
        g.drawRoundedRectangle(capoBox, 7.f, 1.f);

        g.setColour(juce::Colour(Palette::inkPrimary));
        g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 12.f, juce::Font::bold)));
        g.drawText(tr(language, l10n::physicalCapo), 34, 370, 120, 20, juce::Justification::centredLeft);
        g.setColour(juce::Colour(Palette::inkMuted));
        g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 10.f, juce::Font::plain)));
        g.drawText(capoActive ? tr(language, {"Clamped on fretboard (drag on neck)", "已夹在指板上（可沿琴颈拖动）"}) : tr(language, {"Off (hidden on guitar view)", "已关闭（吉他视图中隐藏）"}),
                   34, 390, 210, 18, juce::Justification::centredLeft);

        g.setColour(juce::Colour(capoActive ? Palette::amber : Palette::inkMuted));
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 12.5f, juce::Font::bold)));
        g.drawText(l10n::fret(language, capoFret) + " (+" + juce::String(capoFret) + tr(language, l10n::semitones) + ")",
                   334, 362, 96, 54, juce::Justification::centred);

        // MIDI CC rows
        constexpr std::array<std::pair<l10n::Text, l10n::Text>, 4> ccRows{{
            {{"Fret Hand Position (0-20)", "左手把位 (0–20)"}, {"Moves neck bracket & auto-fingering", "移动指板上的把位标记，调整自动指法"}},
            {{"Palm Mute Depth", "手掌闷音程度"}, {"Controls bridge muting damping", "调节琴桥处的闷音阻尼"}},
            {{"Guitar Volume", "吉他音量"}, {"Controls master instrument volume", "调节乐器总音量"}},
            {{"Guitar Tone", "吉他音色"}, {"Controls passive RC lowpass tone", "调节无源 RC 低通滤波音色"}}
        }};

        for (int i = 0; i < 4; ++i)
        {
            const float y = 62.f + static_cast<float>(i) * 76.f;
            juce::Rectangle<float> box(598.f, y, 554.f, 62.f);
            g.setColour(juce::Colour(Palette::cardSubtle));
            g.fillRoundedRectangle(box, 7.f);
            g.setColour(juce::Colour(Palette::border));
            g.drawRoundedRectangle(box, 7.f, 1.f);

            g.setColour(juce::Colour(Palette::inkPrimary));
            g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 12.5f, juce::Font::bold)));
            g.drawText(tr(language, ccRows[static_cast<size_t>(i)].first), 614, static_cast<int>(y + 8), 270, 22, juce::Justification::centredLeft);

            g.setColour(juce::Colour(Palette::inkMuted));
            g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 10.5f, juce::Font::plain)));
            g.drawText(tr(language, ccRows[static_cast<size_t>(i)].second), 614, static_cast<int>(y + 32), 290, 20, juce::Justification::centredLeft);
        }

        // Live MIDI CC monitor footer
        juce::Rectangle<float> mon(598.f, 376.f, 554.f, 40.f);
        g.setColour(juce::Colour(Palette::cardSubtle));
        g.fillRoundedRectangle(mon, 6.f);
        g.setColour(juce::Colour(Palette::border));
        g.drawRoundedRectangle(mon, 6.f, 1.f);
        const juce::String ccTxt = lastSnap.lastCcNum >= 0
            ? tr(language, {"LAST MIDI CC RECEIVED:  CC ", "最近收到的 MIDI CC:  CC "}) + juce::String(lastSnap.lastCcNum) + "  =  " + juce::String(lastSnap.lastCcVal)
            : tr(language, {"MIDI CC MONITOR:  Send any MIDI CC to test live routing", "MIDI CC 监视: 发送任意 MIDI CC 以测试实时映射"});
        g.setColour(lastSnap.lastCcNum >= 0 ? juce::Colour(Palette::sky) : juce::Colour(Palette::inkMuted));
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 10.5f, juce::Font::bold)));
        g.drawText(ccTxt, mon.reduced(14.f, 0.f).toNearestInt(), juce::Justification::centredLeft);
    }

    void resized() override
    {
        presetFacgce.setBounds(20, 52, 124, 32);
        presetStandard.setBounds(152, 52, 124, 32);
        presetDropD.setBounds(284, 52, 124, 32);
        presetDadgad.setBounds(416, 52, 124, 32);

        for (int row = 0; row < 6; ++row)
        {
            const int s = 5 - row;
            const int y = 98 + row * 43;
            downBtns[static_cast<size_t>(s)].setBounds(432, y, 42, 28);
            upBtns[static_cast<size_t>(s)].setBounds(484, y, 42, 28);
        }

        capoToggle.setBounds(238, 374, 92, 30);
        capoDownBtn.setBounds(432, 375, 42, 28);
        capoUpBtn.setBounds(484, 375, 42, 28);

        for (int i = 0; i < 4; ++i)
            ccBoxes[static_cast<size_t>(i)].setBounds(936, 77 + i * 76, 200, 32);
    }

private:
    juce::String ccHint(int cc) const
    {
        if (cc == 1) return tr(language, {" (Mod)", "（调制）"});
        if (cc == 7) return tr(language, {" (Vol)", "（音量）"});
        if (cc == 11) return tr(language, {" (Expr)", "（表情）"});
        if (cc == 20) return tr(language, {" (Pos)", "（把位）"});
        if (cc == 74) return tr(language, {" (Tone)", "（音色）"});
        return {};
    }

    int readIntParam(const juce::String& id, int fallback) const noexcept
    {
        if (auto* p = state.getRawParameterValue(id))
            return static_cast<int>(std::lround(p->load(std::memory_order_relaxed)));
        return fallback;
    }

    void nudgeString(int s, int delta)
    {
        const juce::String id = "tune" + juce::String(s);
        const int cur = readIntParam(id, 0);
        const int next = std::clamp(cur + delta, -5, 5);
        if (auto* p = state.getParameter(id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(next)));
            p->endChangeGesture();
        }
        repaint();
    }

    void nudgeCapo(int delta)
    {
        const int cur = readIntParam("capoFret", 2);
        const int next = std::clamp(cur + delta, 1, 12);
        if (auto* p = state.getParameter("capoFret"))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(next)));
            p->endChangeGesture();
        }
        repaint();
    }

    Language language = Language::en;
    juce::AudioProcessorValueTreeState& state;
    GuitarModelInfo model;
    FretboardSnapshot lastSnap{};

    juce::TextButton presetStandard, presetDropD, presetFacgce, presetDadgad;
    std::array<juce::TextButton, 6> downBtns, upBtns;
    juce::TextButton capoToggle, capoDownBtn, capoUpBtn;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> capoToggleAttachment;
    std::array<juce::ComboBox, 4> ccBoxes;
};

class FacetEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    FacetEditor(juce::AudioProcessor& proc,
                 juce::AudioProcessorValueTreeState& apvts,
                 juce::MidiKeyboardState& keyState,
                 const AtomicFretboardState& telemetry,
                 const GuitarModelInfo& info,
                 std::function<void(int stringIdx, int fret, float velocity)> onFretPluck,
                 std::function<void(int stringIdx, int fret)> onFretRelease,
                 std::function<void(int keyswitchMidi, float velocity)> onKeyswitch,
                 std::function<void()> onPanic, FacetKeyswitchMap* mapping,
                 FacetRecorder& capture, std::function<facet_tab::Context()> tabSetup)
        : AudioProcessorEditor(proc),
          state(apvts),
          keyboardState(keyState),
          boardTelemetry(telemetry),
          model(info),
          keyswitchMap(mapping),
          guitarStage(info, apvts, std::move(onFretPluck), std::move(onFretRelease)),
          settingsPage(apvts, info, onKeyswitch),
          keyswitchSettings(mapping),
          tuningCcPage(apvts, info),
          keyboard(keyState, info),
          panicCallback(std::move(onPanic)),
          recorder(capture),
          tabContext(std::move(tabSetup))
    {
        setLookAndFeel(&look);
        addAndMakeVisible(tabPlayer);
        addAndMakeVisible(tabSettings);
        addAndMakeVisible(playerContent);
        addChildComponent(settingsPage);
        addChildComponent(settingsViewport);
        settingsViewport.setScrollBarsShown(true, false);
        settingsViewport.setScrollBarThickness(10);
        settingsViewport.setSingleStepSizes(0, 38);
        settingsViewport.setViewedComponent(&settingsContent, false);
        capoButton.setClickingTogglesState(true);
        capoButton.getProperties().set("accentColour", static_cast<int>(Palette::amber));
        capoButton.onStateChange = [this]
        {
            const bool on = capoButton.getToggleState();
            const int fret = std::clamp(static_cast<int>(std::lround(readParam("capoFret", 2.f))), 1, 12);
            capoButton.setButtonText(l10n::capoFret(language, on ? fret : 0));
        };
        playerContent.addAndMakeVisible(capoButton);
        capoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, "capoOn", capoButton);
        midiMode.setClickingTogglesState(true);
        midiMode.onStateChange = [this]
        {
            midiMode.setButtonText(tr(language, midiMode.getToggleState() ? l10n::midiGuitarOn : l10n::midiGuitarOff));
        };
        settingsContent.addAndMakeVisible(midiMode);
        modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, "midiGuitar", midiMode);
        mpeMode.setClickingTogglesState(true);
        mpeMode.onStateChange = [this]
        {
            const bool enabled = mpeMode.getToggleState();
            mpeMode.setButtonText(tr(language, enabled ? l10n::mpeOn : l10n::mpeOff));
            midiMode.setEnabled(!enabled);
        };
        settingsContent.addAndMakeVisible(mpeMode);
        mpeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, "mpe", mpeMode);
        playerContent.addAndMakeVisible(modeToggle);
        playerContent.addAndMakeVisible(guitarSelector);
        playerContent.addAndMakeVisible(panicButton);
        playerContent.addAndMakeVisible(guitarStage);
        settingsContent.addAndMakeVisible(tuningCcPage);
        midiSetupTitle.setFont(juce::Font(juce::FontOptions(monoFontFamily, 11.f, juce::Font::bold)));
        midiSetupTitle.setColour(juce::Label::textColourId, juce::Colour(Palette::inkSecondary));
        settingsContent.addAndMakeVisible(midiSetupTitle);
        displaySetupTitle.setFont(juce::Font(juce::FontOptions(monoFontFamily, 11.f, juce::Font::bold)));
        displaySetupTitle.setColour(juce::Label::textColourId, juce::Colour(Palette::inkSecondary));
        settingsContent.addAndMakeVisible(displaySetupTitle);
        orientationChoice.onChange = [this]
        {
            guitarStage.setHeadstockLeft(orientationChoice.getSelectedId() != 2);
        };
        settingsContent.addAndMakeVisible(orientationChoice);
        languageSetupTitle.setFont(midiSetupTitle.getFont());
        languageSetupTitle.setColour(juce::Label::textColourId, juce::Colour(Palette::inkSecondary));
        settingsContent.addAndMakeVisible(languageSetupTitle);
        languageChoice.setComponentID("uiLanguage");
        languageChoice.addItemList(l10n::languages(), 1);
        settingsContent.addAndMakeVisible(languageChoice);
        languageChoiceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            state, "uiLanguage", languageChoice);
        settingsPage.placeMidiSetup(settingsContent);
        settingsContent.addAndMakeVisible(keyswitchSettings);
        addAndMakeVisible(keyboard);
        addAndMakeVisible(keyLeft);
        addAndMakeVisible(keyFit);
        addAndMakeVisible(keyRight);

        auto setupTab = [&](juce::TextButton& b, int idx)
        {
            b.getProperties().set("navTab", true);
            b.getProperties().set("accentColour", static_cast<int>(Palette::amber));
            b.onClick = [this, idx] { selectPage(idx); };
        };
        setupTab(tabPlayer, 0);
        setupTab(tabSettings, 1);
        playerControlsButton.setComponentID("playerControlsButton");
        playerControlsButton.getProperties().set("gearIcon", true);
        playerControlsButton.onClick = [this] { selectPage(activePage == playingControlsPage ? 0 : playingControlsPage); };
        backToPlayer.onClick = [this] { selectPage(0); };
        addAndMakeVisible(playerControlsButton);
        addChildComponent(backToPlayer);

        modeToggle.setComponentID("markerMode");
        modeToggle.setClickingTogglesState(true);
        modeToggle.setToggleState(true, juce::dontSendNotification);
        modeToggle.getProperties().set("accentColour", static_cast<int>(Palette::amber));
        modeToggle.onClick = [this]
        {
            const bool notes = modeToggle.getToggleState();
            guitarStage.setShowNoteNames(notes);
            modeToggle.setButtonText(labelModeText());
        };

        guitarSelector.setComponentID("guitarModel");
        guitarSelector.getProperties().set("guitarSwatch", true);
        guitarSelector.getProperties().set("accentColour", static_cast<int>(Palette::cyanBodyShade));
        if (auto* guitarParam = state.getParameter("guitarModel"))
        {
            guitarAttachment = std::make_unique<juce::ParameterAttachment>(
                *guitarParam,
                [this](float value)
                {
                    const bool legacy = value >= 0.5f;
                    guitarSelector.setToggleState(legacy, juce::dontSendNotification);
                    guitarStage.setLegacyGuitarFinish(legacy);
                    updateGuitarSelectorTooltip();
                    guitarSelector.repaint();
                });
            guitarSelector.onClick = [this]
            {
                guitarAttachment->setValueAsCompleteGesture(guitarSelector.getToggleState() ? 0.f : 1.f);
            };
            guitarAttachment->sendInitialUpdate();
        }

        panicButton.getProperties().set("accentColour", static_cast<int>(Palette::rose));
        panicButton.onClick = [this] { if (panicCallback) panicCallback(); };

        recordButton.setClickingTogglesState(true);
        recordButton.getProperties().set("accentColour", static_cast<int>(Palette::rose));
        recordButton.onClick = [this]
        {
            recorder.setArmed(recordButton.getToggleState());
            updateRecordingUi();
        };
        playerContent.addAndMakeVisible(recordButton);
        exportTabButton.getProperties().set("accentColour", static_cast<int>(Palette::emerald));
        exportTabButton.onClick = [this] { exportTab(); };
        playerContent.addAndMakeVisible(exportTabButton);

        keyLeft.onClick = [this] { moveKeyboard(-12); };
        keyRight.onClick = [this] { moveKeyboard(12); };
        keyFit.onClick = [this] { fitKeyboard(); };

        keyboard.onHoverKeyChanged = [this](int midiNote, float cx)
        {
            hoveredKeyboardNote = midiNote;
            hoveredKeyboardX = cx;
            repaint();
        };

        languageAttachment = std::make_unique<juce::ParameterAttachment>(
            *state.getParameter("uiLanguage"),
            [this](float value) { applyLanguage(value < 0.5f ? Language::en : Language::zh); });
        languageAttachment->sendInitialUpdate();
        orientationAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            state, "guitarOrientation", orientationChoice);

        setResizable(true, true);
        setResizeLimits(920, 480, 2400, 1280);
        setSize(1200, 620);
        selectPage(0);
        fitKeyboard();
        timerCallback();
        startTimerHz(60);
    }

    ~FacetEditor() override
    {
        stopTimer();
        guitarAttachment.reset();
        languageAttachment.reset();
        setLookAndFeel(nullptr);
    }

    void selectPage(int pageIndex)
    {
        activePage = std::clamp(pageIndex, 0, playingControlsPage);
        const bool showingControls = activePage == playingControlsPage;
        tabPlayer.setToggleState(activePage != 1, juce::dontSendNotification);
        tabSettings.setToggleState(activePage == 1, juce::dontSendNotification);
        playerContent.setVisible(activePage == 0);
        settingsPage.setVisible(showingControls);
        backToPlayer.setVisible(showingControls);
        playerControlsButton.setVisible(activePage != 1);
        playerControlsButton.setToggleState(showingControls, juce::dontSendNotification);
        updatePlayingControlsTooltip();
        settingsViewport.setVisible(activePage == 1);
        if (activePage == 1) tuningCcPage.syncState(snapshot);
        repaint();
    }

    void setSimulatedHoverKey(int midiNote)
    {
        hoveredKeyboardNote = midiNote;
        hoveredKeyboardX = midiNote >= 0 ? keyboard.getRectangleForKey(midiNote).getCentreX() : 0.f;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        juce::ColourGradient bgGrad(juce::Colour(Palette::bgTop), 0.f, 0.f,
                                    juce::Colour(Palette::bgBottom), 0.f, static_cast<float>(getHeight()), false);
        g.setGradientFill(bgGrad);
        g.fillAll();

        g.addTransform(designTransform());

        drawHeader(g);
        if (activePage == 0)
            drawPlayerStatusStrip(g);
        drawStatusBar(g);
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        // Floating full-name tooltip callout above hovered Keyswitch key
        if (hoveredKeyboardNote >= 0)
        {
            const bool strumming = readParam("mpe", 0.f) < .5f && readParam("midiGuitar", 0.f) < .5f
                && readParam("strum", 0.f) >= .5f;
            const juce::String fullText = keyboard.keyswitchTooltip(hoveredKeyboardNote, strumming);
            if (fullText.isNotEmpty())
            {
                g.addTransform(designTransform());
                const float kbX = static_cast<float>(keyboard.getX()) + hoveredKeyboardX;
                const float kbY = static_cast<float>(keyboard.getY());
                const float w = 276.f;
                const float h = 26.f;
                const float x = std::clamp(kbX - w * 0.5f, 16.f, 1184.f - w);
                const float y = kbY - h - 6.f;
                juce::Rectangle<float> tip(x, y, w, h);

                g.setColour(juce::Colours::black.withAlpha(0.18f));
                g.fillRoundedRectangle(tip.translated(0.f, 2.f), 6.f);
                g.setColour(juce::Colour(Palette::inkPrimary));
                g.fillRoundedRectangle(tip, 6.f);
                g.setColour(juce::Colour(Palette::amberBright));
                g.drawRoundedRectangle(tip, 6.f, 1.1f);
                g.setColour(juce::Colours::white);
                g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 10.5f, juce::Font::bold)));
                g.drawText(fullText, tip.toNearestInt(), juce::Justification::centred);
            }
        }
    }

    void resized() override
    {
        tabPlayer.setBounds(228, 10, 96, 28);
        tabSettings.setBounds(330, 10, 104, 28);

        backToPlayer.setBounds(446, 10, 114, 28);
        playerControlsButton.setBounds(1133, 60, 36, 36);
        playerContent.setBounds(14, 56, 1172, 404);
        settingsViewport.setBounds(14, 56, 1182, 438);
        guitarStage.setBounds(0, 0, 1172, 358);
        capoButton.setBounds(0, 366, 104, 28);
        modeToggle.setBounds(114, 366, 112, 28);
        guitarSelector.setBounds(modeToggle.getRight() + 10, modeToggle.getY(),
                                 modeToggle.getHeight(), modeToggle.getHeight());
        panicButton.setBounds(1106, 366, 66, 28);
        recordButton.setBounds(274, 366, 132, 28);
        exportTabButton.setBounds(414, 366, 150, 28);
        settingsPage.setBounds(14, 56, 1172, 438);

        const int tuningTop = 84;
        constexpr int tuningHeight = 438;
        const int keyswitchTop = tuningTop + tuningHeight + 14;
        keyswitchSettings.setBounds(0, keyswitchTop, 1172, KeyswitchSettings::preferredHeight);
        settingsContent.setSize(1172, keyswitchTop + KeyswitchSettings::preferredHeight);
        tuningCcPage.setBounds(0, tuningTop, 1172, tuningHeight);
        midiSetupTitle.setBounds(15, 8, 170, 20);
        midiMode.setBounds(20, 38, 156, 30);
        mpeMode.setBounds(188, 38, 112, 30);
        displaySetupTitle.setBounds(960, 8, 192, 20);
        orientationChoice.setBounds(960, 38, 192, 30);
        languageSetupTitle.setBounds(829, 8, 119, 20);
        languageChoice.setBounds(829, 38, 119, 30);

        keyLeft.setBounds(14, 514, 30, 24);
        keyFit.setBounds(14, 541, 30, 24);
        keyRight.setBounds(14, 568, 30, 24);
        keyboard.setBounds(50, 514, 1136, 78);

        auto t = designTransform();
        for (auto* child : getChildren())
            child->setTransform(t);

        layoutKeyboard();
    }

private:
    void applyLanguage(Language selected)
    {
        language = selected;
        tabPlayer.setButtonText(tr(language, {"PLAYER", "演奏"}));
        tabSettings.setButtonText(tr(language, {"SETTINGS", "设置"}));
        backToPlayer.setButtonText(tr(language, {"Back to Player", "返回演奏页"}));
        playerControlsButton.setTitle(tr(language, {"Playing controls", "演奏控制"}));
        updatePlayingControlsTooltip();
        capoButton.setTooltip(tr(language, {"Physical capo. Raises open string pitches and clamps the fretboard (frets 1-12).",
                                            "物理变调夹。夹在第 1–12 品，可提高空弦音高。"}));
        midiMode.setTooltip(tr(language, {"One MIDI channel per guitar string. Paused while MPE is enabled.",
                                          "每根琴弦使用一个 MIDI 通道。启用 MPE 时暂停。"}));
        mpeMode.setTooltip(tr(language, {"MPE Lower Zone. Enable MPE Per String for fixed string channels.",
                                         "使用 MPE 低区。启用 MPE 逐弦分配可固定琴弦通道。"}));
        capoButton.onStateChange();
        midiMode.onStateChange();
        mpeMode.onStateChange();
        modeToggle.setButtonText(labelModeText());
        updateGuitarSelectorTooltip();
        panicButton.setButtonText(tr(language, {"PANIC", "一键消音"}));
        recordButton.setTooltip(tr(language, {"Capture what you play. Stop recording, then export it as guitar tab.",
                                              "录下你弹的内容。停止录制后即可导出吉他 tab。"}));
        exportTabButton.setTooltip(tr(language, {"Export the recorded take as an engraved PDF tablature (plain text is still available).",
                                                 "把刚录下的乐句导出成排好版的 PDF 吉他谱（也可以存成纯文本）。"}));
        updateRecordingUi();
        keyFit.setButtonText(tr(language, {"Fit", "适配"}));

        midiSetupTitle.setText(tr(language, {"MIDI INPUT", "MIDI 输入"}), juce::dontSendNotification);
        displaySetupTitle.setText(tr(language, {"GUITAR VIEW", "吉他视图"}), juce::dontSendNotification);
        languageSetupTitle.setText(tr(language, l10n::language), juce::dontSendNotification);
        languageChoice.setTitle(tr(language, {"Interface language", "界面语言"}));
        orientationChoice.setTitle(tr(language, l10n::guitarOrientation));
        orientationChoice.setTooltip(tr(language, {"Choose whether the guitar headstock faces left or right on the Player page.",
                                                    "设置演奏页上吉他琴头的朝向。"}));
        rebuildCombo(orientationChoice, [this](auto& box)
        {
            box.addItem(tr(language, l10n::headstockLeft), 1);
            box.addItem(tr(language, l10n::headstockRight), 2);
        });

        settingsPage.setLanguage(language);
        keyswitchSettings.setLanguage(language);
        tuningCcPage.setLanguage(language);
        guitarStage.setLanguage(language);
        keyboard.setLanguage(language);
        repaint();
    }

    void updateRecordingUi()
    {
        const bool armed = recorder.isArmed();
        const int count = recorder.eventCount();
        juce::String text = armed ? tr(language, {"REC ", "录音 "}) + juce::String(count)
                                  : tr(language, {"Record", "录制"});
        if (!armed && count > 0) text += " (" + juce::String(count) + ")";
        if (recordButton.getButtonText() != text)
            recordButton.setButtonText(text);
        exportTabButton.setButtonText(tr(language, {"Export Tab", "导出 Tab"}));
        exportTabButton.setEnabled(count > 0);
    }

    void exportTab()
    {
        const auto take = recorder.copy();
        auto notes = facet_tab::notesFromEvents(take.events);
        if (notes.empty())
        {
            juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                tr(language, {"Facet", "Facet"}),
                tr(language, {"Record a take first.", "先录一段再导出。"}));
            return;
        }

        const auto context = tabContext ? tabContext() : facet_tab::Context{};
        facet_tab::Input input;
        input.notes = std::move(notes);
        input.tuning = context.tuning;
        input.capo = context.capo;
        input.bpm = take.bpm > 1.0 ? take.bpm : 120.0;
        input.capturedAt = juce::Time::getCurrentTime().formatted("%Y-%m-%d %H:%M").toStdString();

        const auto layout = facet_tab::layoutTab(input);
        if (!layout.ok)
        {
            juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                tr(language, {"Facet", "Facet"}), juce::String(layout.error));
            return;
        }

        const auto suggested = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
            .getChildFile("Facet Tab " + juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S") + ".pdf");
        tabChooser = std::make_unique<juce::FileChooser>(tr(language, {"Save guitar tab", "保存吉他谱"}),
                                                         suggested, "*.pdf;*.txt");
        tabChooser->launchAsync(juce::FileBrowserComponent::saveMode
                                    | juce::FileBrowserComponent::canSelectFiles
                                    | juce::FileBrowserComponent::warnAboutOverwriting,
            [this, layout](const juce::FileChooser& chooser)
            {
                auto file = chooser.getResult();
                if (file == juce::File()) return;
                bool written = false;
                if (file.hasFileExtension("txt"))
                {
                    written = file.replaceWithText(juce::String::fromUTF8(facet_tab::renderAscii(layout).c_str()));
                }
                else
                {
                    if (!file.hasFileExtension("pdf"))
                        file = file.withFileExtension(".pdf");
                    const auto pdf = facet_pdf::render(layout);
                    written = !pdf.empty() && file.replaceWithData(pdf.data(), pdf.size());
                }
                if (!written)
                    juce::NativeMessageBox::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
                        tr(language, {"Facet", "Facet"}),
                        tr(language, {"Could not write the tab file.", "无法写入 tab 文件。"}));
            });
    }

    juce::String labelModeText() const
    {
        return modeToggle.getToggleState() ? tr(language, {"LABELS: NOTE", "标记: 音名"})
                                          : tr(language, {"LABELS: FRET", "标记: 品位"});
    }

    void updatePlayingControlsTooltip()
    {
        playerControlsButton.setTooltip(activePage == playingControlsPage
            ? tr(language, {"Return to Player", "返回演奏页"})
            : tr(language, {"Open playing controls", "打开演奏控制"}));
    }

    void updateGuitarSelectorTooltip()
    {
        const bool legacy = guitarSelector.getToggleState();
        guitarSelector.setTitle(tr(language, {"Guitar model", "吉他音色切换"}));
        guitarSelector.setTooltip(legacy
            ? tr(language, {"Guitar 2: Cyan Telecaster (Legacy Sustain) — Click to switch to Guitar 1 (Natural / New Sustain).",
                            "吉他 2：青色白护板 Telecaster（旧版 Sustain）— 点击切换至吉他 1（原色 / 新版 Sustain）。"})
            : tr(language, {"Guitar 1: Natural Telecaster (New Sustain) — Click to switch to Guitar 2 (Cyan / Legacy Sustain).",
                            "吉他 1：原色 Telecaster（新版 Sustain）— 点击切换至吉他 2（青色白护板 / 旧版 Sustain）。"}));
    }

    juce::AffineTransform designTransform() const
    {
        const float sx = static_cast<float>(getWidth()) / 1200.f;
        const float sy = static_cast<float>(getHeight()) / 620.f;
        const float scale = std::min(sx, sy);
        return juce::AffineTransform::scale(scale)
            .translated((getWidth() - 1200.f * scale) * 0.5f,
                        (getHeight() - 620.f * scale) * 0.5f);
    }

    void fitKeyboard()
    {
        viewLow = 12;  // C-1
        viewHigh = 100; // E6
        layoutKeyboard();
    }

    void moveKeyboard(int delta)
    {
        delta = std::clamp(delta, -viewLow, 127 - viewHigh);
        viewLow += delta;
        viewHigh += delta;
        layoutKeyboard();
    }

    void layoutKeyboard()
    {
        keyboard.setAvailableRange(viewLow, viewHigh);
        keyboard.setLowestVisibleKey(viewLow);
        keyboard.setKeyWidth(1.f);
        float right = 0.f;
        for (int k = viewLow; k <= viewHigh; ++k)
            right = std::max(right, keyboard.getRectangleForKey(k).getRight());
        keyboard.setKeyWidth(static_cast<float>(keyboard.getWidth()) / std::max(1.f, right));
        keyboard.setLowestVisibleKey(viewLow);
        keyLeft.setEnabled(viewLow > 0);
        keyRight.setEnabled(viewHigh < 127);
        keyboard.repaint();
    }

    float readParam(const char* id, float fallback) const noexcept
    {
        if (auto* p = state.getRawParameterValue(id))
            return p->load(std::memory_order_relaxed);
        return fallback;
    }

    void timerCallback() override
    {
        animPhase += 1.0 / 60.0;
        snapshot = boardTelemetry.load();
        meterPeak = std::max(meterPeak * 0.86f, snapshot.outputPeak);

        const float pickupVal = readParam("pickup", 0.f);
        const float volVal = readParam("volume", 0.85f);
        const float toneVal = readParam("tone", 1.f);
        const float muteVal = readParam("mute", 0.f);
        const int handPos = static_cast<int>(std::lround(readParam("handPos", 0.f)));
        const int ccHand = static_cast<int>(std::lround(readParam("ccHandPos", 20.f)));
        const int activeCapo = readParam("capoOn", 0.f) >= 0.5f
            ? std::clamp(static_cast<int>(std::lround(readParam("capoFret", 2.f))), 1, 12)
            : 0;
        if (recordButton.getToggleState() != recorder.isArmed() && !recordButton.isMouseButtonDown())
            recordButton.setToggleState(recorder.isArmed(), juce::dontSendNotification);
        updateRecordingUi();

        const juce::String capoLabel = l10n::capoFret(language, activeCapo);
        if (capoButton.getButtonText() != capoLabel)
            capoButton.setButtonText(capoLabel);

        guitarStage.setHeadstockLeft(readParam("guitarOrientation", 0.f) < 0.5f);
        guitarStage.setSnapshot(snapshot, pickupVal, volVal, toneVal, muteVal, handPos, ccHand, activeCapo, animPhase);
        settingsPage.syncState(snapshot, pickupVal, muteVal);
        if (keyswitchMap)
        {
            const auto notes = keyswitchMap->snapshot();
            keyboard.setKeyswitches(notes);
            if (activePage == playingControlsPage) settingsPage.syncKeyswitchLabels(notes);
            if (activePage == 1) keyswitchSettings.refresh(notes);
        }
        if (activePage == 1) tuningCcPage.syncState(snapshot);

        const bool mpe = readParam("mpe", 0.f) >= 0.5f;
        const bool channelMode = !mpe && readParam("midiGuitar", 0.f) >= 0.5f;
        const bool strumming = !mpe && !channelMode && readParam("strum", 0.f) >= 0.5f;
        const int displayString = channelMode
            ? midiGuitarString(keyboard.getMidiChannel(), readParam("lowFirst", 0.f) >= 0.5f)
            : (mpe || strumming) ? -1 : snapshot.selectedString;
        int lo = 127, hi = 0;
        for (int s = 0; s < 6; ++s)
        {
            if (displayString >= 0 && displayString != s) continue;
            const int open = snapshot.openMidi[static_cast<size_t>(s)] > 0
                ? snapshot.openMidi[static_cast<size_t>(s)]
                : model.openMidi[static_cast<size_t>(s)];
            lo = std::min(lo, open + activeCapo);
            hi = std::max(hi, open + 24);
        }
        keyboard.setPerformanceState(snapshot.articulation, snapshot.baseLegatoMode, snapshot.heldLegatoKey,
                                    channelMode || mpe || strumming ? -2 : snapshot.selectedString, lo, hi, strumming);
        repaint();
    }

    void drawHeader(juce::Graphics& g) const
    {
        g.setColour(juce::Colour(Palette::cardBg));
        g.fillRect(0, 0, 1200, 48);
        g.setColour(juce::Colour(Palette::border));
        g.drawHorizontalLine(48, 0.f, 1200.f);

        g.setColour(juce::Colour(Palette::amber));
        g.fillRoundedRectangle(16.f, 12.f, 4.f, 24.f, 2.f);

        g.setColour(juce::Colour(Palette::inkPrimary));
        g.setFont(juce::Font(juce::FontOptions(uiFontFamily, 16.f, juce::Font::bold)));
        g.drawText(model.title, 28, 7, 300, 20, juce::Justification::centredLeft);

        g.setColour(juce::Colour(Palette::inkSecondary));
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 9.5f, juce::Font::plain)));
        g.drawText(tr(language, {"MODAL BRIDGE ENGINE", "琴桥模态引擎"}), 28, 27, 300, 14, juce::Justification::centredLeft);

        g.setColour(juce::Colour(Palette::inkMuted));
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 9.5f, juce::Font::bold)));
        g.drawText(tr(language, {"OUT", "输出"}), 1010, 10, 28, 28, juce::Justification::centredLeft);

        constexpr int segments = 18;
        const float startX = 1042.f;
        const float segW = 5.5f;
        const float gap = 2.2f;
        const float clamped = std::clamp(meterPeak, 0.f, 1.f);
        for (int i = 0; i < segments; ++i)
        {
            const float thresh = static_cast<float>(i + 1) / static_cast<float>(segments);
            const bool lit = clamped >= thresh * 0.92f;
            juce::Colour c = i >= 15 ? juce::Colour(Palette::roseBright)
                           : (i >= 11 ? juce::Colour(Palette::amberBright) : juce::Colour(Palette::emeraldBright));
            g.setColour(lit ? c : juce::Colour(0xffe2dcd1));
            g.fillRoundedRectangle(startX + i * (segW + gap), 17.f, segW, 14.f, 1.5f);
        }
    }

    // Minimalist active-only indicator strip on Player page (no full lists, no tab matrix, no control tips)
    void drawPlayerStatusStrip(juce::Graphics& g) const
    {
        juce::Rectangle<float> bar(14.f, 468.f, 1172.f, 36.f);
        g.setColour(juce::Colour(Palette::cardBg));
        g.fillRoundedRectangle(bar, 8.f);
        g.setColour(juce::Colour(Palette::border));
        g.drawRoundedRectangle(bar.reduced(0.5f), 8.f, 1.f);

        auto drawPill = [&](float x, const juce::String& prefix, const juce::String& value, uint32_t col) -> float
        {
            const juce::Font font(juce::FontOptions(monoFontFamily, 9.5f, juce::Font::bold));
            const float pw = juce::GlyphArrangement::getStringWidth(font, prefix) + 2.f;
            const float vw = juce::GlyphArrangement::getStringWidth(font, value) + 2.f;
            const float w = 8.f + pw + 8.f + vw + 8.f;
            juce::Rectangle<float> r(x, bar.getY() + 6.f, w, 24.f);
            g.setColour(juce::Colour(col).withAlpha(0.11f));
            g.fillRoundedRectangle(r, 5.f);
            g.setColour(juce::Colour(col).withAlpha(0.45f));
            g.drawRoundedRectangle(r, 5.f, 1.f);

            g.setColour(juce::Colour(Palette::inkSecondary));
            g.setFont(font);
            g.drawText(prefix, r.withWidth(pw).translated(8.f, 0.f).toNearestInt(), juce::Justification::centredLeft);

            g.setColour(juce::Colour(col));
            g.drawText(value, r.withX(r.getX() + pw + 16.f).withWidth(vw).toNearestInt(), juce::Justification::centredLeft);
            return x + w + 10.f;
        };

        float cursorX = 24.f;
        const float muteVal = readParam("mute", 0.f);
        juce::String artName = tr(language, l10n::sustain);
        uint32_t artCol = Palette::amber;
        if (snapshot.articulation == 2 || (snapshot.articulation == 0 && muteVal >= 0.5f))
        {
            artName = tr(language, l10n::palmMute);
            artCol = Palette::rose;
        }
        else if (snapshot.articulation == 3)
        {
            artName = tr(language, l10n::tapping);
            artCol = Palette::emerald;
        }
        cursorX = drawPill(cursorX, tr(language, l10n::articulation), artName, artCol);

        const bool strumming = readParam("strum", 0.f) >= .5f && readParam("mpe", 0.f) < .5f
            && readParam("midiGuitar", 0.f) < .5f;
        if (strumming)
            cursorX = drawPill(cursorX, tr(language, {"MODE", "模式"}), tr(language, {"Strum", "扫弦"}), Palette::emerald);
        else
        {
            juce::String legName = tr(language, l10n::hammerPull);
            uint32_t legCol = Palette::sky;
            if (snapshot.legatoMode == 0)
            {
                legName = tr(language, l10n::off);
                legCol = Palette::inkSecondary;
            }
            else if (snapshot.legatoMode >= 2 && snapshot.legatoMode < static_cast<int>(legatoKeys.size()))
            {
                legName = tr(language, l10n::legatoSlide) + " " + juce::String(juce::roundToInt(snapshot.slideMs)) + " ms";
            }
            cursorX = drawPill(cursorX, snapshot.heldLegatoKey < 0 ? tr(language, l10n::legato) : tr(language, {"LEGATO HOLD", "按住连奏"}), legName, legCol);
        }

        const int hp = static_cast<int>(std::lround(readParam("handPos", 0.f)));
        const int ccHp = static_cast<int>(std::lround(readParam("ccHandPos", 20.f)));
        const int effStart = hp == 0 ? snapshot.capoFret : std::max(hp, snapshot.capoFret);
        const juce::String posTxt = (hp == 0 && snapshot.capoFret == 0
                ? tr(language, l10n::openPosition)
                : tr(language, {"Fret ", "第 "}) + juce::String(effStart) + "-" + juce::String(std::min(24, effStart + 4))
                   + tr(language, {"", " 品"}))
            + (ccHp > 0 ? " | CC " + juce::String(ccHp) : "");
        cursorX = drawPill(cursorX, tr(language, {"POSITION", "把位"}), posTxt, Palette::sky);
        if (snapshot.capoFret > 0)
            cursorX = drawPill(cursorX, tr(language, {"CAPO", "变调夹"}), l10n::fret(language, snapshot.capoFret), Palette::amber);

        // Compact active notes readout on right
        juce::String activeNotes;
        for (int s = 0; s < 6; ++s)
        {
            const int f = snapshot.strings[static_cast<size_t>(s)].activeFret;
            if (f < 0) continue;
            if (activeNotes.isNotEmpty()) activeNotes += "  ";
            const int open = snapshot.openMidi[static_cast<size_t>(s)] > 0
                ? snapshot.openMidi[static_cast<size_t>(s)]
                : model.openMidi[static_cast<size_t>(s)];
            activeNotes += "S" + juce::String(6 - s) + ":" + juce::String(f)
                         + "(" + noteName(open + f) + ")";
        }
        if (activeNotes.isNotEmpty())
        {
            const int notesLeft = std::max(720, static_cast<int>(std::ceil(cursorX + 4.f)));
            const int notesWidth = std::max(0, 1172 - notesLeft);
            if (notesWidth > 40)
            {
                g.setColour(juce::Colour(Palette::amber));
                g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 10.f, juce::Font::bold)));
                g.drawText(activeNotes, notesLeft, 468, notesWidth, 36, juce::Justification::centredRight);
            }
        }
    }

    void drawStatusBar(juce::Graphics& g) const
    {
        const double sr = processor.getSampleRate();
        const juce::String srText = sr > 0.0 ? juce::String(sr / 1000.0, 1) + " kHz" : tr(language, {"Audio idle", "音频空闲"});
        g.setColour(juce::Colour(Palette::inkMuted));
        g.setFont(juce::Font(juce::FontOptions(monoFontFamily, 9.5f, juce::Font::plain)));
        g.drawText(model.title + tr(language, {"  |  24 Frets  |  ", "  |  24 品  |  "}) + srText,
                   16, 598, 1168, 16, juce::Justification::centredLeft);
    }

    Language language = Language::en;
    LightGuitarLook look;
    juce::TooltipWindow tooltips{this, 250};
    juce::AudioProcessorValueTreeState& state;
    juce::MidiKeyboardState& keyboardState;
    const AtomicFretboardState& boardTelemetry;
    GuitarModelInfo model;
    FacetKeyswitchMap* keyswitchMap;

    static constexpr int playingControlsPage = 2;
    juce::TextButton tabPlayer, tabSettings;
    juce::TextButton playerControlsButton, backToPlayer;
    juce::Component playerContent, settingsContent;
    juce::Viewport settingsViewport;
    juce::Label midiSetupTitle, displaySetupTitle, languageSetupTitle;
    juce::ComboBox orientationChoice, languageChoice;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> orientationAttachment, languageChoiceAttachment;
    juce::TextButton capoButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> capoAttachment;
    juce::TextButton modeToggle, guitarSelector, panicButton;
    juce::TextButton midiMode;
    juce::TextButton mpeMode;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> mpeAttachment;
    juce::TextButton keyLeft{"<"}, keyFit, keyRight{">"};

    FullGuitarStage guitarStage;
    SettingsSubpage settingsPage;
    KeyswitchSettings keyswitchSettings;
    TuningAndCcSubpage tuningCcPage;
    BrightGuitarKeyboard keyboard;

    std::function<void()> panicCallback;
    FacetRecorder& recorder;
    std::function<facet_tab::Context()> tabContext;
    juce::TextButton recordButton, exportTabButton;
    std::unique_ptr<juce::FileChooser> tabChooser;

    FretboardSnapshot snapshot{};
    float meterPeak = 0.f;
    double animPhase = 0.0;
    int viewLow = 23, viewHigh = 88;
    int activePage = 0;
    int hoveredKeyboardNote = -1;
    float hoveredKeyboardX = 0.f;
    std::unique_ptr<juce::ParameterAttachment> guitarAttachment;
    std::unique_ptr<juce::ParameterAttachment> languageAttachment;
};
} // namespace guitar_ui
