#include "UpdatePanel.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include "ui/DockPanels.h"
#include "ui/Finish.h"
#include "ui/ParagonLookAndFeel.h"

using namespace paragon::updates;

namespace
{
    constexpr auto bundleName = "Paragon PR7-T.vst3";
    constexpr juce::int64 day = 24 * 60 * 60 * 1000;
    // The helper waits this long for the DAW to close (PR7-S's 60 s is for a program that has just quit; a DAW can
    // stay open all evening). After it, it gives up and the next load says the update didn't install.
    constexpr int helperWaitSeconds = 24 * 60 * 60;

    void styleKey (juce::TextButton& button, bool primary)
    {
        button.setColour (juce::TextButton::buttonColourId, primary ? ParagonColours::accentDim.withAlpha (0.6f) : juce::Colour (0xff151217));
        button.setColour (juce::TextButton::textColourOffId, primary ? ParagonColours::accent : ParagonColours::text);
    }
}

//==============================================================================
UpdateSource UpdatePanel::pluginUpdateSource()
{
    UpdateSource s;
    s.repository = "ARYEZ/Paragon-PR7-T";
    s.product = "Paragon PR7-T";
    s.currentVersion = JucePlugin_VersionString;
    // As the release workflow names them: ParagonPR7-T-v0.13.0-Windows-VST3.zip, ...-Linux-VST3.zip (no Mac build).
    s.windowsAsset = "-Windows-VST3.zip";
    s.linuxAsset = "-Linux-VST3.zip";
    s.macAsset = {};
    s.downloadFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                           .getChildFile ("Paragon").getChildFile ("Paragon PR7-T").getChildFile ("Updates");
    return s;
}

juce::File UpdatePanel::bundleOfModule (const juce::File& module)
{
    // Up from the module's own folder (on Windows the module itself ends in .vst3 too: it isn't the bundle).
    for (auto f = module.getParentDirectory(); f != f.getParentDirectory(); f = f.getParentDirectory())
        if (f.hasFileExtension ("vst3"))
            return f;
    return {};
}

juce::File UpdatePanel::findFolderNamed (const juce::File& folder, const juce::String& name)
{
    if (folder.getChildFile (name).isDirectory())
        return folder.getChildFile (name);
    for (const auto& entry : juce::RangedDirectoryIterator (folder, true, "*", juce::File::findDirectories))
        if (entry.getFile().getFileName() == name)
            return entry.getFile();
    return {};
}

juce::String UpdatePanel::hostName()
{
    const auto name = juce::String (juce::PluginHostType().getHostDescription());
    return name.isEmpty() || name.equalsIgnoreCase ("Unknown") ? juce::String ("YOUR DAW") : name.toUpperCase();
}

//==============================================================================
UpdatePanel::UpdatePanel()
    : source (pluginUpdateSource())
{
    if (active)
        openSettings = [] { return std::make_unique<juce::PropertiesFile> (Finish::settingsOptions()); };
    startHelper = [] (const HelperPlan& plan, const juce::File& folder, juce::String& error)
    {
        return paragon::updates::startHelper (plan, folder, error);
    };
    canWriteTo = [] (const juce::File& f) { return paragon::updates::canWriteTo (f); };
    openFolder = [] (const juce::File& f) { f.startAsProcess(); };

    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setCaretVisible (false);
    notes.setScrollbarsShown (true);
    notes.setFont (juce::FontOptions (14.0f));
    notes.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff09070a));
    notes.setColour (juce::TextEditor::outlineColourId, ParagonColours::panelEdge);
    notes.setColour (juce::TextEditor::focusedOutlineColourId, ParagonColours::panelEdge);
    notes.setColour (juce::TextEditor::textColourId, ParagonColours::text);
    addChildComponent (notes);

    progressBar.setColour (juce::ProgressBar::foregroundColourId, ParagonColours::accent);
    progressBar.setColour (juce::ProgressBar::backgroundColourId, juce::Colour (0xff151217));
    addChildComponent (progressBar);

    for (auto* key : { &updateKey, &downloadKey, &laterKey, &checkAgainKey, &cancelKey, &openFolderKey, &pageKey })
    {
        styleKey (*key, key == &updateKey);
        addChildComponent (*key);
    }
    updateKey.setTooltip ("Download it, then copy it over this PR7-T when you close your DAW (nothing restarts)");
    downloadKey.setTooltip ("Download and unpack it, to install by hand");
    laterKey.setTooltip ("Not now: SETTINGS' key stays lit");
    updateKey.onClick = [this] { download (true); };
    downloadKey.onClick = [this] { download (false); };
    laterKey.onClick = [this] { close(); };
    checkAgainKey.onClick = [this] { check (false); };
    cancelKey.onClick = [this]
    {
        checkJob.reset();      // (cancels it and waits for its thread; a part-downloaded zip is deleted)
        downloadJob.reset();
        stopTimer();
        close();
    };
    openFolderKey.onClick = [this] { if (folderToOpen != juce::File()) openFolder (folderToOpen); };
    pageKey.onClick = [this]
    {
        if (answer.has_value() && ! answer->since.empty())
            juce::URL (answer->since.front().page).launchInDefaultBrowser();
    };
    setVisible (false);
}

