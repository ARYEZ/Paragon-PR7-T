#include "DockPanels.h"

#include "Parameters.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"
#include "ui/UpdatePanel.h"

namespace DockStyle
{
    void drawPanel (juce::Graphics& g, juce::Rectangle<float> area)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0e0b0f), 0.0f, area.getY(),
                                                 juce::Colour (0xff09070a), 0.0f, area.getBottom(), false));
        g.fillRoundedRectangle (area, 8.0f);
        g.setColour (ParagonColours::panelEdge);
        g.drawRoundedRectangle (area.reduced (0.5f), 8.0f, 1.0f);
    }

    void drawTitle (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title)
    {
        g.setColour (ParagonColours::text.withAlpha (0.9f));
        g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
        g.drawText (title, area, juce::Justification::centredLeft, false);
    }
}

namespace
{
    void styleButton (juce::TextButton& button, bool primary)
    {
        button.setColour (juce::TextButton::buttonColourId, primary ? ParagonColours::accentDim.withAlpha (0.6f) : juce::Colour (0xff151217));
        button.setColour (juce::TextButton::textColourOffId, primary ? ParagonColours::accent : ParagonColours::text);
    }
}

//==============================================================================
SettingsPage::SettingsPage (ParagonX1AudioProcessor& p)
    : processor (p),
      tuneAttachment (p.getParameters(), ParamIDs::tune, tune),
      exprVolume (p.getParameters(), ParamIDs::exprVolume, "CONTROLS VOLUME",
                  "On: on a preset that doesn't use EXPRESSION itself, the EXPR wheel (or your keyboard's expression pedal) "
                  "is a volume pedal, and at the bottom the synth is silent. Off: there it does nothing, so a pedal left down "
                  "never silences a preset. Presets that route EXPRESSION (the wah on SLINGBLADE's leads...) use it either way. "
                  "Not saved with presets.")
{
    addAndMakeVisible (exprVolume);
    tune.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    tune.setColour (juce::Slider::textBoxTextColourId, ParagonColours::accent);
    tune.setColour (juce::Slider::trackColourId, ParagonColours::accent);
    tune.setColour (juce::Slider::thumbColourId, ParagonColours::accent);
    tune.setDoubleClickReturnValue (true, 0.0);
    tune.setTooltip ("Tunes the whole synth up or down, in cents (hundredths of a semitone). "
                     "Not saved with presets: it suits your band, not the sound. Double-click for 0.");

    styleButton (openFolder, false);
    openFolder.onClick = [this]
    {
        processor.getRigLibrary().getFolder().createDirectory();
        processor.getRigLibrary().getFolder().startAsProcess();
    };

    obsidian.setTooltip ("OBSIDIAN: a pearl black unit, with black keys and knobs in neon pink-to-orange rings");
    aurora.setTooltip ("AURORA: a pearl white unit, with black keys and knobs in neon pink-to-orange rings");
    obsidian.onClick = [] { Finish::set (Finish::Type::obsidian); };
    aurora.onClick = [] { Finish::set (Finish::Type::aurora); };
    Finish::changes().addChangeListener (this);
    showFinish();

    for (auto* component : std::initializer_list<juce::Component*> { &tune, &openFolder, &obsidian, &aurora })
        addAndMakeVisible (component);
    processor.rigBroadcaster.addChangeListener (this);

    // MIDI LINKS.
    for (auto* button : { &saveDefault, &exportLinks, &importLinks, &clearLinks })
    {
        styleButton (*button, button == &saveDefault);
        addAndMakeVisible (*button);
    }
    saveDefault.setTooltip ("A new PR7-T (in any project) starts with these links");
    exportLinks.setTooltip ("Save these links to a file, to back them up or use on another computer");
    importLinks.setTooltip ("Load links from a file saved with EXPORT");
    clearLinks.setTooltip ("Forget every link (undo isn't kept for links: EXPORT first if you might want them back)");
    saveDefault.onClick = [this] { processor.saveMidiLinksAsDefault(); };
    clearLinks.onClick = [this] { processor.setMidiLinks ({}); rebuildLinks(); };
    exportLinks.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Export MIDI links", processor.getRigLibrary().getFolder().getChildFile ("MIDI Links.xml"), "*.xml");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& c) { if (c.getResult() != juce::File()) processor.exportMidiLinks (c.getResult().withFileExtension ("xml")); });
    };
    importLinks.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Import MIDI links", processor.getRigLibrary().getFolder(), "*.xml");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& c) { if (c.getResult().existsAsFile()) { processor.importMidiLinks (c.getResult()); rebuildLinks(); } });
    };
    linkView.setViewedComponent (&linkList, false);
    linkView.setScrollBarsShown (true, false);
    addAndMakeVisible (linkView);
    rebuildLinks();
    startTimerHz (4);

    // CHECK FOR UPDATES (0.13.0): does nothing until MainView attaches its UpdatePanel.
    styleButton (checkUpdates, false);
    checkUpdates.setTooltip ("Ask GitHub whether a newer Paragon PR7-T is out, and see what's new in it");
    checkDaily.setTooltip ("When PR7-T's window opens, at most once a day, ask GitHub quietly: a newer version only lights CHECK FOR UPDATES");
    checkDaily.setColour (juce::ToggleButton::textColourId, ParagonColours::text);
    checkDaily.setColour (juce::ToggleButton::tickColourId, ParagonColours::accent);
    checkDaily.setColour (juce::ToggleButton::tickDisabledColourId, ParagonColours::textDim);
    addAndMakeVisible (checkUpdates);
    addAndMakeVisible (checkDaily);
}

