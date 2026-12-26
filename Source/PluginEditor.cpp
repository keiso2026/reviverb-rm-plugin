#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Layout (window 1000 x 420), all numbers verified by arithmetic:
//   outer padding 20 -> content x 20..980 (960), y 20..400
//   header           y 20..68 (48): title + subtitle on the left;
//                    right cluster (from the right): LED 14 + power
//                    button 52 + gap 12 + B 36 + gap 6 + A 36 + gap 14
//                    + preset box 196 + gap 6 + preset label 46 = 418,
//                    leaving 960 - 418 = 542 for the title (needs ~274)
//   panel            x 20..980, y 82..394 (960 x 312), fill #19191b
//   panel content    x 38..962 (924), y 100..376 (276)
//     main area      x 38..850 (812); right strip x 866..962 (96),
//                    gap 16; 812 + 16 + 96 = 924
//     program buttons y 100..150 (50): 6 x 127 + 5 x 10 gap = 812
//     display        y 164..240 (76), x 38..850; 8 columns, edges at
//                    i * 812 / 8 (widths alternate 101/102, sum 812)
//     knob row       y 258..346: knobs 64 (y 258..322), gap 6,
//                    labels 18 (y 328..346); each knob is centred in
//                    its display column, so knob centres and display
//                    column centres are identical by construction.
//                    Horizontal clearance between neighbouring knobs:
//                    101 - 64 = 37 px minimum.
//     right strip    x 866..962 (96), everything centred on x 914.
//                    mix readout x 870..958 (88), y 142..162 (20);
//                    mix knob x 882..946, y 170..234 (its centre 202
//                    = display centre (164+240)/2), label y 240..258;
//                    output knob y 258..322 (same as the knob row),
//                    label y 328..346 (same as the knob labels);
//                    output readout y 350..370 (the band between the
//                    groups holds the mix label, so the output
//                    readout sits below its own label instead).
//                    Strip content y 142..370 inside y 100..376.
//                    Main display digits are capped at 36.8 px high
//                    (80% of the original 46 px cap); the mini
//                    readouts draw 12.4 px digits in a dimmer red.
//   version label    x 888..980, y 398..412 (below the panel, which
//                    ends at 394; window bottom margin 8)
constexpr int kWindowWidth  = 1000;
constexpr int kWindowHeight = 420;
const juce::Rectangle<int> kPanelBounds { 20, 82, 960, 312 };
const juce::Rectangle<int> kStripBounds { 866, 100, 96, 276 };
constexpr int kMainX = 38, kMainWidth = 812;
constexpr int kKnobSize = 64;

int columnStart (int i) { return kMainX + (i * kMainWidth) / 8; }
int columnEnd (int i)   { return kMainX + ((i + 1) * kMainWidth) / 8; }
} // namespace

