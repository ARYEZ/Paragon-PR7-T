#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

// CHECK FOR UPDATES (0.296.0, the owner asked): a program asks GitHub for its
// releases, compares their versions with its own, downloads the zip for this
// computer, unpacks it and swaps itself for it with a small script that runs
// once the program has quit.
//
// Made to be copied: these two files use JUCE's juce_core and juce_events only
// (no studio, song or screen code), so the family's plug-ins (PR7-K, PR7-D,
// PR7-G, PR7-B, PR7-X...) can take Updates.h / Updates.cpp unchanged and give
// their own `UpdateSource`. Everything that differs between products is in it:
// the GitHub repository, the product's name, the zip's name per computer, the
// version running and the folder to download into.
//
// Threads: `checkReleases`, `downloadAsset` and `extractZip` block (network,
// disk), so they're for a thread of their own: `Job` runs one and hands its
// answer back on the message thread. Parsing, comparing, the notes and the
// helper script are plain functions (the tests use them with no network).
//
// Networking is JUCE's URL / WebInputStream: WinINet on Windows, the system's
// on macOS, libcurl on Linux (JUCE_USE_CURL=1 there; with it off, Linux has no
// HTTPS and the check says it couldn't reach GitHub).
namespace paragon::updates
{
    enum class Platform { windows, linux, mac };
    Platform thisPlatform();
    juce::String platformName (Platform);   // "Windows", "Linux", "macOS"

    // What a product says about itself.
    struct UpdateSource
    {
        juce::String repository;                // "ARYEZ/Paragon-PR7-S"
        juce::String product;                   // "Paragon PR7-S"
        juce::String currentVersion;            // "0.296.0" (ProjectInfo::versionString / the build's own define)
        // The release asset for each computer: its name ends with this ("-Windows.zip"; empty: none for that computer).
        juce::String windowsAsset = "-Windows.zip", linuxAsset = "-Linux.zip", macAsset;
        juce::File downloadFolder;              // zips and unpacked folders go here
        juce::String notesEndAt = "## Installing";   // the release notes stop at this line (the install text every release repeats)
        juce::String userAgent;                 // empty: "<product> updater"
        int timeoutMs = 15000;

        juce::String assetEndingFor (Platform) const;
        juce::String releasesUrl() const;       // the API's list, newest first
        // GitHub's web pages, for when its API says no (see checkReleasesOnWeb):
        juce::String latestPageUrl() const;                         // redirects to the latest release's page
        juce::String filesListUrl (const juce::String& tag) const;  // the release's files, as that page loads them
        juce::String changelogUrl (const juce::String& tag) const;  // CHANGELOG.md as it was at that release
    };

    // Versions: "0.296.0", "v1.2", "1.2.3-beta" compared number by number (missing ones are 0).
    std::vector<int> versionNumbers (const juce::String&);
    int compareVersions (const juce::String& a, const juce::String& b);   // < 0, 0, > 0
    juce::String versionOfTag (const juce::String& tag);                  // "v0.296.0" -> "0.296.0"

    struct Asset
    {
        juce::String name, url;
        juce::int64 size = 0;
    };

    struct Release
    {
        juce::String version, tag, name, notes, page;   // notes: as written (markdown)
        std::vector<Asset> assets;
        const Asset* assetEndingWith (const juce::String& ending) const;
    };

    // GitHub's releases JSON (an array), drafts and prereleases left out, newest version first.
    // A body that isn't an array gives none and says why.
    std::vector<Release> parseReleases (const juce::String& json, juce::String& error);

    // Markdown to plain text for the notes view: ** and ` gone, links' words kept, bullets as "- ",
    // headings plain; from `endAt` (a line starting with it) on left out.
    juce::String plainNotes (const juce::String& markdown, const juce::String& endAt = {});

    // The answer to a check.
    struct Answer
    {
        bool reached = false;          // GitHub answered and its answer was read
        juce::String error;            // why not, when not
        juce::String newest;           // the newest release's version
        bool newer = false;            // newer than the one running
        std::vector<Release> since;    // every release newer than ours, newest first
        std::optional<Asset> asset;    // the newest release's zip for this computer
        juce::String noAsset;          // why there isn't one (macOS: none made)

        // Every newer version's notes, newest first, as plain text under a line naming each.
        juce::String notesText (const juce::String& endAt = {}) const;
    };

    Answer answerFrom (const UpdateSource&, const std::vector<Release>&, Platform = thisPlatform());

    // Blocking: asks GitHub (no token, no user details, only the User-Agent GitHub requires).
    // `cancelled` is looked at between reads.
    juce::String fetchReleasesJson (const UpdateSource&, juce::String& error, const std::atomic<bool>* cancelled = nullptr);
    // The API first; when it says no or can't be reached, GitHub's web pages (checkReleasesOnWeb). Its error is
    // the one given when both fail.
    Answer checkReleases (const UpdateSource&, const std::atomic<bool>* cancelled = nullptr);

