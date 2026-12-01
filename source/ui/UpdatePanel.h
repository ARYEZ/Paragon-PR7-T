#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "engine/Updates.h"

#include <atomic>
#include <functional>
#include <memory>
#include <optional>

// CHECK FOR UPDATES (0.13.0, the owner's ask for every PR7, as the studio PR7-S got in its 0.296.0-0.299.1).
//
// The work (asking GitHub, downloading, unpacking, the helper script) is PR7-S's engine/Updates.h, copied unchanged;
// this is PR7-T's side of it: its UpdateSource, the window over the editor that shows an answer, and installing a
// plug-in. A plug-in can't replace itself while the DAW has it loaded (Windows locks the file), so UPDATE unpacks the
// zip and starts the helper script, which waits for the DAW's process (the plug-in's own process id is the DAW's) to
// end, then copies the new Paragon PR7-T.vst3 over the loaded one. Nothing is restarted.
//
// The quiet check: when the editor opens, at most once a day (CHECK ONCE A DAY on SETTINGS turns it off). It only
// lights SETTINGS' key. After the next load, a version that went up shows "UPDATED TO x.y.z" once.
//
// Settings (the plug-in's settings file, Finish::settingsOptions): updateCheckAuto, updateLastCheck (ms),
// updateJustInstalled (the version the helper was started for), updatePid (the process that started it),
// updateLastVersion (the version last opened).
class UpdatePanel final : public juce::Component,
                          private juce::Timer
{
public:
    UpdatePanel();
    ~UpdatePanel() override;

    // Off in tests (TestMain): no settings file, no quiet check, nothing found "just installed".
    static inline bool active = true;

    static paragon::updates::UpdateSource pluginUpdateSource();
    // The .vst3 bundle (folder) holding a plug-in's module file (Windows: "<x>.vst3/Contents/x86_64-win/<x>.vst3",
    // Linux: "<x>.vst3/Contents/x86_64-linux/<x>.so"); none when the module isn't in one.
    static juce::File bundleOfModule (const juce::File& module);
    // A folder called `name` in `folder` or below it (the bundle in an unpacked zip), else none.
    static juce::File findFolderNamed (const juce::File& folder, const juce::String& name);
    static juce::String hostName();   // the DAW's name in capitals ("YOUR DAW" when JUCE doesn't know it)

    enum class State { checking, upToDate, failed, ready, downloading, downloaded, installsOnClose, notWritable,
                       installed, notInstalled };

    void check (bool quiet);            // CHECK FOR UPDATES; quiet: the daily check (only lights the key)
    bool checkIfDue();                  // on opening: true if the daily check started
    void showAnswer (const paragon::updates::Answer&, bool quiet);
    void showJustInstalled();           // on opening: "UPDATED TO" once, or why the update didn't install
    void installFrom (const juce::File& unpacked, const juce::String& version, const juce::File& module);   // UPDATE's last step
    void close();

    bool getAutoCheck();
    void setAutoCheck (bool);

    // SETTINGS' key, told when it changes.
    std::function<void()> onKeyChanged;
    bool isKeyLit() const noexcept { return keyLit; }
    juce::String getKeyText() const;
    bool isChecking() const noexcept { return checkJob != nullptr && ! checkJob->isFinished(); }

    // For tests (and the defaults otherwise).
    std::function<std::unique_ptr<juce::PropertiesFile>()> openSettings;   // none: nothing remembered
    std::function<bool (const paragon::updates::HelperPlan&, const juce::File& folder, juce::String& error)> startHelper;
    std::function<bool (const juce::File&)> canWriteTo;
    std::function<void (const juce::File&)> openFolder;
    paragon::updates::UpdateSource source;
    std::optional<paragon::updates::HelperPlan> lastPlan;   // the helper last started

    State getState() const noexcept { return state; }
    juce::String getTitle() const { return title; }
    juce::String getSubtitle() const { return subtitle; }
    juce::String getNotes() const { return notes.getText(); }
    juce::TextButton& getUpdateKey() noexcept { return updateKey; }
    juce::TextButton& getDownloadKey() noexcept { return downloadKey; }
    juce::TextButton& getLaterKey() noexcept { return laterKey; }
    juce::TextButton& getCheckAgainKey() noexcept { return checkAgainKey; }
    juce::TextButton& getCancelKey() noexcept { return cancelKey; }
    juce::TextButton& getOpenFolderKey() noexcept { return openFolderKey; }
    double getProgress() const noexcept { return progressShown; }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override {}   // (the dimmed editor behind can't be clicked)

private:
    struct Fetched
    {
        juce::File zip, unpacked;
        juce::String error;
    };

    void timerCallback() override;
    void show (State, const juce::String& title, const juce::String& subtitle);
    void setKeyLit (bool);
    void download (bool install);
    void downloadFinished (Fetched, bool install);
    juce::Rectangle<int> box() const;

    State state = State::upToDate;
    juce::String title, subtitle;
    bool keyLit = false;
    std::optional<paragon::updates::Answer> answer;
    juce::File folderToOpen;

    juce::TextEditor notes;
    double progressShown = 0.0;
    std::shared_ptr<std::atomic<double>> progress = std::make_shared<std::atomic<double>> (0.0);
    juce::ProgressBar progressBar { progressShown };
    juce::TextButton updateKey { "UPDATE" }, downloadKey { "DOWNLOAD ONLY" }, laterKey { "LATER" },
                     checkAgainKey { "CHECK AGAIN" }, cancelKey { "CANCEL" }, openFolderKey { "OPEN FOLDER" },
                     pageKey { "OPEN RELEASE PAGE" };

    // (declared last: destroyed first, so a thread never outlives what it hands its answer to)
    std::unique_ptr<paragon::updates::Job<paragon::updates::Answer>> checkJob;
    std::unique_ptr<paragon::updates::Job<Fetched>> downloadJob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdatePanel)
};