RetroVerbRmAudioProcessorEditor::RetroVerbRmAudioProcessorEditor (RetroVerbRmAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&hardwareLookAndFeel);
    auto& apvts = audioProcessor.getValueTreeState();

    // --- Header: title, subtitle, preset, A/B, on/off ---
    titleLabel.setText ("REVIVERB", juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff2f2f2));
    titleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleLabel);

    titleRmLabel.setText ("RM", juce::dontSendNotification);
    titleRmLabel.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    titleRmLabel.setColour (juce::Label::textColourId, juce::Colour (0xffe53224));
    titleRmLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (titleRmLabel);

    subtitleLabel.setText ("DIGITAL REVERBERATION SYSTEM", juce::dontSendNotification);
    {
        auto font = juce::Font (juce::FontOptions (10.0f));
        font.setExtraKerningFactor (0.32f);
        subtitleLabel.setFont (font);
    }
    subtitleLabel.setColour (juce::Label::textColourId, juce::Colour (0xff6d7076));
    subtitleLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (subtitleLabel);

    presetLabel.setText ("preset", juce::dontSendNotification);
    presetLabel.setFont (juce::FontOptions (12.0f));
    presetLabel.setColour (juce::Label::textColourId, juce::Colour (0xff9a9da2));
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);

    // Factory preset names come from the preset parameter itself,
    // so the menu can never drift from the processor's list.
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (
            apvts.getParameter (RetroVerbRmAudioProcessor::presetParameterID)))
        factoryPresetNames = choice->choices;
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    // The preset trigger is a plain button (see PresetMenuButton
    // in the header): onClick -> openPresetMenu(), no latched
    // popup state anywhere, so the menu opens on every click and
    // re-selecting the shown preset re-applies it.
    presetBox.onClick = [this] { openPresetMenu(); };

    // A/B comparison (v1.1): two buttons, one per slot; switching
    // auto-keeps the outgoing side's edits (processor semantics).
    for (auto* button : { &abButtonA, &abButtonB })
    {
        button->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff26272b));
        addAndMakeVisible (*button);
    }
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    updateABButtons();

    // A -> B copy (v1.2): mirrors A into B without switching sides
    // or changing the current sound.
    abCopyButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff26272b));
    abCopyButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff9a9da2));
    abCopyButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff9a9da2));
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAtoB(); };
    addAndMakeVisible (abCopyButton);

    // On/off: a small button plus the red LED dot. The bypass
    // parameter stays the single source of truth (false = ON).
    powerButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff26272b));
    powerButton.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff9a9da2));
    powerButton.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff9a9da2));
    powerButton.onClick = [this] { setBypassFromPowerButton(); };
    addAndMakeVisible (powerButton);
    powerLed.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (powerLed);

    // --- Program push-buttons (replace the old Program ComboBox) ---
    static const char* programNames[6] = { "ambience", "room", "hall", "plate", "nonlin", "reverse" };
    for (int i = 0; i < 6; ++i)
    {
        auto& button = programButtons[(size_t) i];
        button.setButtonText (programNames[i]);
        button.setComponentID ("programButton");
        button.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffe8e8e8));
        button.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        button.setClickingTogglesState (false);
        button.onClick = [this, i] { setProgramIndex (i); };
        addAndMakeVisible (button);
    }
    updateProgramButtons();

    // --- 7-segment display ---
    // Main digits at 80% of the original size (user request): the
    // digit height cap drops from 46 px to 36.8 px. The panel and the
    // column alignment with the knobs are unchanged.
    display.setMaxDigitHeight (36.8f);
    // Unit labels at the bottom-right of each display column
    // (v1.2.1): decay s, pre-delay ms, lo decay ratio x,
    // hi decay freq kHz, diffusion %, lo cut Hz, hi cut kHz,
    // width %.
    {
        static const char* columnUnits[8] = { "s", "ms", "x", "kHz",
                                              "%", "Hz", "kHz", "%" };
        for (int i = 0; i < 8; ++i)
            display.setColumnUnit (i, columnUnits[i]);
    }
    addAndMakeVisible (display);

    // Mini readouts for mix / output in the right strip: the same
    // 7-segment component with one column, smaller digits and a
    // dimmer lit colour, so they stay subtle next to the main display.
    for (auto* readout : { &mixReadout, &outputReadout })
    {
        readout->setColumnCount (1);
        readout->setMaxDigitHeight (15.0f);
        readout->setLitColour (juce::Colour (0xffc23315));
        readout->setUnitStyle (9.0f, 4.0f, 2.0f);
        addAndMakeVisible (*readout);
    }
    mixReadout.setColumnUnit (0, "%");
    outputReadout.setColumnUnit (0, "dB");

    // --- Knobs (labels below only; values live in the display) ---
    setupRotarySlider (decaySlider.slider, decaySlider.label, "decay");
    setupRotarySlider (preDelaySlider.slider, preDelaySlider.label, "pre-delay");
    // v1.2.1: "filter lo / filter hi" renamed - they are not cut
    // filters (those are lo cut / hi cut below) but the low-band
    // decay-time ratio and the high-band decay frequency.
    setupRotarySlider (lowDecaySlider.slider, lowDecaySlider.label, "lo decay ratio");
    setupRotarySlider (highDecaySlider.slider, highDecaySlider.label, "hi decay freq");
    setupRotarySlider (diffusionSlider.slider, diffusionSlider.label, "diffusion");
    setupRotarySlider (lowCutSlider.slider, lowCutSlider.label, "lo cut");
    setupRotarySlider (highCutSlider.slider, highCutSlider.label, "hi cut");
    setupRotarySlider (widthSlider.slider, widthSlider.label, "width");
    setupRotarySlider (mixSlider.slider, mixSlider.label, "mix");
    setupRotarySlider (outputSlider.slider, outputSlider.label, "output");

    decayAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::decayParameterID, decaySlider.slider);
    preDelayAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::preDelayParameterID, preDelaySlider.slider);
    lowDecayAttachment  = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::lowDecayParameterID, lowDecaySlider.slider);
    highDecayAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::highDecayParameterID, highDecaySlider.slider);
    diffusionAttachment = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::diffusionParameterID, diffusionSlider.slider);
    lowCutAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::lowCutParameterID, lowCutSlider.slider);
    highCutAttachment   = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::highCutParameterID, highCutSlider.slider);
    widthAttachment     = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::widthParameterID, widthSlider.slider);
    mixAttachment       = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment    = std::make_unique<SliderAttachment> (apvts, RetroVerbRmAudioProcessor::outputParameterID, outputSlider.slider);

    // Highlight the display column above the knob being dragged.
    auto watchDrag = [this] (juce::Slider& slider, int column)
    {
        slider.onDragStart = [this, column] { display.setHighlightedColumn (column); };
        slider.onDragEnd   = [this] { display.setHighlightedColumn (-1); };
    };
    watchDrag (decaySlider.slider, 0);
    watchDrag (preDelaySlider.slider, 1);
    watchDrag (lowDecaySlider.slider, 2);
    watchDrag (highDecaySlider.slider, 3);
    watchDrag (diffusionSlider.slider, 4);
    watchDrag (lowCutSlider.slider, 5);
    watchDrag (highCutSlider.slider, 6);
    watchDrag (widthSlider.slider, 7);

    // Version from the project definition (CMake project VERSION via
    // ProjectInfo), never hard-coded separately.
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colour (0xff7a7d83));
    addAndMakeVisible (versionLabel);

    updateDisplayValues();
    setSize (kWindowWidth, kWindowHeight);
    startTimerHz (10);
}

