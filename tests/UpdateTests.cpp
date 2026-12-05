// CHECK FOR UPDATES (0.13.0): PR7-S's engine/Updates.h (copied unchanged from PR7-S 0.299.1) without a network, as
// PR7-S's own tests check it, and PR7-T's side: its UpdateSource, the .vst3 bundle found from the module, the window's
// answers, its settings and installing with the helper. `[.updates-live]` really asks GitHub (hidden: run it by hand).
#include <catch2/catch_test_macros.hpp>

#include <thread>

#include "PluginProcessor.h"
#include "engine/Updates.h"
#include "ui/MainView.h"
#include "ui/UpdatePanel.h"

using namespace paragon::updates;

namespace
{
    // Shaped like GitHub's answer (fields we don't read left out): newest first as GitHub gives them, a draft and a
    // prerelease that mustn't count, one release with no Linux zip yet. The zips named as PR7-T's release workflow
    // names them.
    const char* releasesJson = R"([
      { "tag_name": "v0.20.0", "name": "Paragon PR7-T v0.20.0", "draft": true, "prerelease": false,
        "body": "a draft", "html_url": "https://example.com/draft", "assets": [] },
      { "tag_name": "v0.19.0-beta", "name": "beta", "draft": false, "prerelease": true,
        "body": "a prerelease", "html_url": "https://example.com/beta", "assets": [] },
      { "tag_name": "v0.15.0", "name": "Paragon PR7-T v0.15.0", "draft": false, "prerelease": false,
        "html_url": "https://github.com/ARYEZ/Paragon-PR7-T/releases/tag/v0.15.0",
        "body": "\n- **Bold news.** The `code` and [a link](https://example.com).\n\n* one\n* two\n\n\n## Installing\n\nDownload the zip for your computer below.",
        "assets": [
          { "name": "ParagonPR7-T-v0.15.0-Linux-VST3.zip", "size": 12345678,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-T/releases/download/v0.15.0/ParagonPR7-T-v0.15.0-Linux-VST3.zip" },
          { "name": "ParagonPR7-T-v0.15.0-Windows-VST3.zip", "size": 23456789,
            "browser_download_url": "https://github.com/ARYEZ/Paragon-PR7-T/releases/download/v0.15.0/ParagonPR7-T-v0.15.0-Windows-VST3.zip" } ] },
      { "tag_name": "v0.14.0", "name": "Paragon PR7-T v0.14.0", "draft": false, "prerelease": false,
        "body": "- **Seven** things.\n\n## Installing\nnot this", "html_url": "x",
        "assets": [ { "name": "ParagonPR7-T-v0.14.0-Windows-VST3.zip", "size": 10, "browser_download_url": "w" } ] },
      { "tag_name": "v0.13.0", "name": "Paragon PR7-T v0.13.0", "draft": false, "prerelease": false,
        "body": "ours", "html_url": "y", "assets": [] },
      { "tag_name": "v0.12.2", "name": "old", "draft": false, "prerelease": false, "body": "older", "html_url": "z", "assets": [] }
    ])";

    UpdateSource sourceAt (const juce::String& version)
    {
        auto s = UpdatePanel::pluginUpdateSource();
        s.currentVersion = version;
        return s;
    }

    std::vector<Release> fixtureReleases()
    {
        juce::String error;
        auto releases = parseReleases (releasesJson, error);
        REQUIRE (error.isEmpty());
        return releases;
    }

    // A panel remembering into a settings file of its own (never the real one).
    struct TestPanel
    {
        juce::TemporaryFile temp { ".settings" };
        UpdatePanel panel;
        TestPanel()
        {
            const auto file = temp.getFile();
            panel.openSettings = [file]
            {
                return std::make_unique<juce::PropertiesFile> (file, juce::PropertiesFile::Options());
            };
            panel.openFolder = [this] (const juce::File& f) { opened = f; };
            panel.setSize (1600, 900);
        }
        std::unique_ptr<juce::PropertiesFile> settings() { return panel.openSettings(); }
        juce::File opened;
    };
}

