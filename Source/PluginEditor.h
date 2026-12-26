#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
// Hardware-style GUI helpers (v1.1 redesign, mockup v7 + advice 1-3).
// The editor uses a custom LookAndFeel for the silver knobs and the
// program push-buttons, and a custom component for the 7-segment LED
// display. No DSP code is involved.

// Small LED dot (used next to the on/off button).
class LedDot final : public juce::Component
{
public:
    void setLit (bool shouldBeLit)
    {
        if (lit != shouldBeLit) { lit = shouldBeLit; repaint(); }
    }
    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat().reduced (1.0f);
        if (lit)
        {
            g.setColour (juce::Colour (0xffff4b33).withAlpha (0.35f));
            g.fillEllipse (bounds.expanded (2.0f));
            g.setColour (juce::Colour (0xffff4b33));
        }
        else
        {
            g.setColour (juce::Colour (0xff43454a));
        }
        g.fillEllipse (bounds);
    }
private:
    bool lit = true;
};

//==============================================================================
// 7-segment LED readout: text columns, each drawn digit by digit
// from real segment patterns. Unlit segments stay faintly visible
// (advice 3). One column can be highlighted (brighter digits plus an
// underline) while its knob is being dragged (advice 2).
// The main display uses 8 columns; the mix / output mini readouts in
// the right strip reuse the same component with 1 column, a smaller
// digit cap and a dimmer lit colour.
class SevenSegmentDisplay final : public juce::Component
{
public:
    static constexpr int numColumns = 8; // storage capacity

    void setColumnText (int index, const juce::String& text)
    {
        if (index >= 0 && index < numColumns && texts[(size_t) index] != text)
        {
            texts[(size_t) index] = text;
            repaint();
        }
    }
    void setHighlightedColumn (int index)
    {
        if (highlighted != index) { highlighted = index; repaint(); }
    }
    void setColumnCount (int count)
    {
        activeColumns = juce::jlimit (1, numColumns, count);
        repaint();
    }
    void setMaxDigitHeight (float heightPx)
    {
        maxDigitHeight = heightPx;
        repaint();
    }
    void setLitColour (juce::Colour colour)
    {
        baseColour = colour;
        highlightColour = colour;
        repaint();
    }
    // Small unit label (s / ms / x / kHz / % / Hz / dB) drawn in
    // grey at the bottom-right corner of its column (v1.2.1, user
    // request: the bare numbers did not say what they measure).
    void setColumnUnit (int index, const juce::String& unit)
    {
        if (index >= 0 && index < numColumns && units[(size_t) index] != unit)
        {
            units[(size_t) index] = unit;
            repaint();
        }
    }
    void setUnitStyle (float fontSizePx, float insetXPx, float insetYPx)
    {
        unitFontSize = fontSizePx;
        unitInsetX = insetXPx;
        unitInsetY = insetYPx;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();
        const float radius = juce::jmin (7.0f, bounds.getHeight() * 0.3f);
        // Dark red-black inset panel.
        juce::ColourGradient grad (juce::Colour (0xff200505), bounds.getX(), bounds.getY(),
                                   juce::Colour (0xff150303), bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, radius);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (bounds.reduced (0.5f), radius, 1.0f);

        const float width = bounds.getWidth();
        for (int i = 0; i < activeColumns; ++i)
        {
            const float colX = width * (float) i / (float) activeColumns;
            const float colW = width / (float) activeColumns;
            drawColumn (g, juce::Rectangle<float> (colX, 0.0f, colW, bounds.getHeight()),
                        texts[(size_t) i], units[(size_t) i], i == highlighted);
        }
    }

private:
    // Segment bit order: A B C D E F G.
    static int segmentMask (char c)
    {
        switch (c)
        {
            case '0': return 0b1111110;
            case '1': return 0b0110000;
            case '2': return 0b1101101;
            case '3': return 0b1111001;
            case '4': return 0b0110011;
            case '5': return 0b1011011;
            case '6': return 0b1011111;
            case '7': return 0b1110000;
            case '8': return 0b1111111;
            case '9': return 0b1111011;
            case '-': return 0b0000001;
            default:  return 0;
        }
    }

    static void drawSegment (juce::Graphics& g, juce::Rectangle<float> rect, bool on,
                             juce::Colour litColour)
    {
        const float radius = rect.getHeight() * 0.5f;
        if (on)
        {
            g.setColour (litColour.withAlpha (0.30f));
            g.fillRoundedRectangle (rect.expanded (1.8f), radius + 1.8f);
            g.setColour (litColour);
            g.fillRoundedRectangle (rect, radius);
        }
        else
        {
            g.setColour (litColour.withAlpha (0.07f));
            g.fillRoundedRectangle (rect, radius);
        }
    }