UpdatePanel::~UpdatePanel()
{
    stopTimer();
    checkJob.reset();
    downloadJob.reset();
}

//==============================================================================
bool UpdatePanel::getAutoCheck()
{
    if (auto settings = openSettings ? openSettings() : nullptr)
        return settings->getBoolValue ("updateCheckAuto", true);
    return true;
}

void UpdatePanel::setAutoCheck (bool on)
{
    if (auto settings = openSettings ? openSettings() : nullptr)
    {
        settings->setValue ("updateCheckAuto", on);
        settings->saveIfNeeded();
    }
}

juce::String UpdatePanel::getKeyText() const
{
    if (isChecking())
        return "CHECKING...";
    if (state == State::installsOnClose)
        return "INSTALLS ON CLOSE";
    return keyLit ? "UPDATE READY" : "CHECK FOR UPDATES";
}

void UpdatePanel::setKeyLit (bool lit)
{
    keyLit = lit;
    if (onKeyChanged)
        onKeyChanged();
}

void UpdatePanel::check (bool quiet)
{
    if (downloadJob != nullptr && ! downloadJob->isFinished())
        return;
    if (! quiet)
        show (State::checking, "CHECKING FOR UPDATES", "ASKING GITHUB FOR PARAGON PR7-T'S RELEASES...");
    const auto src = source;
    checkJob = std::make_unique<Job<Answer>> ([src] (const std::atomic<bool>& cancelled) { return checkReleases (src, &cancelled); },
                                              [this, quiet] (Answer a) { showAnswer (a, quiet); });
    if (onKeyChanged)
        onKeyChanged();
}

bool UpdatePanel::checkIfDue()
{
    auto settings = openSettings ? openSettings() : nullptr;
    if (settings == nullptr || ! settings->getBoolValue ("updateCheckAuto", true))
        return false;
    const auto now = juce::Time::currentTimeMillis();
    const auto last = settings->getValue ("updateLastCheck", "0").getLargeIntValue();
    if (now - last < day && now >= last)
        return false;
    settings->setValue ("updateLastCheck", juce::String (now));
    settings->saveIfNeeded();
    check (true);
    return true;
}

void UpdatePanel::showAnswer (const Answer& a, bool quiet)
{
    if (a.reached)
        answer = a;
    if (state != State::installsOnClose)   // (an update waiting for the DAW to close keeps saying so)
        setKeyLit (a.reached && a.newer);
    else if (onKeyChanged)
        onKeyChanged();
    if (quiet)
        return;   // the daily check only lights the key

    if (! a.reached)
    {
        show (State::failed, "COULDN'T CHECK FOR UPDATES", a.error.toUpperCase() + ".");
        return;
    }
    if (! a.newer)
    {
        notes.clear();
        show (State::upToDate, "UP TO DATE: " + source.currentVersion,
              "THIS IS THE NEWEST PARAGON PR7-T (THE NEWEST RELEASE IS " + a.newest + ").");
        return;
    }
    notes.setText (a.notesText (source.notesEndAt), false);
    notes.moveCaretToTop (false);
    show (State::ready, a.newest + " IS READY",
          "YOU HAVE " + source.currentVersion + ". WHAT'S NEW" + (a.since.size() > 1 ? " IN EACH VERSION SINCE:" : ":")
              + (a.asset.has_value() ? juce::String() : "\n" + a.noAsset.toUpperCase()));
}

void UpdatePanel::download (bool install)
{
    if (! answer.has_value() || ! answer->asset.has_value())
        return;
    const auto asset = *answer->asset;
    const auto version = answer->newest;
    const auto src = source;
    progress->store (0.0);
    progressShown = 0.0;
    show (State::downloading, "DOWNLOADING " + version,
          juce::String (asset.size / 1000000) + " MB INTO " + src.downloadFolder.getFullPathName());
    auto shared = progress;
    downloadJob = std::make_unique<Job<Fetched>> ([asset, version, src, shared] (const std::atomic<bool>& cancelled)
    {
        Fetched f;
        f.zip = downloadAsset (asset, src.downloadFolder, src, f.error, &cancelled, [shared] (double p) { shared->store (p); });
        if (f.error.isEmpty())
        {
            f.unpacked = src.downloadFolder.getChildFile (version);
            if (! extractZip (f.zip, f.unpacked, f.error))
                f.unpacked = juce::File();
        }
        return f;
    }, [this, install] (Fetched f) { downloadFinished (std::move (f), install); });
    startTimerHz (10);
}