void SettingsPage::attachUpdates (UpdatePanel& panel)
{
    updates = &panel;
    checkUpdates.onClick = [this] { if (updates != nullptr) updates->check (false); };
    checkDaily.setToggleState (panel.getAutoCheck(), juce::dontSendNotification);
    checkDaily.onClick = [this] { if (updates != nullptr) updates->setAutoCheck (checkDaily.getToggleState()); };
    showUpdateKey();
}

void SettingsPage::showUpdateKey()
{
    if (updates == nullptr)
        return;
    checkUpdates.setButtonText (updates->getKeyText());
    styleButton (checkUpdates, updates->isKeyLit());   // a newer version found: lit like the primary keys
    checkUpdates.setEnabled (! updates->isChecking());
}

void SettingsPage::LinkRow::resized()
{
    auto area = getLocalBounds();
    remove->setBounds (area.removeFromRight (28).reduced (2));
    text.setBounds (area);
}

void SettingsPage::visibilityChanged()
{
    if (isVisible() && ! (processor.getMidiLinks() == shownLinks))
        rebuildLinks();
}

void SettingsPage::timerCallback()
{
    if (! (processor.getMidiLinks() == shownLinks))
        rebuildLinks();
}

void SettingsPage::rebuildLinks()
{
    shownLinks = processor.getMidiLinks();
    linkRows.clear();
    for (const auto& link : shownLinks.links)
    {
        auto row = std::make_unique<LinkRow>();
        const auto* parameter = processor.getParameters().getParameter (link.parameterId);
        row->text.setText ("CC " + juce::String (link.controller) + "   " + juce::String::fromUTF8 ("\xe2\x86\x92") + "   "
                           + (parameter != nullptr ? parameter->getName (60) : link.parameterId), juce::dontSendNotification);
        row->text.setColour (juce::Label::textColourId, ParagonColours::text);
        row->text.setFont (juce::FontOptions (13.0f));
        row->remove = std::make_unique<juce::TextButton> ("X");
        row->remove->setTooltip ("Remove this link");
        const auto id = link.parameterId;
        row->remove->onClick = [this, id]
        {
            auto links = processor.getMidiLinks();
            links.forget (id);
            processor.setMidiLinks (links);
            juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<SettingsPage> (this)] { if (safe != nullptr) safe->rebuildLinks(); });
        };
        row->addAndMakeVisible (row->text);
        row->addAndMakeVisible (*row->remove);
        linkList.addAndMakeVisible (*row);
        linkRows.push_back (std::move (row));
    }
    resized();
    repaint();
}

SettingsPage::~SettingsPage()
{
    stopTimer();
    processor.rigBroadcaster.removeChangeListener (this);
    Finish::changes().removeChangeListener (this);
}

void SettingsPage::showFinish()
{
    // The chosen finish is lit like the primary buttons.
    styleButton (obsidian, Finish::get() == Finish::Type::obsidian);
    styleButton (aurora, Finish::get() == Finish::Type::aurora);
    repaint();
}