    // Draws one digit (plus its decimal point) inside rect.
    static void drawDigit (juce::Graphics& g, juce::Rectangle<float> rect, char c, bool dot,
                           juce::Colour litColour)
    {
        const int mask = segmentMask (c);
        const float x = rect.getX(), y = rect.getY();
        const float w = rect.getWidth(), h = rect.getHeight();
        const float t = juce::jmin (w * 0.24f, h * 0.13f); // segment thickness
        const float midY = y + h * 0.5f;
        auto horiz = [&] (float segY) { return juce::Rectangle<float> (x + t * 0.65f, segY, w - t * 1.3f, t); };
        auto vertL = [&] (float segY) { return juce::Rectangle<float> (x, segY, t, h * 0.5f - t * 1.05f); };
        auto vertR = [&] (float segY) { return juce::Rectangle<float> (x + w - t, segY, t, h * 0.5f - t * 1.05f); };
        drawSegment (g, horiz (y),                 (mask & 0b1000000) != 0, litColour); // A
        drawSegment (g, vertR (y + t * 0.6f),       (mask & 0b0100000) != 0, litColour); // B
        drawSegment (g, vertR (midY + t * 0.55f),   (mask & 0b0010000) != 0, litColour); // C
        drawSegment (g, horiz (y + h - t),          (mask & 0b0001000) != 0, litColour); // D
        drawSegment (g, vertL (midY + t * 0.55f),   (mask & 0b0000100) != 0, litColour); // E
        drawSegment (g, vertL (y + t * 0.6f),       (mask & 0b0000010) != 0, litColour); // F
        drawSegment (g, horiz (midY - t * 0.5f),    (mask & 0b0000001) != 0, litColour); // G
        if (dot)
        {
            g.setColour (litColour);
            g.fillEllipse (x + w + t * 0.35f, y + h - t, t * 0.95f, t * 0.95f);
        }
    }

    void drawColumn (juce::Graphics& g, juce::Rectangle<float> column,
                     const juce::String& text, const juce::String& unit, bool isHighlighted)
    {
        const juce::Colour litColour = isHighlighted ? highlightColour : baseColour;
        // Split the text into glyphs; a '.' belongs to the previous digit.
        struct Glyph { char c; bool dot; };
        juce::Array<Glyph> glyphs;
        for (int i = 0; i < text.length(); ++i)
        {
            const char c = text[i];
            if (c == '.' && glyphs.size() > 0)
                glyphs.getReference (glyphs.size() - 1).dot = true;
            else
                glyphs.add ({ c, false });
        }
        if (! glyphs.isEmpty())
        {
        const float digitH = juce::jmin (column.getHeight() * 0.62f, maxDigitHeight);
        const float digitW = digitH * 0.56f;
        const float dotW = digitW * 0.38f;
        float totalW = 0.0f;
        for (const auto& glyph : glyphs)
            totalW += digitW + (glyph.dot ? dotW : 0.0f) + digitW * 0.18f;
        totalW -= digitW * 0.18f;
        // Scale down if a long value would overflow its column.
        const float scale = juce::jmin (1.0f, (column.getWidth() - 8.0f) / juce::jmax (1.0f, totalW));
        const float dw = digitW * scale, dh = digitH * scale;
        float cursorX = column.getCentreX() - totalW * scale * 0.5f;
        const float topY = column.getCentreY() - dh * 0.5f;
        for (const auto& glyph : glyphs)
        {
            drawDigit (g, juce::Rectangle<float> (cursorX, topY, dw, dh), glyph.c, glyph.dot, litColour);
            cursorX += dw + (glyph.dot ? dotW * scale : 0.0f) + dw * 0.18f;
        }
        if (isHighlighted)
        {
            const float underlineW = totalW * scale;
            g.setColour (litColour);
            g.fillRoundedRectangle (column.getCentreX() - underlineW * 0.5f,
                                    column.getBottom() - 9.0f, underlineW, 3.0f, 1.5f);
        }
        }

        // Unit label, bottom-right of the column, drawn last so it
        // stays readable over the drag underline.
        if (unit.isNotEmpty())
        {
            g.setColour (juce::Colour (0xff9a9da2));
            g.setFont (juce::FontOptions (unitFontSize));
            g.drawText (unit,
                        juce::Rectangle<float> (column.getX(),
                                                column.getBottom() - unitInsetY - unitFontSize,
                                                column.getWidth() - unitInsetX,
                                                unitFontSize),
                        juce::Justification::centredRight, false);
        }
    }

    std::array<juce::String, numColumns> texts;
    std::array<juce::String, numColumns> units;
    float unitFontSize = 11.0f;
    float unitInsetX = 7.0f;
    float unitInsetY = 5.0f;
    int highlighted = -1;
    int activeColumns = numColumns;
    float maxDigitHeight = 46.0f;
    juce::Colour baseColour { 0xffff421f };
    juce::Colour highlightColour { 0xffff7a54 };
};