void UpdatePanel::timerCallback()
{
    progressShown = progress->load();   // (the bar reads it on its own timer)
}

void UpdatePanel::downloadFinished (Fetched f, bool install)
{
    stopTimer();
    if (f.error.isNotEmpty())
    {
        show (State::failed, "THE DOWNLOAD DIDN'T WORK", f.error.toUpperCase() + ". NOTHING WAS CHANGED.");
        return;
    }
    const auto version = answer.has_value() ? answer->newest : juce::String();
    if (! install)
    {
        folderToOpen = f.unpacked;
        show (State::downloaded, version + " IS DOWNLOADED",
              "UNPACKED IN " + f.unpacked.getFullPathName() + ".\nTO INSTALL IT: CLOSE " + hostName()
                  + ", THEN COPY THE " + juce::String (bundleName) + " FOLDER FROM THERE INTO YOUR VST3 FOLDER.");
        return;
    }
    installFrom (f.unpacked, version, juce::File::getSpecialLocation (juce::File::currentExecutableFile));
}

void UpdatePanel::installFrom (const juce::File& unpacked, const juce::String& version, const juce::File& module)
{
    const auto daw = hostName();
    const auto fresh = findFolderNamed (unpacked, bundleName);
    const auto loaded = bundleOfModule (module);
    folderToOpen = fresh.exists() ? fresh.getParentDirectory() : unpacked;
    if (! fresh.isDirectory() || ! loaded.isDirectory())
    {
        show (State::notWritable, version + " IS DOWNLOADED",
              (fresh.isDirectory() ? "COULDN'T FIND WHERE THIS PR7-T IS INSTALLED"
                                   : "THE ZIP HAS NO " + juce::String (bundleName).toUpperCase())
                  + ", SO IT CAN'T BE COPIED FOR YOU. CLOSE " + daw + ", THEN COPY " + juce::String (bundleName)
                  + " FROM THE FOLDER THAT JUST OPENED INTO YOUR VST3 FOLDER.");
        openFolder (folderToOpen);
        return;
    }
    const auto vst3Folder = loaded.getParentDirectory();
    if (! canWriteTo (vst3Folder) || ! canWriteTo (loaded))
    {
        show (State::notWritable, version + " IS DOWNLOADED",
              "PR7-T CAN'T WRITE TO " + vst3Folder.getFullPathName() + " (IT NEEDS ADMINISTRATOR RIGHTS THERE).\n"
              "CLOSE " + daw + ", THEN COPY " + juce::String (bundleName) + " FROM THE FOLDER THAT JUST OPENED INTO "
              + vst3Folder.getFullPathName() + " (WINDOWS WILL ASK FOR PERMISSION).");
        openFolder (folderToOpen);
        return;
    }

    HelperPlan plan;
    plan.copies.push_back ({ fresh, loaded });           // the bundle's contents over the loaded one's
    plan.waitForPid = currentProcessId();                 // ours is the DAW's: nothing is copied while it runs
    plan.waitSeconds = helperWaitSeconds;
    plan.log = source.downloadFolder.getChildFile ("update log.txt");
    juce::String error;
    if (! startHelper (plan, source.downloadFolder, error))
    {
        show (State::failed, "THE UPDATE COULDN'T START", error.toUpperCase() + ". " + version + " IS UNPACKED IN "
                                                              + unpacked.getFullPathName() + ": COPY IT BY HAND.");
        return;
    }
    lastPlan = plan;
    if (auto settings = openSettings ? openSettings() : nullptr)
    {
        settings->setValue ("updateJustInstalled", version);
        settings->setValue ("updatePid", plan.waitForPid.value_or (0));
        settings->saveIfNeeded();
    }
    setKeyLit (false);
    show (State::installsOnClose, "THE UPDATE INSTALLS WHEN YOU CLOSE " + daw,
          version + " IS READY. ONCE " + daw + " HAS CLOSED, IT IS COPIED OVER " + loaded.getFullPathName() + ".\n"
          + (thisPlatform() == Platform::windows ? juce::String ("A SMALL BLACK WINDOW WAITS FOR THAT: LEAVE IT OPEN. ") : juce::String())
          + "NOTHING RESTARTS: OPEN " + daw + " AGAIN AFTERWARDS. YOUR PRESETS ARE KEPT.");
}