void SettingsPage::paint (juce::Graphics& g)
{
    const auto section = [&g] (juce::Rectangle<int> area, const juce::String& title, const juce::String& body)
    {
        DockStyle::drawPanel (g, area.toFloat());
        auto inner = area.reduced (24, 18);
        g.setColour (ParagonColours::text);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText (title, inner.removeFromTop (24), juce::Justification::centredLeft, false);
        g.setColour (ParagonColours::textDim);
        g.setFont (juce::FontOptions (13.0f));
        g.drawFittedText (body, inner.removeFromTop (60), juce::Justification::topLeft, 4, 1.0f);
    };

    section (tuneArea, "TUNE", "Tunes the whole synth, in cents: 0 is concert pitch (A = 440 Hz). "
                               "It stays as it is when you change presets.");
    // 0.52.0: EXPR WHEEL, a heading and its text inside TUNE's panel.
    {
        auto inner = exprArea;
        g.setColour (ParagonColours::text);
        g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
        g.drawText ("EXPR WHEEL", inner.removeFromTop (24), juce::Justification::centredLeft, false);
        g.setColour (ParagonColours::textDim);
        g.setFont (juce::FontOptions (13.0f));
        g.drawFittedText ("On presets that don't use EXPRESSION, the EXPR wheel (or your expression pedal) is the volume: "
                          "left at the bottom, they're silent. Switch it off and there it does nothing. Presets that use "
                          "EXPRESSION (a wah, say) follow it either way. It stays as it is when you change presets.",
                          inner.removeFromTop (72), juce::Justification::topLeft, 4, 1.0f);
    }
    section (finishArea, "FINISH",
             "The unit's colour: OBSIDIAN (pearl black) or AURORA (pearl white), both with black keys and knobs in neon pink-to-orange rings. "
             "Saved on this computer, so every Paragon PR7-T you open uses it.");
    section (rigsArea, "PRESETS", "Your presets are files in this folder, so you can back them up or share them:\n"
                                  + processor.getRigLibrary().getFolder().getFullPathName());
    section (midiArea, "MIDI LINKS", shownLinks.isEmpty()
                 ? juce::String ("None yet. Right-click a knob and choose MIDI learn, then move a knob or fader on your controller; "
                                 "or drag the CC chip (right of the strip above the keyboard) onto a knob.")
                 : juce::String ("Your controller's knobs and faders, and the knobs they turn. Kept with the project; "
                                 "SAVE AS DEFAULT for every new PR7-T."));
    section (aboutArea, "ABOUT",
             juce::String ("Paragon PR7-T v") + JucePlugin_VersionString
                 + ". The PR7 family's turntable instrument: decks to scratch, spin back and stop, as nu-metal's DJs played them, "
                   "with PR7-K's synthesizer and effects (our own design and code). "
                   "Free and open source under the GNU AGPLv3.\n"
                   "Built with JUCE (AGPLv3) and the Inter typeface (SIL OFL). "
                   "The piano presets play the Salamander Grand Piano by Alexander Holm (CC-BY 3.0), "
                   "FreePats edition, downloaded from freepats.zenvoid.org. "
                   "The orchestral presets play the Sonatina Symphonic Orchestra by Mattias Westlund and Peter Eastman "
                   "(Creative Commons Sampling Plus 1.0), downloaded from github.com/peastman/sso.");
}

void SettingsPage::resized()
{
    auto area = getLocalBounds();
    auto top = area.removeFromTop (area.getHeight() / 2 - 6);
    area.removeFromTop (12);
    const auto third = (top.getWidth() - 24) / 3;   // 0.74.1: TUNE, PRESETS, FINISH
    tuneArea = top.removeFromLeft (third);
    rigsArea = top.withTrimmedLeft (12).removeFromLeft (third);
    finishArea = top.withTrimmedLeft (24 + third);
    aboutArea = area.removeFromLeft (area.getWidth() / 2 - 6);
    area.removeFromLeft (12);
    midiArea = area;
    auto midi = midiArea.reduced (24, 18).withTrimmedTop (84);
    auto buttons = midi.removeFromBottom (30);
    for (auto* button : { &saveDefault, &exportLinks, &importLinks, &clearLinks })
    {
        button->setBounds (buttons.removeFromLeft (button == &saveDefault ? 150 : 100));
        buttons.removeFromLeft (8);
    }
    midi.removeFromBottom (8);
    linkView.setBounds (midi);
    linkView.setVisible (! linkRows.empty());   // (nothing to show: the text above says how to make one)
    linkList.setSize (juce::jmax (10, midi.getWidth() - linkView.getScrollBarThickness()), (int) linkRows.size() * 26);
    for (size_t i = 0; i < linkRows.size(); ++i)
        linkRows[i]->setBounds (0, (int) i * 26, linkList.getWidth(), 24);

    auto tuneControls = tuneArea.reduced (24, 18).withTrimmedTop (90);
    tune.setBounds (tuneControls.removeFromTop (32).withWidth (juce::jmin (420, tuneControls.getWidth())));
    // 0.52.0: EXPR WHEEL, under TUNE in the same panel.
    exprArea = tuneArea.reduced (24, 18).withTrimmedTop (150);
    exprVolume.setBounds (exprArea.withTrimmedTop (98).removeFromTop (ParamControl::knobHeight).withWidth (130));
    openFolder.setBounds (rigsArea.reduced (24, 18).withTrimmedTop (100).removeFromTop (32).withWidth (220));
    auto finishButtons = finishArea.reduced (24, 18).withTrimmedTop (100).removeFromTop (32);
    const auto buttonWidth = juce::jmin (150, (finishButtons.getWidth() - 12) / 2);
    obsidian.setBounds (finishButtons.removeFromLeft (buttonWidth));
    aurora.setBounds (finishButtons.withTrimmedLeft (12).removeFromLeft (buttonWidth));
    auto updateRow = aboutArea.reduced (24, 18).removeFromBottom (30);
    checkUpdates.setBounds (updateRow.removeFromLeft (190));
    checkDaily.setBounds (updateRow.withTrimmedLeft (16).removeFromLeft (190));
}