    // GitHub's API answers 60 requests an hour per internet address without signing in, and every family app on
    // the computer (and PR7-U, which asks for all of them at once) counts against the same 60. Its web pages
    // don't: the latest release's page names its tag, that release's files list names the zips, and the tag's
    // CHANGELOG.md holds every version's notes ("## x.y.z" sections). Sizes aren't on the pages (0: the
    // download's own length is checked instead). Plain functions, so the tests need no network:
    juce::String tagFromReleasePage (const juce::String& html);         // its og:url ".../releases/tag/<tag>"; none: ""
    std::vector<Asset> assetsFromFilesList (const juce::String& html);  // every ".../releases/download/..." link
    // The releases the CHANGELOG names up to `tag`'s version, newest first, each with its section as notes; the
    // tag's own release (there even if the CHANGELOG lacks it) gets the files and the page.
    std::vector<Release> releasesFromChangelog (const juce::String& markdown, const juce::String& tag,
                                                const std::vector<Asset>& assets, const juce::String& repository);
    juce::String fetchText (const juce::String& url, const UpdateSource&, juce::String& error,
                            const std::atomic<bool>* cancelled = nullptr);
    Answer checkReleasesOnWeb (const UpdateSource&, const std::atomic<bool>* cancelled = nullptr);

    // Blocking: the asset into `folder` ("<name>.part" while it comes, renamed when whole). A short,
    // failed or cancelled download is deleted and `error` says why. `progress` gets 0..1 (or -1 when
    // the size isn't known) from this thread.
    juce::File downloadAsset (const Asset&, const juce::File& folder, const UpdateSource&, juce::String& error,
                              const std::atomic<bool>* cancelled = nullptr,
                              std::function<void (double)> progress = {});

    // Unpacks a zip into `into` (emptied first). False and `error` when it can't.
    bool extractZip (const juce::File& zip, const juce::File& into, juce::String& error);

    // The file called `name` in `folder` or below it (the program in an unpacked zip), else none.
    juce::File findFileNamed (const juce::File& folder, const juce::String& name);

    // Can files be made in this folder? (Tried: a file made and removed; Program Files usually can't.)
    bool canWriteTo (const juce::File& folder);

    // The helper that swaps the files once the program is gone.
    struct Copy
    {
        juce::File from, to;   // a folder's contents into a folder (made if missing), or a file onto a file
    };

    struct HelperPlan
    {
        std::vector<Copy> copies;
        std::optional<int> waitForPid;   // the program's process id: nothing is copied while it runs
        int waitSeconds = 60;            // then the helper gives up (its log says so)
        juce::File thenStart;            // started after the copies (none: nothing)
        juce::File log;                  // what the helper did, file by file
    };
    // How a plug-in would use it: no process id of its own (it lives inside its host), so `waitForPid`
    // is the host's if it knows it, or none with a note to close the host first; the copies are
    // { "<unpacked>/Paragon PR7-K.vst3", "<VST3 folder>/Paragon PR7-K.vst3" }; `thenStart` none.
    // A file another program holds open (a DAW with PR7-K loaded) can't be replaced: the copy of that
    // file fails and the log names it; the rest are copied.

    int currentProcessId();   // (ours, for HelperPlan::waitForPid)

    juce::String helperScript (const HelperPlan&, Platform = thisPlatform());   // a .cmd on Windows, sh elsewhere
    juce::String helperFileName (Platform = thisPlatform());                    // "update.cmd" / "update.sh"
    // The arguments given to cmd.exe to run a helper script on Windows: cmd.exe is started directly, never the .cmd
    // file's own file association, which a PC can have lost (Windows then asks which app should open it).
    juce::String helperCommandLine (const juce::String& scriptPath);
    // Writes the script into `folder` and starts it on its own (it outlives us). False and `error` if not.
    bool startHelper (const HelperPlan&, const juce::File& folder, juce::String& error, juce::File* written = nullptr);

    // A job on a thread of its own: `work` runs there (it should look at `cancelled`), its answer goes
    // to `done` on the message thread, unless the job was cancelled or destroyed first. Destroying it
    // cancels and waits for the thread (a network read gives up when the stream is cancelled).
    template <typename Result>
    class Job
    {
    public:
        Job (std::function<Result (const std::atomic<bool>& cancelled)> work, std::function<void (Result)> done)
            : state (std::make_shared<State>())
        {
            auto shared = state;
            thread = std::thread ([shared, work = std::move (work), done = std::move (done)]
            {
                auto result = work (shared->cancelled);
                shared->finished = true;
                if (shared->cancelled)
                    return;
                juce::MessageManager::callAsync ([shared, done, result = std::move (result)]() mutable
                {
                    if (! shared->cancelled && done)
                        done (std::move (result));
                });
            });
        }
        ~Job()
        {
            cancel();
            if (thread.joinable())
                thread.join();
        }
        void cancel() noexcept { state->cancelled = true; }
        bool isFinished() const noexcept { return state->finished; }

    private:
        struct State
        {
            std::atomic<bool> cancelled { false }, finished { false };
        };
        std::shared_ptr<State> state;
        std::thread thread;
    };
}