void UpdatePanel::showJustInstalled()
{
    auto settings = openSettings ? openSettings() : nullptr;
    if (settings == nullptr)
        return;
    const auto current = source.currentVersion;
    const auto pending = settings->getValue ("updateJustInstalled");
    const auto pid = settings->getIntValue ("updatePid", 0);
    const auto lastSeen = settings->getValue ("updateLastVersion");
    settings->setValue ("updateLastVersion", current);
    if (pending.isNotEmpty())
    {
        if (pid == currentProcessId() && compareVersions (current, pending) < 0)
        {
            // (the same DAW still open, its window opened again: still waiting for it to close)
            state = State::installsOnClose;
            settings->saveIfNeeded();
            if (onKeyChanged)
                onKeyChanged();
            return;
        }
        settings->removeValue ("updateJustInstalled");
        settings->removeValue ("updatePid");
        settings->saveIfNeeded();
        if (compareVersions (current, pending) < 0)
        {
            folderToOpen = source.downloadFolder;
            show (State::notInstalled, "THE UPDATE DIDN'T INSTALL",
                  "THIS IS STILL " + current + ": " + pending + " WASN'T COPIED OVER IT. WHY IS IN UPDATE LOG.TXT, IN "
                      + source.downloadFolder.getFullPathName() + ".");
            return;
        }
        show (State::installed, "UPDATED TO " + current, "PARAGON PR7-T " + current + " IS INSTALLED. YOUR PRESETS ARE KEPT.");
        return;
    }
    settings->saveIfNeeded();
    if (lastSeen.isNotEmpty() && compareVersions (current, lastSeen) > 0)   // (installed by hand)
        show (State::installed, "UPDATED TO " + current, "PARAGON PR7-T " + current + " IS INSTALLED. YOUR PRESETS ARE KEPT.");
}

void UpdatePanel::close()
{
    setVisible (false);
    if (onKeyChanged)
        onKeyChanged();
}

//==============================================================================
void UpdatePanel::show (State s, const juce::String& newTitle, const juce::String& newSubtitle)
{
    state = s;
    title = newTitle;
    subtitle = newSubtitle;
    const auto has = [s] (std::initializer_list<State> states) { return std::find (states.begin(), states.end(), s) != states.end(); };
    const auto canFetch = s == State::ready && answer.has_value() && answer->asset.has_value();
    notes.setVisible (s == State::ready);
    progressBar.setVisible (s == State::downloading);
    updateKey.setVisible (canFetch);
    downloadKey.setVisible (canFetch);
    pageKey.setVisible (s == State::ready && ! canFetch);
    cancelKey.setVisible (has ({ State::checking, State::downloading }));
    checkAgainKey.setVisible (has ({ State::upToDate, State::failed }));
    openFolderKey.setVisible (has ({ State::downloaded, State::notWritable, State::notInstalled }));
    laterKey.setVisible (! has ({ State::checking, State::downloading }));
    laterKey.setButtonText (s == State::ready ? "LATER" : "CLOSE");
    setVisible (true);
    toFront (false);
    resized();
    repaint();
    if (onKeyChanged)
        onKeyChanged();
}

juce::Rectangle<int> UpdatePanel::box() const
{
    const auto tall = state == State::ready;
    return getLocalBounds().withSizeKeepingCentre (juce::jmin (760, getWidth() - 40), juce::jmin (tall ? 560 : 300, getHeight() - 40));
}

void UpdatePanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.6f));
    const auto area = box();
    DockStyle::drawPanel (g, area.toFloat());
    g.setColour (ParagonColours::accent.withAlpha (0.5f));
    g.drawRoundedRectangle (area.toFloat().reduced (0.5f), 8.0f, 1.0f);
    auto inner = area.reduced (28, 22);
    g.setColour (state == State::failed || state == State::notInstalled ? ParagonColours::meterRed : ParagonColours::accent);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText (title, inner.removeFromTop (30), juce::Justification::centredLeft, true);
    inner.removeFromTop (6);
    g.setColour (ParagonColours::text.withAlpha (0.85f));
    g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText (subtitle, inner.removeFromTop (state == State::ready ? 40 : 110), juce::Justification::topLeft, 6, 1.0f);
}

void UpdatePanel::resized()
{
    auto inner = box().reduced (28, 22);
    auto keys = inner.removeFromBottom (32);
    inner.removeFromBottom (14);
    inner.removeFromTop (36 + (state == State::ready ? 46 : 116));
    notes.setBounds (inner);
    progressBar.setBounds (inner.removeFromTop (24));
    // Keys from the left in the order they're offered; LATER / CLOSE / CANCEL on the right.
    for (auto* key : { &laterKey, &cancelKey })
        if (key->isVisible())
        {
            key->setBounds (keys.removeFromRight (120));
            keys.removeFromRight (10);
        }
    for (auto* key : { &updateKey, &downloadKey, &pageKey, &checkAgainKey, &openFolderKey })
        if (key->isVisible())
        {
            key->setBounds (keys.removeFromLeft (key == &pageKey ? 180 : 150));
            keys.removeFromLeft (10);
        }
}