RetroVerbRmAudioProcessorEditor::~RetroVerbRmAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void RetroVerbRmAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label,
                                                         const juce::String& name)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setFont (juce::FontOptions (12.0f));
    label.setColour (juce::Label::textColourId, juce::Colour (0xffe8e8e8));
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}

//==============================================================================
// Program / power / A/B / display state

void RetroVerbRmAudioProcessorEditor::setProgramIndex (int index)
{
    if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerbRmAudioProcessor::programParameterID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) index));
        param->endChangeGesture();
    }
    updateProgramButtons();
}

void RetroVerbRmAudioProcessorEditor::updateProgramButtons()
{
    const int index = juce::jlimit (0, 5, (int) std::lround (
        audioProcessor.getValueTreeState().getRawParameterValue (
            RetroVerbRmAudioProcessor::programParameterID)->load()));
    for (int i = 0; i < 6; ++i)
        programButtons[(size_t) i].setToggleState (i == index, juce::dontSendNotification);
}

void RetroVerbRmAudioProcessorEditor::setBypassFromPowerButton()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbRmAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (auto* param = audioProcessor.getValueTreeState().getParameter (RetroVerbRmAudioProcessor::bypassParameterID))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (effectOn ? 1.0f : 0.0f));
        param->endChangeGesture();
    }
}

void RetroVerbRmAudioProcessorEditor::updateABButtons()
{
    const int active = audioProcessor.getActiveABSlot();
    if (active == lastKnownABSlot)
        return;
    lastKnownABSlot = active;
    auto style = [] (juce::TextButton& button, bool isActive)
    {
        button.setColour (juce::TextButton::buttonColourId,
                          isActive ? juce::Colour (0xff571f16) : juce::Colour (0xff26272b));
        button.setColour (juce::TextButton::textColourOffId,
                          isActive ? juce::Colours::white : juce::Colour (0xff9a9da2));
        button.setColour (juce::TextButton::textColourOnId,
                          isActive ? juce::Colours::white : juce::Colour (0xff9a9da2));
    };
    style (abButtonA, active == 0);
    style (abButtonB, active == 1);
}