TEST_CASE ("0.13.0: PR7-T's update source: its repository, its version, its zips, its folder", "[updates]")
{
    const auto s = UpdatePanel::pluginUpdateSource();
    CHECK (s.repository == "ARYEZ/Paragon-PR7-T");
    CHECK (s.product == "Paragon PR7-T");
    CHECK (s.currentVersion == JucePlugin_VersionString);
    CHECK (s.releasesUrl() == "https://api.github.com/repos/ARYEZ/Paragon-PR7-T/releases?per_page=30");
    CHECK (s.assetEndingFor (Platform::windows) == "-Windows-VST3.zip");
    CHECK (s.assetEndingFor (Platform::linux) == "-Linux-VST3.zip");
    CHECK (s.assetEndingFor (Platform::mac).isEmpty());   // (no Mac build since PR7-K 0.71.0)
    CHECK (s.downloadFolder == juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                   .getChildFile ("Paragon/Paragon PR7-T/Updates"));
    CHECK (s.notesEndAt == "## Installing");   // (the install text every release's notes end with)
}

TEST_CASE ("0.13.0: versions compare number by number", "[updates]")
{
    CHECK (compareVersions ("0.12.2", "0.13.0") < 0);
    CHECK (compareVersions ("0.13.0", "1.0.0") < 0);
    CHECK (compareVersions ("0.9.10", "0.9.9") > 0);      // (not as text)
    CHECK (compareVersions ("v0.13.0", "0.13.0") == 0);
    CHECK (compareVersions ("1.2", "1.2.0") == 0);
    CHECK (compareVersions ("1.2.3-beta", "1.2.3") == 0);
    CHECK (versionOfTag ("v0.13.0") == "0.13.0");
    CHECK (versionNumbers ("garbage").empty());
}

TEST_CASE ("0.13.0: GitHub's releases read, drafts and prereleases left out", "[updates]")
{
    const auto releases = fixtureReleases();
    REQUIRE (releases.size() == 4);
    CHECK (releases[0].version == "0.15.0");
    CHECK (releases[3].version == "0.12.2");
    REQUIRE (releases[0].assets.size() == 2);
    CHECK (releases[0].assets[1].size == 23456789);
    CHECK (releases[0].assetEndingWith ("-Windows-VST3.zip")->name == "ParagonPR7-T-v0.15.0-Windows-VST3.zip");
    CHECK (releases[0].assetEndingWith ("-macOS.zip") == nullptr);

    juce::String limited;
    CHECK (parseReleases (R"({ "message": "API rate limit exceeded" })", limited).empty());
    CHECK (limited.contains ("rate limit"));
    juce::String bad;
    CHECK (parseReleases ("<html>", bad).empty());
    CHECK (bad.isNotEmpty());
}

TEST_CASE ("0.13.0: the answer: newer or not, the notes since ours, the zip for this computer", "[updates]")
{
    const auto releases = fixtureReleases();
    const auto ours = answerFrom (sourceAt ("0.13.0"), releases, Platform::windows);
    CHECK (ours.reached);
    CHECK (ours.newer);
    CHECK (ours.newest == "0.15.0");
    REQUIRE (ours.since.size() == 2);   // 0.15.0 and 0.14.0, not ours or older
    REQUIRE (ours.asset.has_value());
    CHECK (ours.asset->name == "ParagonPR7-T-v0.15.0-Windows-VST3.zip");
    CHECK (answerFrom (sourceAt ("0.13.0"), releases, Platform::linux).asset->name == "ParagonPR7-T-v0.15.0-Linux-VST3.zip");
    const auto mac = answerFrom (sourceAt ("0.13.0"), releases, Platform::mac);
    CHECK (! mac.asset.has_value());
    CHECK (mac.noAsset.contains ("macOS"));

    const auto notes = ours.notesText ("## Installing");
    CHECK (notes.startsWith ("0.15.0\n- Bold news. The code and a link."));
    CHECK (notes.contains ("- one\n- two"));
    CHECK (notes.contains ("0.14.0\n- Seven things."));
    CHECK (! notes.contains ("Download the zip"));
    CHECK (! notes.contains ("not this"));
    CHECK (! notes.contains ("**"));

    const auto upToDate = answerFrom (sourceAt ("0.15.0"), releases, Platform::windows);
    CHECK (! upToDate.newer);
    CHECK (upToDate.since.empty());
    CHECK (! upToDate.asset.has_value());
    CHECK (! answerFrom (sourceAt ("0.20.0"), releases, Platform::windows).newer);   // (ahead of the releases: a build here)
}