//==============================================================================
// LookAndFeel: silver rotary knobs, and the program push-buttons
// (identified by componentID "programButton"): square black buttons
// with an LED bar near the top; the selected one lights its LED red
// and gets a one-shade-brighter background (advice 1). Everything else
// falls back to LookAndFeel_V4.
class HardwareLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 2.0f;
        const auto centre = bounds.getCentre();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Dark rim, then the silver body with a radial gradient.
        g.setColour (juce::Colour (0xff0a0a0b));
        g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);
        juce::ColourGradient silver (juce::Colour (0xfff2f3f5), centre.x - radius * 0.35f, centre.y - radius * 0.4f,
                                     juce::Colour (0xff6f7276), centre.x + radius * 0.45f, centre.y + radius * 0.55f, true);
        g.setGradientFill (silver);
        const float bodyR = radius - 1.5f;
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        // Subtle top highlight.
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.fillEllipse (centre.x - bodyR * 0.62f, centre.y - bodyR * 0.78f, bodyR * 1.24f, bodyR * 0.6f);

        // Dark pointer line.
        const auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
        const auto p1 = centre + dir * (bodyR * 0.22f);
        const auto p2 = centre + dir * (bodyR * 0.84f);
        g.setColour (juce::Colour (0xff17181a));
        g.drawLine (juce::Line<float> (p1, p2), 3.0f);
        g.fillEllipse (p2.x - 1.5f, p2.y - 1.5f, 3.0f, 3.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        if (button.getComponentID() != "programButton")
        {
            LookAndFeel_V4::drawButtonBackground (g, button, backgroundColour,
                                                  shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
            return;
        }
        auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool selected = button.getToggleState();
        juce::ColourGradient grad (selected ? juce::Colour (0xff3a3b40) : juce::Colour (0xff2a2b2f),
                                   bounds.getX(), bounds.getY(),
                                   selected ? juce::Colour (0xff232427) : juce::Colour (0xff17181a),
                                   bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bounds, 6.0f);
        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (bounds, 6.0f, 1.0f);

        // LED bar near the top, centred.
        auto led = juce::Rectangle<float> (bounds.getCentreX() - 13.0f, bounds.getY() + 8.0f, 26.0f, 5.0f);
        if (selected)
        {
            g.setColour (juce::Colour (0xffff4a30).withAlpha (0.35f));
            g.fillRoundedRectangle (led.expanded (2.0f), 3.5f);
            g.setColour (juce::Colour (0xffff4a30));
        }
        else
        {
            g.setColour (juce::Colour (0xff43454a));
        }
        g.fillRoundedRectangle (led, 2.5f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        if (button.getComponentID() != "programButton")
        {
            LookAndFeel_V4::drawButtonText (g, button, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
            return;
        }
        // Program names sit at the bottom of the square button.
        auto font = juce::Font (juce::FontOptions (14.0f, button.getToggleState() ? juce::Font::bold : juce::Font::plain));
        g.setFont (font);
        g.setColour (button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                                : juce::TextButton::textColourOffId));
        auto textArea = button.getLocalBounds();
        textArea.removeFromBottom (7);
        textArea = textArea.removeFromBottom (20);
        g.drawText (button.getButtonText(), textArea, juce::Justification::centred, false);
    }
};

//==============================================================================
// Preset menu trigger - a plain juce::Button, NOT a ComboBox
// (v1.2 fix, shared-template pattern). Why: re-selecting the
// currently shown preset must re-apply it, but a stock ComboBox
// never fires onChange for an unchanged id. The earlier
// showPopup() override workaround latched JUCE ComboBox's
// private menuActive flag, so the menu opened only once. This
// button carries NO popup state - every click fires onClick,
// the editor shows its own PopupMenu (which reports EVERY
// chosen id, including the current preset, and 0 on dismiss),
// and the processor half (requestPresetReapply()) makes the
// re-apply land. Keep the two halves together, and do not
// "simplify" this back into a ComboBox. Painted in the panel's
// own colours so it sits in the header like the old box did.
class PresetMenuButton final : public juce::Button
{
public:
    PresetMenuButton() : juce::Button ({}) {}
    void setDisplayedText (const juce::String& text) { displayedText = text; repaint(); }
    juce::String getDisplayedText() const { return displayedText; }
    void paintButton (juce::Graphics& g, bool highlighted, bool down) override
    {
        auto bounds = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff26272b));
        g.fillRoundedRectangle (bounds, 3.0f);
        g.setColour (juce::Colour (0xff3a3b3f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 3.0f, 1.0f);
        const float arrowW = 24.0f;
        g.setColour (highlighted || down ? juce::Colours::whitesmoke
                                         : juce::Colour (0xff9a9da2));
        juce::Path arrow;
        const float cx = bounds.getRight() - arrowW * 0.5f, cy = bounds.getCentreY();
        arrow.addTriangle (cx - 5.0f, cy - 3.0f, cx + 5.0f, cy - 3.0f, cx, cy + 4.0f);
        g.fillPath (arrow);
        g.setColour (juce::Colours::whitesmoke);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (displayedText, getLocalBounds().withWidth ((int) (bounds.getWidth() - arrowW - 4)).reduced (8, 0),
                    juce::Justification::centredLeft, true);
    }
private:
    juce::String displayedText;
};