void RetroVerbRmAudioProcessorEditor::updateDisplayValues()
{
    auto& apvts = audioProcessor.getValueTreeState();
    auto raw = [&apvts] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const float decay = raw (RetroVerbRmAudioProcessor::decayParameterID);
    display.setColumnText (0, decay < 10.0f ? juce::String (decay, 2) : juce::String (decay, 1));
    display.setColumnText (1, juce::String ((int) std::lround (raw (RetroVerbRmAudioProcessor::preDelayParameterID))));
    display.setColumnText (2, juce::String (raw (RetroVerbRmAudioProcessor::lowDecayParameterID), 1));
    display.setColumnText (3, juce::String (raw (RetroVerbRmAudioProcessor::highDecayParameterID) / 1000.0f, 1));
    display.setColumnText (4, juce::String ((int) std::lround (raw (RetroVerbRmAudioProcessor::diffusionParameterID))));
    display.setColumnText (5, juce::String ((int) std::lround (raw (RetroVerbRmAudioProcessor::lowCutParameterID))));
    display.setColumnText (6, juce::String (raw (RetroVerbRmAudioProcessor::highCutParameterID) / 1000.0f, 1));
    display.setColumnText (7, juce::String ((int) std::lround (raw (RetroVerbRmAudioProcessor::widthParameterID))));
    // Right-strip mini readouts: Mix as an integer (same style as the
    // other percentages), Output in dB with one decimal.
    mixReadout.setColumnText (0, juce::String ((int) std::lround (raw (RetroVerbRmAudioProcessor::mixParameterID))));
    const float outDb = raw (RetroVerbRmAudioProcessor::outputParameterID);
    outputReadout.setColumnText (0, juce::String (std::abs (outDb) < 0.05f ? 0.0f : outDb, 1));
}

//==============================================================================
// Preset menu: factory presets + user presets + Save / Delete (v1.1)

void RetroVerbRmAudioProcessorEditor::openPresetMenu()
{
    // The editor's own preset menu, with the currently shown
    // item ticked. A PopupMenu reports every chosen id -
    // including the currently shown preset - and reports 0 when
    // dismissed, so re-selecting applies and cancelling changes
    // nothing. Reached from a plain button click with no
    // ComboBox menuActive latch in between (see the header), so
    // it runs on every click, indefinitely.
    juce::PopupMenu menu;
    const int currentId = currentPresetMenuId();
    for (int i = 0; i < factoryPresetNames.size(); ++i)
        menu.addItem (i + 1, factoryPresetNames[i], true, currentId == i + 1);
    if (! userPresetNames.isEmpty())
    {
        menu.addSeparator();
        menu.addSectionHeader ("User Presets");
        for (int i = 0; i < userPresetNames.size(); ++i)
            menu.addItem (firstUserPresetItemId + i, "User: " + userPresetNames[i],
                          true, currentId == firstUserPresetItemId + i);
    }
    menu.addSeparator();
    menu.addItem (saveUserPresetItemId, "Save as User Preset...");
    menu.addItem (deleteUserPresetItemId, "Delete User Preset...",
                  userPresetNames.size() > 0);
    ++presetMenuOpenCount;
    juce::Component::SafePointer<RetroVerbRmAudioProcessorEditor> safeThis (this);
    auto callback = [safeThis] (int result)
    {
        if (auto* self = safeThis.getComponent())
            self->handlePresetMenuResult (result);
    };
    if (presetMenuPresenter != nullptr)
        presetMenuPresenter (menu, callback);   // test hook only
    else
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBox), callback);
}

void RetroVerbRmAudioProcessorEditor::handlePresetMenuResult (int result)
{
    if (result == 0) return;   // dismissed: change nothing
    displayedPresetId = result;
    applyPresetMenuChoice (result);
    refreshPresetSelectionDisplay();
}

void RetroVerbRmAudioProcessorEditor::applyPresetMenuChoice (int id)
{
    if (id >= 1 && id <= factoryPresetNames.size())
    {
        loadedUserPresetName.clear();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (
                RetroVerbRmAudioProcessor::presetParameterID))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1)));
            param->endChangeGesture();
            // Matters when this preset was already current:
            // setting the parameter changed nothing, so the
            // processor's change poll would never re-apply it.
            // When the value DID change, the request is harmless -
            // the poll applies the preset exactly once either way.
            audioProcessor.requestPresetReapply (id - 1);
        }
        return;
    }
    if (id >= firstUserPresetItemId && id - firstUserPresetItemId < userPresetNames.size())
    {
        const auto name = userPresetNames[id - firstUserPresetItemId];
        if (audioProcessor.loadUserPreset (name))
            loadedUserPresetName = name;
        else
            rebuildPresetMenu(); // file vanished; refresh the list
        refreshPresetSelectionDisplay();
        return;
    }
    if (id == saveUserPresetItemId) { showSaveUserPresetDialog(); return; }
    if (id == deleteUserPresetItemId) { showDeleteUserPresetMenu(); return; }
}