TEST_CASE ("0.13.0: the helper scripts quote every path and wait for the process", "[updates]")
{
   #if JUCE_WINDOWS
    HelperPlan plan;
    plan.copies.push_back ({ juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-T\\Updates\\0.15.0\\Paragon PR7-T.vst3"),
                             juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-T.vst3") });
    plan.waitForPid = 4321;
    plan.waitSeconds = 86400;
    plan.log = juce::File ("C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-T\\Updates\\update log.txt");
    const auto windows = helperScript (plan, Platform::windows);
    CHECK (windows.contains ("tasklist /FI \"PID eq 4321\""));
    CHECK (windows.contains ("robocopy \"C:\\Users\\Me\\Documents\\Paragon\\Paragon PR7-T\\Updates\\0.15.0\\Paragon PR7-T.vst3\" "
                             "\"C:\\Program Files\\Common Files\\VST3\\Paragon PR7-T.vst3\" /E"));
    CHECK (windows.contains ("GEQ 86400"));
    CHECK (! windows.contains ("start \"\""));   // (a plug-in: nothing restarted)
   #else
    HelperPlan linux;
    linux.copies.push_back ({ juce::File ("/home/me/Paragon/Paragon PR7-T/Updates/0.15.0/Paragon PR7-T.vst3"),
                              juce::File ("/home/me/it's here/.vst3/Paragon PR7-T.vst3") });
    linux.waitForPid = 4321;
    linux.log = juce::File ("/home/me/update log.txt");
    const auto sh = helperScript (linux, Platform::linux);
    CHECK (sh.startsWith ("#!/bin/sh"));
    CHECK (sh.contains ("while kill -0 4321"));
    CHECK (sh.contains ("cp -a '/home/me/Paragon/Paragon PR7-T/Updates/0.15.0/Paragon PR7-T.vst3'/. '/home/me/it'\\''s here/.vst3/Paragon PR7-T.vst3'/"));
    CHECK (sh.contains (">> '/home/me/update log.txt'"));
    CHECK (! sh.contains ("nohup"));   // (a plug-in: nothing restarted)
   #endif
    CHECK (helperScript ({}, Platform::linux).contains ("kill -0") == false);
    // (PR7-S 0.299.1) cmd /c takes away the outer pair of quotes, so a path with spaces needs two pairs.
    CHECK (helperCommandLine ("C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-T\\Updates\\update.cmd")
           == "/d /c \"\"C:\\Users\\me\\Documents\\Paragon\\Paragon PR7-T\\Updates\\update.cmd\"\"");
}

TEST_CASE ("0.13.0: the .vst3 bundle found from the plug-in's module, on Windows and Linux", "[updates]")
{
    // Paths only (they needn't exist): up from the module's folder to the first .vst3.
   #if JUCE_WINDOWS
    const juce::File win ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-T.vst3\\Contents\\x86_64-win\\Paragon PR7-T.vst3");
    CHECK (UpdatePanel::bundleOfModule (win) == juce::File ("C:\\Program Files\\Common Files\\VST3\\Paragon PR7-T.vst3"));
    CHECK (UpdatePanel::bundleOfModule (juce::File ("C:\\Program Files\\Ableton\\Live.exe")) == juce::File());
   #else
    const juce::File linux ("/home/me/.vst3/Paragon PR7-T.vst3/Contents/x86_64-linux/Paragon PR7-T.so");
    CHECK (UpdatePanel::bundleOfModule (linux) == juce::File ("/home/me/.vst3/Paragon PR7-T.vst3"));
    // On Windows the module itself ends in .vst3: the bundle is its folder's, not the module.
    const juce::File winShaped ("/vst3/Paragon PR7-T.vst3/Contents/x86_64-win/Paragon PR7-T.vst3");
    CHECK (UpdatePanel::bundleOfModule (winShaped) == juce::File ("/vst3/Paragon PR7-T.vst3"));
    CHECK (UpdatePanel::bundleOfModule (juce::File ("/usr/bin/reaper")) == juce::File());
   #endif
    // The tests' own program isn't in a bundle.
    CHECK (UpdatePanel::bundleOfModule (juce::File::getSpecialLocation (juce::File::currentExecutableFile)) == juce::File());
}

TEST_CASE ("0.13.0: a release zip unpacked and its bundle found; a broken zip says so", "[updates]")
{
    const juce::TemporaryFile temp;
    const auto folder = temp.getFile();
    REQUIRE (folder.createDirectory());
    CHECK (canWriteTo (folder));
    CHECK (! canWriteTo (folder.getChildFile ("missing")));

    // Shaped as the release workflow zips it: "Paragon PR7-T.vst3" at the top.
    const auto source = folder.getChildFile ("source");
    const auto inner = source.getChildFile ("Paragon PR7-T.vst3/Contents/x86_64-win/Paragon PR7-T.vst3");
    inner.getParentDirectory().createDirectory();
    inner.replaceWithText ("the new plug-in");
    juce::ZipFile::Builder builder;
    for (const auto& entry : juce::RangedDirectoryIterator (source, true, "*", juce::File::findFiles))
        builder.addFile (entry.getFile(), 6, entry.getFile().getRelativePathFrom (source).replaceCharacter ('\\', '/'));
    const auto zip = folder.getChildFile ("ParagonPR7-T-v0.15.0-Windows-VST3.zip");
    {
        juce::FileOutputStream out (zip);
        REQUIRE (builder.writeToStream (out, nullptr));
    }
    const auto into = folder.getChildFile ("0.15.0");
    juce::String error;
    REQUIRE (extractZip (zip, into, error));
    const auto bundle = UpdatePanel::findFolderNamed (into, "Paragon PR7-T.vst3");
    CHECK (bundle == into.getChildFile ("Paragon PR7-T.vst3"));
    CHECK (bundle.getChildFile ("Contents/x86_64-win/Paragon PR7-T.vst3").loadFileAsString() == "the new plug-in");
    CHECK (UpdatePanel::findFolderNamed (into, "nothing.vst3") == juce::File());

    const auto broken = folder.getChildFile ("broken.zip");
    broken.replaceWithText ("not a zip");
    juce::String brokenError;
    CHECK (! extractZip (broken, folder.getChildFile ("b"), brokenError));
    CHECK (brokenError.isNotEmpty());
}

TEST_CASE ("0.13.0: the window's answers: lit quietly, READY with the notes and three keys, up to date, failed", "[updates]")
{
    TestPanel t;
    auto& panel = t.panel;
    const auto releases = fixtureReleases();
    CHECK (panel.getKeyText() == "CHECK FOR UPDATES");
    CHECK (! panel.isVisible());

    // A quiet check finding nothing: nothing shown, nothing lit.
    panel.source = sourceAt ("0.15.0");
    panel.showAnswer (answerFrom (panel.source, releases), true);
    CHECK (! panel.isVisible());
    CHECK (! panel.isKeyLit());

    // A quiet check finding a newer one: the key lit, no window.
    panel.source = sourceAt ("0.13.0");
    panel.showAnswer (answerFrom (panel.source, releases), true);
    CHECK (! panel.isVisible());
    CHECK (panel.isKeyLit());
    CHECK (panel.getKeyText() == "UPDATE READY");

    // Asked: the notes and UPDATE / DOWNLOAD ONLY / LATER.
    panel.showAnswer (answerFrom (panel.source, releases), false);
    CHECK (panel.isVisible());
    CHECK (panel.getState() == UpdatePanel::State::ready);
    CHECK (panel.getTitle() == "0.15.0 IS READY");
    CHECK (panel.getSubtitle().startsWith ("YOU HAVE 0.13.0"));
    CHECK (panel.getNotes().contains ("Bold news."));
    CHECK (panel.getNotes().contains ("0.14.0"));
    CHECK (! panel.getNotes().contains ("Download the zip"));
    CHECK (panel.getUpdateKey().isVisible());
    CHECK (panel.getDownloadKey().isVisible());
    CHECK (panel.getLaterKey().isVisible());
    CHECK (panel.getLaterKey().getButtonText() == "LATER");
    // Every key inside the window, none overlapping.
    for (auto* a : { &panel.getUpdateKey(), &panel.getDownloadKey(), &panel.getLaterKey() })
    {
        CHECK (panel.getLocalBounds().contains (a->getBounds()));
        for (auto* b : { &panel.getUpdateKey(), &panel.getDownloadKey(), &panel.getLaterKey() })
            CHECK ((a == b || ! a->getBounds().intersects (b->getBounds())));
    }
    panel.getLaterKey().onClick();
    CHECK (! panel.isVisible());
    CHECK (panel.isKeyLit());   // (still ready)

    // Up to date, and failed.
    panel.source = sourceAt ("0.15.0");
    panel.showAnswer (answerFrom (panel.source, releases), false);
    CHECK (panel.getState() == UpdatePanel::State::upToDate);
    CHECK (panel.getTitle() == "UP TO DATE: 0.15.0");
    CHECK (! panel.getUpdateKey().isVisible());
    CHECK (panel.getCheckAgainKey().isVisible());
    CHECK (! panel.isKeyLit());
    Answer failed;
    failed.error = "Couldn't reach GitHub (no internet, or it's blocked)";
    panel.showAnswer (failed, false);
    CHECK (panel.getState() == UpdatePanel::State::failed);
    CHECK (panel.getSubtitle().contains ("COULDN'T REACH GITHUB"));
}

TEST_CASE ("0.13.0: CHECK ONCE A DAY: on by default, at most once a day, off when switched off", "[updates]")
{
    TestPanel t;
    CHECK (t.panel.getAutoCheck());
    // Checked an hour ago: not due (so no network here).
    t.settings()->setValue ("updateLastCheck", juce::String (juce::Time::currentTimeMillis() - 60 * 60 * 1000));
    CHECK (! t.panel.checkIfDue());
    t.panel.setAutoCheck (false);
    CHECK (! t.settings()->getBoolValue ("updateCheckAuto", true));
    t.settings()->setValue ("updateLastCheck", "0");
    CHECK (! t.panel.checkIfDue());   // (off: not even a day later)
    // The panel used in tests (UpdatePanel::active off) remembers nothing and never checks on its own.
    UpdatePanel quiet;
    CHECK (quiet.openSettings == nullptr);
    CHECK (! quiet.checkIfDue());
}

TEST_CASE ("0.13.0: after the next load: UPDATED TO once, still waiting in the same DAW, or why it didn't install", "[updates]")
{
    TestPanel t;
    auto& panel = t.panel;
    panel.source = sourceAt ("0.15.0");

    // The helper started for 0.15.0 in another process (the DAW since closed), and this is 0.15.0: UPDATED TO, once.
    {
        auto s = t.settings();
        s->setValue ("updateJustInstalled", "0.15.0");
        s->setValue ("updatePid", currentProcessId() + 1);
    }
    panel.showJustInstalled();
    CHECK (panel.isVisible());
    CHECK (panel.getState() == UpdatePanel::State::installed);
    CHECK (panel.getTitle() == "UPDATED TO 0.15.0");
    CHECK (t.settings()->getValue ("updateJustInstalled").isEmpty());
    panel.close();
    panel.showJustInstalled();
    CHECK (! panel.isVisible());   // (once)

    // The same DAW, the window opened again: still waiting for it to close, nothing shown.
    panel.source = sourceAt ("0.13.0");
    {
        auto s = t.settings();
        s->setValue ("updateJustInstalled", "0.15.0");
        s->setValue ("updatePid", currentProcessId());
    }
    panel.showJustInstalled();
    CHECK (! panel.isVisible());
    CHECK (panel.getKeyText() == "INSTALLS ON CLOSE");
    CHECK (t.settings()->getValue ("updateJustInstalled") == "0.15.0");

    // Another process and still 0.13.0: the copy didn't happen; the log's folder offered.
    t.settings()->setValue ("updatePid", currentProcessId() + 1);
    panel.showJustInstalled();
    CHECK (panel.getState() == UpdatePanel::State::notInstalled);
    CHECK (panel.getSubtitle().contains ("UPDATE LOG.TXT"));
    CHECK (panel.getOpenFolderKey().isVisible());
    panel.getOpenFolderKey().onClick();
    CHECK (t.opened == panel.source.downloadFolder);

    // Installed by hand: the version went up since the last load.
    panel.close();
    t.settings()->setValue ("updateLastVersion", "0.12.2");
    panel.showJustInstalled();
    CHECK (panel.getTitle() == "UPDATED TO 0.13.0");
    panel.close();
    panel.showJustInstalled();
    CHECK (! panel.isVisible());
}

TEST_CASE ("0.13.0: UPDATE's last step: the helper waits for the DAW and copies the bundle over the loaded one", "[updates]")
{
    TestPanel t;
    auto& panel = t.panel;
    const juce::TemporaryFile temp;
    const auto root = temp.getFile();
    panel.source = sourceAt ("0.13.0");
    panel.source.downloadFolder = root.getChildFile ("Updates");

    // The loaded PR7-T in a VST3 folder, and the new one unpacked.
    const auto loadedModule = root.getChildFile ("VST3/Paragon PR7-T.vst3/Contents/x86_64-linux/Paragon PR7-T.so");
    loadedModule.getParentDirectory().createDirectory();
    loadedModule.replaceWithText ("0.13.0");
    root.getChildFile ("VST3/Paragon PR7-T.vst3/Contents/moduleinfo.json").replaceWithText ("old");
    const auto unpacked = panel.source.downloadFolder.getChildFile ("0.15.0");
    const auto freshModule = unpacked.getChildFile ("Paragon PR7-T.vst3/Contents/x86_64-linux/Paragon PR7-T.so");
    freshModule.getParentDirectory().createDirectory();
    freshModule.replaceWithText ("0.15.0");

    std::optional<HelperPlan> started;
    panel.startHelper = [&started] (const HelperPlan& plan, const juce::File&, juce::String&) { started = plan; return true; };
    panel.installFrom (unpacked, "0.15.0", loadedModule);
    REQUIRE (started.has_value());
    REQUIRE (started->copies.size() == 1);
    CHECK (started->copies[0].from == unpacked.getChildFile ("Paragon PR7-T.vst3"));
    CHECK (started->copies[0].to == root.getChildFile ("VST3/Paragon PR7-T.vst3"));
    CHECK (started->waitForPid == currentProcessId());   // (the DAW's: the plug-in lives in it)
    CHECK (started->waitSeconds >= 60 * 60);             // (a DAW stays open a long time)
    CHECK (started->thenStart == juce::File());          // (nothing restarted)
    CHECK (started->log == panel.source.downloadFolder.getChildFile ("update log.txt"));
    CHECK (panel.getState() == UpdatePanel::State::installsOnClose);
    CHECK (panel.getTitle() == "THE UPDATE INSTALLS WHEN YOU CLOSE " + UpdatePanel::hostName());
    CHECK (t.settings()->getValue ("updateJustInstalled") == "0.15.0");
    CHECK (t.settings()->getIntValue ("updatePid") == currentProcessId());
    CHECK (panel.getKeyText() == "INSTALLS ON CLOSE");

   #if ! JUCE_WINDOWS
    // And that plan's script really does it (no process to wait for here: the DAW "closed").
    auto plan = *started;
    plan.waitForPid.reset();
    const auto script = root.getChildFile ("update.sh");
    script.replaceWithText (helperScript (plan, Platform::linux), false, false, "\n");
    juce::ChildProcess helper;
    REQUIRE (helper.start (juce::StringArray { "/bin/sh", script.getFullPathName() }));
    helper.waitForProcessToFinish (20000);
    CHECK (helper.getExitCode() == 0);
    CHECK (loadedModule.loadFileAsString() == "0.15.0");
    CHECK (root.getChildFile ("VST3/Paragon PR7-T.vst3/Contents/moduleinfo.json").loadFileAsString() == "old");   // (only replaced files change)
   #endif
}

TEST_CASE ("0.13.0: a VST3 folder PR7-T can't write to: says so and opens the unpacked folder", "[updates]")
{
    TestPanel t;
    auto& panel = t.panel;
    const juce::TemporaryFile temp;
    const auto root = temp.getFile();
    panel.source.downloadFolder = root.getChildFile ("Updates");
    const auto loadedModule = root.getChildFile ("Common Files/VST3/Paragon PR7-T.vst3/Contents/x86_64-win/Paragon PR7-T.vst3");
    loadedModule.getParentDirectory().createDirectory();
    const auto unpacked = root.getChildFile ("Updates/0.15.0");
    unpacked.getChildFile ("Paragon PR7-T.vst3/Contents").createDirectory();

    bool started = false;
    panel.startHelper = [&started] (const HelperPlan&, const juce::File&, juce::String&) { started = true; return true; };
    panel.canWriteTo = [] (const juce::File&) { return false; };   // (as Program Files without administrator rights)
    panel.installFrom (unpacked, "0.15.0", loadedModule);
    CHECK (! started);
    CHECK (panel.getState() == UpdatePanel::State::notWritable);
    CHECK (panel.getSubtitle().contains ("CAN'T WRITE TO " + root.getChildFile ("Common Files/VST3").getFullPathName()));
    CHECK (t.opened == unpacked);   // (opened for copying by hand)
    CHECK (panel.getOpenFolderKey().isVisible());
    CHECK (t.settings()->getValue ("updateJustInstalled").isEmpty());

    // Not in a bundle at all (the tests' own program): says so too, never copies.
    panel.canWriteTo = [] (const juce::File&) { return true; };
    panel.installFrom (unpacked, "0.15.0", juce::File::getSpecialLocation (juce::File::currentExecutableFile));
    CHECK (! started);
    CHECK (panel.getState() == UpdatePanel::State::notWritable);
    CHECK (panel.getSubtitle().contains ("COULDN'T FIND WHERE"));
}

TEST_CASE ("0.13.0: SETTINGS' key and toggle in ABOUT, the window over the whole editor", "[updates]")
{
    ParagonX1AudioProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    auto* view = dynamic_cast<MainView*> (editor->getChildComponent (0));
    REQUIRE (view != nullptr);
    view->showPage (MainView::Page::settings);
    auto& settings = view->getSettingsPage();
    auto& key = settings.getCheckUpdatesKey();
    CHECK (key.getButtonText() == "CHECK FOR UPDATES");
    CHECK ((settings.isVisible() && key.isVisible() && key.getParentComponent() == &settings));   // (isShowing needs a window on screen)
    CHECK (settings.getCheckDailyToggle().isVisible());
    CHECK (settings.getLocalBounds().contains (key.getBounds()));
    CHECK (! key.getBounds().intersects (settings.getCheckDailyToggle().getBounds()));

    auto& panel = view->getUpdatePanel();
    CHECK (panel.getParentComponent() == view);
    CHECK (panel.getBounds() == view->getLocalBounds());
    CHECK (! panel.isVisible());
    // A quiet check's answer lights SETTINGS' key.
    panel.source = sourceAt ("0.13.0");
    panel.showAnswer (answerFrom (panel.source, fixtureReleases()), true);
    CHECK (key.getButtonText() == "UPDATE READY");
    panel.showAnswer (answerFrom (panel.source, fixtureReleases()), false);
    CHECK (panel.isVisible());
    CHECK (view->getIndexOfChildComponent (&panel) == view->getNumChildComponents() - 1);   // (in front of every page)
}

TEST_CASE ("0.13.0: GitHub really asked (needs the internet)", "[.updates-live]")
{
    auto source = UpdatePanel::pluginUpdateSource();
    source.currentVersion = "0.1.0";
    const auto answer = checkReleases (source);
    INFO (answer.error);
    REQUIRE (answer.reached);
    CHECK (answer.newer);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->size > 1000000);
    std::printf ("Newest: %s, %d newer releases, this computer's zip: %s (%lld bytes)\n",
                 answer.newest.toRawUTF8(), (int) answer.since.size(), answer.asset->name.toRawUTF8(), (long long) answer.asset->size);
}

//==============================================================================
// GitHub's web pages when its API says no (Updates.cpp, the family's copy): the API answers 60 requests an hour
// per internet address, shared by every family app on the computer and PR7-U, which asks for all of them at once.
TEST_CASE ("Updates: the web pages stand in when GitHub's API says no", "[updates]")
{
    using namespace paragon::updates;
    const juce::String repo = "ARYEZ/Paragon-Example";

    // The latest release's page names its tag; a repository without one shows its releases list instead.
    REQUIRE (tagFromReleasePage ("<head><meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases/tag/v1.4.0\" />")
             == "v1.4.0");
    REQUIRE (tagFromReleasePage ("<meta property=\"og:url\" content=\"/ARYEZ/Paragon-Example/releases\" />").isEmpty());
    REQUIRE (tagFromReleasePage ("<html>nothing</html>").isEmpty());

    // The files list: every download link once (sizes aren't on the page).
    const auto files = assetsFromFilesList (
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\" rel=\"nofollow\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/archive/refs/tags/v1.4.0.zip\">"
        "<a href=\"/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Linux-VST3.zip\">");
    REQUIRE (files.size() == 2);
    CHECK (files[0].name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].url == "https://github.com/ARYEZ/Paragon-Example/releases/download/v1.4.0/Example-v1.4.0-Windows-VST3.zip");
    CHECK (files[0].size == 0);

    // The tag's CHANGELOG.md: each version's notes; nothing newer than the tag; the files on the tag's release.
    const juce::String changelog = "# Changelog\n\n## 1.5.0\n\n- Not out yet\n\n## 1.4.0\n\n- **New** sound\n- A fix\n\n"
                                   "## 1.3.2\n\n- Older\n\n## 1.2.0\n\n- Oldest\n";
    const auto releases = releasesFromChangelog (changelog, "v1.4.0", files, repo);
    REQUIRE (releases.size() == 3);
    CHECK (releases[0].version == "1.4.0");
    CHECK (releases[0].notes == "- **New** sound\n- A fix");
    CHECK (releases[0].page == "https://github.com/ARYEZ/Paragon-Example/releases/tag/v1.4.0");
    CHECK (releases[0].assets.size() == 2);
    CHECK (releases[1].version == "1.3.2");
    CHECK (releases[1].assets.empty());

    // The answer from them is the API's: every newer version's notes, the zip for this computer.
    UpdateSource source;
    source.repository = repo;
    source.product = "Paragon Example";
    source.currentVersion = "1.3.0";
    source.windowsAsset = "-Windows-VST3.zip";
    source.linuxAsset = "-Linux-VST3.zip";
    const auto answer = answerFrom (source, releases, Platform::windows);
    CHECK (answer.reached);
    CHECK (answer.newer);
    CHECK (answer.newest == "1.4.0");
    CHECK (answer.since.size() == 2);
    REQUIRE (answer.asset.has_value());
    CHECK (answer.asset->name == "Example-v1.4.0-Windows-VST3.zip");
    CHECK (answer.notesText().contains ("1.3.2"));

    // A CHANGELOG without the tag's section (or none at all): the release is still offered, without notes.
    const auto bare = releasesFromChangelog ({}, "v2.0.0", files, repo);
    REQUIRE (bare.size() == 1);
    CHECK (bare[0].version == "2.0.0");
    CHECK (bare[0].assets.size() == 2);

    CHECK (source.latestPageUrl() == "https://github.com/ARYEZ/Paragon-Example/releases/latest");
    CHECK (source.filesListUrl ("v1.4.0") == "https://github.com/ARYEZ/Paragon-Example/releases/expanded_assets/v1.4.0");
    CHECK (source.changelogUrl ("v1.4.0") == "https://raw.githubusercontent.com/ARYEZ/Paragon-Example/v1.4.0/CHANGELOG.md");
}