//==============================================================================
class RetroVerbRmAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RetroVerbRmAudioProcessorEditor (RetroVerbRmAudioProcessor& processor);
    ~RetroVerbRmAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
    // Applies one preset-menu choice (factory / user / Save /
    // Delete item id, same ids as the menu carries). Called by
    // the editor's popup-result handler; public so the test
    // harness can drive the exact menu path headlessly.
    void applyPresetMenuChoice (int itemId);
    // The preset menu path: the trigger button's onClick calls
    // openPresetMenu() and nothing else (no latched state, so
    // it works on every click); the async result lands in
    // handlePresetMenuResult() (0 = dismissed, change nothing).
    // Public, with a presenter test hook, so the headless
    // tests can verify the menu opens repeatedly.
    void openPresetMenu();
    void handlePresetMenuResult (int result);
    int getPresetMenuOpenCount() const noexcept { return presetMenuOpenCount; }
    using PresetMenuPresenter = std::function<void (juce::PopupMenu, std::function<void (int)>)>;
    void setPresetMenuPresenter (PresetMenuPresenter presenter) { presetMenuPresenter = std::move (presenter); }
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name);

    // Preset menu (v1.1, reworked v1.2): the editor's own
    // PopupMenu holds the factory presets (IDs 1..N, names read
    // from the preset parameter), a separator, the user presets
    // (IDs 1000+, shown as "User: <name>"), another separator,
    // and the Save / Delete operations (IDs 9001 / 9002). The
    // trigger is a PresetMenuButton, NOT attached to the preset
    // parameter; selections are handled in code.
    void rebuildPresetMenu();
    int currentPresetMenuId();
    void refreshPresetSelectionDisplay();
    void showSaveUserPresetDialog();
    void confirmOverwriteUserPreset (const juce::String& name);
    void showDeleteUserPresetMenu();
    void confirmDeleteUserPreset (const juce::String& name);

    void updateABButtons();
    void updateProgramButtons();
    void updateDisplayValues();
    void setProgramIndex (int index);
    void setBypassFromPowerButton();

    static constexpr int saveUserPresetItemId   = 9001;
    static constexpr int deleteUserPresetItemId = 9002;
    static constexpr int firstUserPresetItemId  = 1000;

    RetroVerbRmAudioProcessor& audioProcessor;
    HardwareLookAndFeel hardwareLookAndFeel;

    juce::Label titleLabel, titleRmLabel, subtitleLabel, presetLabel, versionLabel;
    PresetMenuButton presetBox;
    int displayedPresetId = 0;
    int presetMenuOpenCount = 0;
    PresetMenuPresenter presetMenuPresenter;
    juce::TextButton abButtonA { "A" }, abButtonB { "B" };
    juce::TextButton abCopyButton { ">" }; // ASCII ">" (U+2192 arrow clipped to "..." in Studio One)
    juce::TextButton powerButton { "on/off" };
    LedDot powerLed;
    std::array<juce::TextButton, 6> programButtons;
    SevenSegmentDisplay display;
    SevenSegmentDisplay mixReadout, outputReadout; // right-strip mini readouts
    int lastKnownABSlot = -1;
    juce::StringArray userPresetNames;
    juce::StringArray factoryPresetNames; // read from the preset parameter
    juce::String loadedUserPresetName; // empty when a factory preset is shown
    std::unique_ptr<juce::AlertWindow> alertWindow;
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    // Display column order: decay, pre-delay, filter lo (Low Decay),
    // filter hi (High Decay), diffusion, lo cut, hi cut, width.
    SliderWithLabel decaySlider, preDelaySlider, lowDecaySlider, highDecaySlider,
                    diffusionSlider, lowCutSlider, highCutSlider, widthSlider, mixSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, preDelayAttachment, highDecayAttachment,
                                      lowDecayAttachment, diffusionAttachment, lowCutAttachment,
                                      highCutAttachment, widthAttachment, mixAttachment, outputAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerbRmAudioProcessorEditor)
};