int RetroVerbRmAudioProcessorEditor::currentPresetMenuId()
{
    if (loadedUserPresetName.isNotEmpty())
    {
        const int idx = userPresetNames.indexOf (loadedUserPresetName);
        if (idx >= 0) return firstUserPresetItemId + idx;
        loadedUserPresetName.clear();
    }
    const int fi = (int) audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbRmAudioProcessor::presetParameterID)->load();
    return juce::jlimit (0, factoryPresetNames.size() - 1, fi) + 1;
}

void RetroVerbRmAudioProcessorEditor::rebuildPresetMenu()
{
    // The menu items live only in openPresetMenu()'s PopupMenu
    // (the trigger button holds no item list), so rebuilding
    // just refreshes the names and the display.
    userPresetNames = audioProcessor.getUserPresetNames();
    refreshPresetSelectionDisplay();
}

void RetroVerbRmAudioProcessorEditor::refreshPresetSelectionDisplay()
{
    displayedPresetId = currentPresetMenuId();
    juce::String text;
    if (displayedPresetId >= firstUserPresetItemId
        && displayedPresetId < firstUserPresetItemId + userPresetNames.size())
        text = "User: " + userPresetNames[displayedPresetId - firstUserPresetItemId];
    else if (displayedPresetId >= 1 && displayedPresetId <= factoryPresetNames.size())
        text = factoryPresetNames[displayedPresetId - 1];
    presetBox.setDisplayedText (text);
}

void RetroVerbRmAudioProcessorEditor::showSaveUserPresetDialog()
{
    alertWindow = std::make_unique<juce::AlertWindow> (
        "Save User Preset", "Enter a name for the current settings:",
        juce::AlertWindow::NoIcon);
    alertWindow->addTextEditor ("name", "");
    alertWindow->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    alertWindow->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    auto* aw = alertWindow.get();
    aw->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, aw] (int result)
        {
            const auto name = aw->getTextEditorContents ("name").trim();
            alertWindow.reset();
            if (result == 1 && name.isNotEmpty())
            {
                if (audioProcessor.userPresetExists (name))
                    confirmOverwriteUserPreset (name);
                else if (audioProcessor.saveUserPreset (name))
                {
                    loadedUserPresetName = rvrm::sanitiseUserPresetName (name);
                    rebuildPresetMenu();
                }
                else
                    refreshPresetSelectionDisplay();
            }
            else
            {
                refreshPresetSelectionDisplay();
            }
        }), false);
}

void RetroVerbRmAudioProcessorEditor::confirmOverwriteUserPreset (const juce::String& name)
{
    alertWindow = std::make_unique<juce::AlertWindow> (
        "Overwrite User Preset",
        "A user preset named \"" + name + "\" already exists. Overwrite it?",
        juce::AlertWindow::QuestionIcon);
    alertWindow->addButton ("Overwrite", 1, juce::KeyPress (juce::KeyPress::returnKey));
    alertWindow->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    auto* aw = alertWindow.get();
    aw->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, name] (int result)
        {
            alertWindow.reset();
            if (result == 1 && audioProcessor.saveUserPreset (name))
            {
                loadedUserPresetName = rvrm::sanitiseUserPresetName (name);
                rebuildPresetMenu();
            }
            else
            {
                refreshPresetSelectionDisplay();
            }
        }), false);
}

void RetroVerbRmAudioProcessorEditor::showDeleteUserPresetMenu()
{
    const auto names = audioProcessor.getUserPresetNames();
    if (names.size() == 0)
    {
        refreshPresetSelectionDisplay();
        return;
    }
    juce::PopupMenu menu;
    for (int i = 0; i < names.size(); ++i)
        menu.addItem (firstUserPresetItemId + i, "User: " + names[i]);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetBox),
        [this, names] (int result)
        {
            if (result >= firstUserPresetItemId
                && result - firstUserPresetItemId < names.size())
                confirmDeleteUserPreset (names[result - firstUserPresetItemId]);
            else
                refreshPresetSelectionDisplay();
        });
}

void RetroVerbRmAudioProcessorEditor::confirmDeleteUserPreset (const juce::String& name)
{
    alertWindow = std::make_unique<juce::AlertWindow> (
        "Delete User Preset",
        "Delete the user preset \"" + name + "\"?",
        juce::AlertWindow::QuestionIcon);
    alertWindow->addButton ("Delete", 1);
    alertWindow->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    auto* aw = alertWindow.get();
    aw->enterModalState (true, juce::ModalCallbackFunction::create (
        [this, name] (int result)
        {
            alertWindow.reset();
            if (result == 1)
            {
                audioProcessor.deleteUserPreset (name);
                if (loadedUserPresetName == name)
                    loadedUserPresetName.clear();
                rebuildPresetMenu();
            }
            else
            {
                refreshPresetSelectionDisplay();
            }
        }), false);
}

void RetroVerbRmAudioProcessorEditor::timerCallback()
{
    const bool effectOn = audioProcessor.getValueTreeState()
        .getRawParameterValue (RetroVerbRmAudioProcessor::bypassParameterID)->load() < 0.5f;
    powerLed.setLit (effectOn);
    if (loadedUserPresetName.isEmpty())
        refreshPresetSelectionDisplay();
    updateABButtons();
    updateProgramButtons();
    updateDisplayValues();
}

void RetroVerbRmAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff101011));
    g.setColour (juce::Colour (0xff19191b));
    g.fillRoundedRectangle (kPanelBounds.toFloat(), 8.0f);
    g.setColour (juce::Colour (0xff131315));
    g.fillRoundedRectangle (kStripBounds.toFloat(), 6.0f);
}

void RetroVerbRmAudioProcessorEditor::resized()
{
    // Header (y 20..68).
    titleLabel.setBounds (20, 18, 150, 36);
    titleRmLabel.setBounds (170, 18, 64, 36);
    subtitleLabel.setBounds (21, 54, 320, 14);
    presetLabel.setBounds (556, 30, 46, 28);
    presetBox.setBounds (608, 30, 170, 28);
    abButtonA.setBounds (786, 30, 34, 28);
    abCopyButton.setBounds (824, 30, 28, 28);
    abButtonB.setBounds (854, 30, 34, 28);
    powerButton.setBounds (908, 30, 52, 28);
    powerLed.setBounds (966, 37, 14, 14);

    // Program buttons (y 100..150): 6 x 127 + 5 x 10 = 812.
    for (int i = 0; i < 6; ++i)
        programButtons[(size_t) i].setBounds (kMainX + i * (127 + 10), 100, 127, 50);

    // Display (y 164..240).
    display.setBounds (kMainX, 164, kMainWidth, 76);

    // Knob row (y 258..346): knob centred in its display column,
    // label directly below the knob.
    auto placeKnob = [] (SliderWithLabel& item, int columnIndex)
    {
        const int colW = columnEnd (columnIndex) - columnStart (columnIndex);
        const int knobX = columnStart (columnIndex) + (colW - kKnobSize) / 2;
        item.slider.setBounds (knobX, 258, kKnobSize, kKnobSize);
        item.label.setBounds (columnStart (columnIndex), 328, colW, 18);
    };
    placeKnob (decaySlider, 0);
    placeKnob (preDelaySlider, 1);
    placeKnob (lowDecaySlider, 2);
    placeKnob (highDecaySlider, 3);
    placeKnob (diffusionSlider, 4);
    placeKnob (lowCutSlider, 5);
    placeKnob (highCutSlider, 6);
    placeKnob (widthSlider, 7);

    // Right strip: both knobs keep their alignment (mix knob centred
    // on the display height, output knob on the knob row) and each
    // group gets a mini 7-segment readout (88 wide, centred on x 914
    // like the knobs) in the free band next to it: above the mix
    // knob, and below the output label - the band between the two
    // groups is occupied by the mix label, so no readout fits there.
    mixReadout.setBounds (870, 142, 88, 20);
    mixSlider.slider.setBounds (882, 170, kKnobSize, kKnobSize);
    mixSlider.label.setBounds (866, 240, 96, 18);
    outputSlider.slider.setBounds (882, 258, kKnobSize, kKnobSize);
    outputSlider.label.setBounds (866, 328, 96, 18);
    outputReadout.setBounds (870, 350, 88, 20);

    versionLabel.setBounds (getWidth() - 112, getHeight() - 22, 92, 14);
}
