#include "engine/Updates.h"

#include <algorithm>

#if JUCE_WINDOWS
 #include <process.h>
#else
 #include <unistd.h>
#endif

namespace paragon::updates
{
    Platform thisPlatform()
    {
       #if JUCE_WINDOWS
        return Platform::windows;
       #elif JUCE_MAC
        return Platform::mac;
       #else
        return Platform::linux;
       #endif
    }

    juce::String platformName (Platform p)
    {
        return p == Platform::windows ? "Windows" : p == Platform::mac ? "macOS" : "Linux";
    }

    juce::String UpdateSource::assetEndingFor (Platform p) const
    {
        return p == Platform::windows ? windowsAsset : p == Platform::mac ? macAsset : linuxAsset;
    }

    juce::String UpdateSource::releasesUrl() const
    {
        return "https://api.github.com/repos/" + repository + "/releases?per_page=30";
    }

    juce::String UpdateSource::latestPageUrl() const
    {
        return "https://github.com/" + repository + "/releases/latest";
    }

    juce::String UpdateSource::filesListUrl (const juce::String& tag) const
    {
        return "https://github.com/" + repository + "/releases/expanded_assets/" + juce::URL::addEscapeChars (tag, false);
    }

    juce::String UpdateSource::changelogUrl (const juce::String& tag) const
    {
        return "https://raw.githubusercontent.com/" + repository + "/" + juce::URL::addEscapeChars (tag, false) + "/CHANGELOG.md";
    }

    //==============================================================================
    std::vector<int> versionNumbers (const juce::String& text)
    {
        // The digits and dots from the first digit, up to anything else ("1.2.3-beta" -> 1, 2, 3).
        std::vector<int> numbers;
        auto t = text.trim();
        const auto first = t.indexOfAnyOf ("0123456789");
        if (first < 0)
            return numbers;
        t = t.substring (first);
        juce::String part;
        for (auto c : t)
        {
            if (juce::CharacterFunctions::isDigit (c))
                part << juce::String::charToString (c);
            else if (c == '.')
            {
                numbers.push_back (part.getIntValue());
                part.clear();
            }
            else
                break;
        }
        if (part.isNotEmpty())
            numbers.push_back (part.getIntValue());
        return numbers;
    }

    int compareVersions (const juce::String& a, const juce::String& b)
    {
        const auto x = versionNumbers (a), y = versionNumbers (b);
        for (size_t i = 0; i < std::max (x.size(), y.size()); ++i)
        {
            const auto p = i < x.size() ? x[i] : 0, q = i < y.size() ? y[i] : 0;
            if (p != q)
                return p < q ? -1 : 1;
        }
        return 0;
    }

    juce::String versionOfTag (const juce::String& tag)
    {
        const auto t = tag.trim();
        return t.startsWithIgnoreCase ("v") ? t.substring (1) : t;
    }

    const Asset* Release::assetEndingWith (const juce::String& ending) const
    {
        if (ending.isEmpty())
            return nullptr;
        for (const auto& a : assets)
            if (a.name.endsWithIgnoreCase (ending))
                return &a;
        return nullptr;
    }

    std::vector<Release> parseReleases (const juce::String& json, juce::String& error)
    {
        std::vector<Release> releases;
        juce::var parsed;
        const auto result = juce::JSON::parse (json, parsed);
        if (result.failed())
        {
            error = "GitHub's answer couldn't be read (" + result.getErrorMessage() + ")";
            return releases;
        }
        const auto* list = parsed.getArray();
        if (list == nullptr)
        {
            // (an error comes back as an object with a message: rate limits, a wrong name)
            const auto message = parsed.getProperty ("message", {}).toString();
            error = message.isNotEmpty() ? "GitHub said: " + message : juce::String ("GitHub's answer wasn't a list of releases");
            return releases;
        }
        for (const auto& item : *list)
        {
            if ((bool) item.getProperty ("draft", false) || (bool) item.getProperty ("prerelease", false))
                continue;
            Release r;
            r.tag = item.getProperty ("tag_name", {}).toString();
            r.version = versionOfTag (r.tag);
            if (versionNumbers (r.version).empty())
                continue;
            r.name = item.getProperty ("name", {}).toString();
            r.notes = item.getProperty ("body", {}).toString();
            r.page = item.getProperty ("html_url", {}).toString();
            if (const auto* assets = item.getProperty ("assets", {}).getArray())
                for (const auto& a : *assets)
                    r.assets.push_back ({ a.getProperty ("name", {}).toString(), a.getProperty ("browser_download_url", {}).toString(),
                                          (juce::int64) a.getProperty ("size", 0) });
            releases.push_back (std::move (r));
        }
        std::stable_sort (releases.begin(), releases.end(),
                          [] (const Release& a, const Release& b) { return compareVersions (a.version, b.version) > 0; });
        return releases;
    }

    juce::String plainNotes (const juce::String& markdown, const juce::String& endAt)
    {
        juce::StringArray lines, out;
        lines.addLines (markdown.replace ("\r\n", "\n"));
        for (auto line : lines)
        {
            if (endAt.isNotEmpty() && line.trimStart().startsWith (endAt))
                break;
            line = line.replace ("**", "").replace ("__", "").replace ("`", "");
            // [words](link) -> words
            for (int open = line.indexOfChar ('['); open >= 0; open = line.indexOfChar (open + 1, '['))
            {
                const auto close = line.indexOf (open, "](");
                const auto end = close > 0 ? line.indexOfChar (close, ')') : -1;
                if (close < 0 || end < 0)
                    break;
                line = line.substring (0, open) + line.substring (open + 1, close) + line.substring (end + 1);
            }
            auto trimmed = line.trimStart();
            const auto indent = line.length() - trimmed.length();
            if (trimmed.startsWith ("#"))
                trimmed = trimmed.trimCharactersAtStart ("#").trimStart();
            else if (trimmed.startsWith ("* ") || trimmed.startsWith ("+ "))
                trimmed = "- " + trimmed.substring (2);
            out.add (juce::String::repeatedString (" ", indent) + trimmed.trimEnd());
        }
        // No blank lines at either end, never two in a row.
        while (! out.isEmpty() && out[0].isEmpty())
            out.remove (0);
        while (! out.isEmpty() && out[out.size() - 1].isEmpty())
            out.remove (out.size() - 1);
        for (int i = out.size() - 1; i > 0; --i)
            if (out[i].isEmpty() && out[i - 1].isEmpty())
                out.remove (i);
        return out.joinIntoString ("\n");
    }

    juce::String Answer::notesText (const juce::String& endAt) const
    {
        juce::StringArray parts;
        for (const auto& r : since)
        {
            const auto text = plainNotes (r.notes, endAt);
            parts.add (r.version + "\n" + (text.isEmpty() ? juce::String ("(no notes)") : text));
        }
        return parts.joinIntoString ("\n\n");
    }

    Answer answerFrom (const UpdateSource& source, const std::vector<Release>& releases, Platform platform)
    {
        Answer answer;
        answer.reached = true;
        if (releases.empty())
        {
            answer.newest = source.currentVersion;
            return answer;
        }
        answer.newest = releases.front().version;
        answer.newer = compareVersions (answer.newest, source.currentVersion) > 0;
        for (const auto& r : releases)
            if (compareVersions (r.version, source.currentVersion) > 0)
                answer.since.push_back (r);
        if (answer.newer)
        {
            const auto ending = source.assetEndingFor (platform);
            if (ending.isEmpty())
                answer.noAsset = "No " + platformName (platform) + " version is made: download it from the release's page.";
            else if (const auto* a = releases.front().assetEndingWith (ending))
                answer.asset = *a;
            else
                answer.noAsset = answer.newest + " has no " + platformName (platform) + " zip yet (it may still be uploading: try again later).";
        }
        return answer;
    }

    //==============================================================================
    namespace
    {
        juce::String agentOf (const UpdateSource& source)
        {
            return source.userAgent.isNotEmpty() ? source.userAgent : source.product + " updater";
        }

        std::unique_ptr<juce::WebInputStream> openStream (const juce::URL& url, const UpdateSource& source, juce::String& error,
                                                          const juce::String& accept)
        {
            auto stream = std::make_unique<juce::WebInputStream> (url, false);
            stream->withExtraHeaders ("Accept: " + accept + "\r\nUser-Agent: " + agentOf (source))
                  .withConnectionTimeout (source.timeoutMs)
                  .withNumRedirectsToFollow (8);
            if (! stream->connect (nullptr))
            {
                error = "Couldn't reach GitHub (no internet, or it's blocked)";
                return {};
            }
            const auto status = stream->getStatusCode();
            if (status != 200)
            {
                error = "GitHub answered " + juce::String (status) + (status == 403 ? " (asked too often: try again in an hour)" : juce::String());
                return {};
            }
            return stream;
        }
    }

    juce::String fetchText (const juce::String& url, const UpdateSource& source, juce::String& error,
                            const std::atomic<bool>* cancelled)
    {
        auto stream = openStream (juce::URL (url), source, error,
                                  url.startsWith ("https://api.github.com/") ? "application/vnd.github+json" : "text/html, text/plain, */*");
        if (stream == nullptr)
            return {};
        juce::MemoryOutputStream text;
        char buffer[16384];
        while (! stream->isExhausted())
        {
            if (cancelled != nullptr && cancelled->load())
            {
                error = "Cancelled";
                return {};
            }
            const auto got = stream->read (buffer, (int) sizeof (buffer));
            if (got < 0)
            {
                error = "GitHub's answer was cut off";
                return {};
            }
            if (got == 0)
                break;
            text.write (buffer, (size_t) got);
        }
        return text.toUTF8();
    }

    juce::String fetchReleasesJson (const UpdateSource& source, juce::String& error, const std::atomic<bool>* cancelled)
    {
        return fetchText (source.releasesUrl(), source, error, cancelled);
    }

    //==============================================================================
    juce::String tagFromReleasePage (const juce::String& html)
    {
        // <meta property="og:url" content="/ARYEZ/Paragon-PR7-A/releases/tag/v0.5.0" />: a repository with no
        // release shows its releases list instead (".../releases"), and drafts and test builds are never "latest".
        const auto at = html.indexOf ("property=\"og:url\"");
        if (at < 0)
            return {};
        const auto content = html.indexOf (at, "content=\"");
        if (content < 0)
            return {};
        const auto url = html.substring (content + 9).upToFirstOccurrenceOf ("\"", false, false);
        const auto marker = url.indexOf ("/releases/tag/");
        if (marker < 0)
            return {};
        return juce::URL::removeEscapeChars (url.substring (marker + 14).upToFirstOccurrenceOf ("?", false, false)
                                                                       .upToFirstOccurrenceOf ("#", false, false)
                                                                       .upToFirstOccurrenceOf ("/", false, false));
    }

    std::vector<Asset> assetsFromFilesList (const juce::String& html)
    {
        std::vector<Asset> assets;
        int from = 0;
        while ((from = html.indexOf (from, "href=\"")) >= 0)
        {
            from += 6;
            const auto link = html.substring (from).upToFirstOccurrenceOf ("\"", false, false);
            if (! link.contains ("/releases/download/"))
                continue;
            const auto url = link.startsWith ("http") ? link : "https://github.com" + link;
            const auto name = juce::URL::removeEscapeChars (link.fromLastOccurrenceOf ("/", false, false));
            if (std::none_of (assets.begin(), assets.end(), [&] (const Asset& a) { return a.url == url; }))
                assets.push_back ({ name, url, 0 });
        }
        return assets;
    }

    std::vector<Release> releasesFromChangelog (const juce::String& markdown, const juce::String& tag,
                                                const std::vector<Asset>& assets, const juce::String& repository)
    {
        const auto newest = versionOfTag (tag);
        std::vector<Release> releases;
        juce::StringArray lines;
        lines.addLines (markdown.replace ("\r\n", "\n"));
        Release* current = nullptr;
        juce::StringArray body;
        auto finish = [&]
        {
            if (current != nullptr)
                current->notes = body.joinIntoString ("\n").trim();
            body.clear();
        };
        for (const auto& line : lines)
        {
            if (line.startsWith ("## "))
            {
                finish();
                current = nullptr;
                const auto version = versionOfTag (line.substring (3).trim());
                const auto known = std::any_of (releases.begin(), releases.end(),
                                                [&] (const Release& r) { return compareVersions (r.version, version) == 0; });
                if (! versionNumbers (version).empty() && ! known && compareVersions (version, newest) <= 0)
                {
                    Release r;
                    r.version = version;
                    r.tag = "v" + version;
                    releases.push_back (r);
                    current = &releases.back();
                }
                continue;
            }
            if (current != nullptr)
                body.add (line);
        }
        finish();
        auto own = std::find_if (releases.begin(), releases.end(),
                                 [&] (const Release& r) { return compareVersions (r.version, newest) == 0; });
        if (own == releases.end())
        {
            Release r;
            r.version = newest;
            releases.push_back (r);
            own = releases.end() - 1;
        }
        own->tag = tag;
        own->assets = assets;
        own->page = "https://github.com/" + repository + "/releases/tag/" + tag;
        std::stable_sort (releases.begin(), releases.end(),
                          [] (const Release& a, const Release& b) { return compareVersions (a.version, b.version) > 0; });
        return releases;
    }

    Answer checkReleasesOnWeb (const UpdateSource& source, const std::atomic<bool>* cancelled)
    {
        Answer answer;
        const auto page = fetchText (source.latestPageUrl(), source, answer.error, cancelled);
        if (answer.error.isNotEmpty())
            return answer;
        const auto tag = tagFromReleasePage (page);
        if (tag.isEmpty())
            return answerFrom (source, {});                 // no release yet
        const auto files = fetchText (source.filesListUrl (tag), source, answer.error, cancelled);
        if (answer.error.isNotEmpty())
            return answer;
        juce::String notesError;                            // the notes are a nicety: the update is offered without
        const auto changelog = fetchText (source.changelogUrl (tag), source, notesError, cancelled);
        if (cancelled != nullptr && cancelled->load())
        {
            answer.error = "Cancelled";
            return answer;
        }
        return answerFrom (source, releasesFromChangelog (changelog, tag, assetsFromFilesList (files), source.repository));
    }

    Answer checkReleases (const UpdateSource& source, const std::atomic<bool>* cancelled)
    {
        Answer answer;
        const auto json = fetchReleasesJson (source, answer.error, cancelled);
        juce::String error = answer.error;
        if (error.isEmpty())
        {
            const auto releases = parseReleases (json, error);
            if (error.isEmpty())
                return answerFrom (source, releases);
        }
        if (error == "Cancelled")
        {
            answer.error = error;
            return answer;
        }
        // The API said no (most often: asked too often this hour) or its answer couldn't be read: the web pages.
        auto web = checkReleasesOnWeb (source, cancelled);
        if (web.reached)
            return web;
        answer.error = error;
        return answer;
    }

    juce::File downloadAsset (const Asset& asset, const juce::File& folder, const UpdateSource& source, juce::String& error,
                              const std::atomic<bool>* cancelled, std::function<void (double)> progress)
    {
        if (! folder.createDirectory())
        {
            error = "Couldn't make the folder " + folder.getFullPathName();
            return {};
        }
        const auto target = folder.getChildFile (juce::File::createLegalFileName (asset.name));
        const auto part = target.withFileExtension (target.getFileExtension() + ".part");
        part.deleteFile();
        auto stream = openStream (juce::URL (asset.url), source, error, "application/octet-stream");
        if (stream == nullptr)
            return {};
        const auto expected = asset.size > 0 ? asset.size : stream->getTotalLength();
        juce::int64 got = 0;
        {
            juce::FileOutputStream out (part);
            if (! out.openedOk())
            {
                error = "Couldn't write " + part.getFullPathName();
                return {};
            }
            std::vector<char> buffer (1 << 16);
            while (! stream->isExhausted())
            {
                if (cancelled != nullptr && cancelled->load())
                {
                    error = "Cancelled";
                    break;
                }
                const auto n = stream->read (buffer.data(), (int) buffer.size());
                if (n < 0)
                {
                    error = "The download was cut off";
                    break;
                }
                if (n == 0)
                    break;
                if (! out.write (buffer.data(), (size_t) n))
                {
                    error = "Couldn't write " + part.getFullPathName() + " (is the disk full?)";
                    break;
                }
                got += n;
                if (progress)
                    progress (expected > 0 ? juce::jlimit (0.0, 1.0, (double) got / (double) expected) : -1.0);
            }
            out.flush();
        }
        if (error.isEmpty() && expected > 0 && got != expected)
            error = "The download stopped short (" + juce::String (got) + " of " + juce::String (expected) + " bytes)";
        if (error.isNotEmpty())
        {
            part.deleteFile();
            return {};
        }
        target.deleteFile();
        if (! part.moveFileTo (target))
        {
            part.deleteFile();
            error = "Couldn't name the download " + target.getFullPathName();
            return {};
        }
        return target;
    }

    bool extractZip (const juce::File& zip, const juce::File& into, juce::String& error)
    {
        juce::ZipFile file (zip);
        if (file.getNumEntries() == 0)
        {
            error = "The zip is empty or damaged: " + zip.getFullPathName();
            return false;
        }
        if (into.exists() && ! into.deleteRecursively())
        {
            error = "Couldn't empty " + into.getFullPathName();
            return false;
        }
        if (! into.createDirectory())
        {
            error = "Couldn't make " + into.getFullPathName();
            return false;
        }
        const auto result = file.uncompressTo (into, true);
        if (result.failed())
        {
            error = "Couldn't unpack the zip: " + result.getErrorMessage();
            return false;
        }
       #if ! JUCE_WINDOWS
        // (JUCE's unzip keeps no permissions: the program and libraries runnable again.)
        for (const auto& entry : juce::RangedDirectoryIterator (into, true, "*", juce::File::findFiles))
        {
            const auto f = entry.getFile();
            if (! f.hasFileExtension ("png;onnx;txt;md;pdb;xml;json"))
                f.setExecutePermission (true);
        }
       #endif
        return true;
    }

    juce::File findFileNamed (const juce::File& folder, const juce::String& name)
    {
        if (folder.getChildFile (name).existsAsFile())
            return folder.getChildFile (name);
        for (const auto& entry : juce::RangedDirectoryIterator (folder, true, "*", juce::File::findFiles))
            if (entry.getFile().getFileName() == name)
                return entry.getFile();
        return {};
    }

    bool canWriteTo (const juce::File& folder)
    {
        if (! folder.isDirectory())
            return false;
        const auto probe = folder.getNonexistentChildFile (".update-write-test", ".tmp", false);
        if (! probe.create().wasOk() || ! probe.existsAsFile())
            return false;
        probe.deleteFile();
        return true;
    }

    //==============================================================================
    namespace
    {
        // A path in a .cmd: in double quotes, % doubled (cmd would read %x% as a variable).
        juce::String cmdQuoted (const juce::File& f)
        {
            return "\"" + f.getFullPathName().replace ("%", "%%") + "\"";
        }

        // A path in sh: in single quotes, a ' inside written as '\''.
        juce::String shQuoted (const juce::File& f)
        {
            return "'" + f.getFullPathName().replace ("'", "'\\''") + "'";
        }
    }

    int currentProcessId()
    {
       #if JUCE_WINDOWS
        return (int) _getpid();
       #else
        return (int) getpid();
       #endif
    }

    juce::String helperFileName (Platform p)
    {
        return p == Platform::windows ? "update.cmd" : "update.sh";
    }

    juce::String helperScript (const HelperPlan& plan, Platform platform)
    {
        juce::String s;
        const auto seconds = juce::jmax (1, plan.waitSeconds);
        if (platform == Platform::windows)
        {
            const auto log = cmdQuoted (plan.log);
            s << "@echo off\r\n"
              << "rem Written by the updater: swaps the program's files once it has quit, then starts it again.\r\n"
              << "setlocal\r\n"
              << "echo Update started %date% %time% > " << log << "\r\n";
            if (plan.waitForPid.has_value())
            {
                const auto pid = juce::String (*plan.waitForPid);
                s << "set WAITED=0\r\n"
                  << ":wait\r\n"
                  << "tasklist /FI \"PID eq " << pid << "\" /NH 2>NUL | find \" " << pid << " \" >NUL\r\n"
                  << "if errorlevel 1 goto copy\r\n"
                  << "set /a WAITED+=1\r\n"
                  << "if %WAITED% GEQ " << seconds << " goto toolong\r\n"
                  << "ping -n 2 127.0.0.1 >NUL\r\n"
                  << "goto wait\r\n"
                  << ":toolong\r\n"
                  << "echo The program (process " << pid << ") was still running after " << seconds << " s: nothing was copied. >> " << log << "\r\n"
                  << "exit /b 1\r\n"
                  << ":copy\r\n"
                  << "echo The program has quit. >> " << log << "\r\n";
            }
            s << "set FAILED=0\r\n";
            for (const auto& c : plan.copies)
            {
                if (! c.from.existsAsFile())   // (a folder, or one not made yet: its contents)
                {
                    // robocopy: 0-7 is done, 8 and over is a file it couldn't copy (named in the log).
                    s << "robocopy " << cmdQuoted (c.from) << " " << cmdQuoted (c.to) << " /E /R:3 /W:2 /NP /NJH >> " << log << "\r\n"
                      << "if errorlevel 8 (echo Some files couldn't be copied into " << cmdQuoted (c.to)
                      << " (in use by another program?^): see above. >> " << log << " & set FAILED=1)\r\n";
                }
                else
                {
                    s << "copy /Y " << cmdQuoted (c.from) << " " << cmdQuoted (c.to) << " >> " << log << "\r\n"
                      << "if errorlevel 1 (echo Couldn't copy " << cmdQuoted (c.from) << " >> " << log << " & set FAILED=1)\r\n";
                }
            }
            s << "if %FAILED%==0 echo Copied. >> " << log << "\r\n";
            if (plan.thenStart != juce::File())
                s << "echo Starting " << cmdQuoted (plan.thenStart) << " >> " << log << "\r\n"
                  << "start \"\" " << cmdQuoted (plan.thenStart) << "\r\n";
            s << "exit /b %FAILED%\r\n";
        }
        else
        {
            const auto log = shQuoted (plan.log);
            s << "#!/bin/sh\n"
              << "# Written by the updater: swaps the program's files once it has quit, then starts it again.\n"
              << "echo \"Update started $(date)\" > " << log << "\n";
            if (plan.waitForPid.has_value())
            {
                const auto pid = juce::String (*plan.waitForPid);
                s << "waited=0\n"
                  << "while kill -0 " << pid << " 2>/dev/null; do\n"
                  << "  waited=$((waited + 1))\n"
                  << "  if [ \"$waited\" -ge " << seconds << " ]; then\n"
                  << "    echo \"The program (process " << pid << ") was still running after " << seconds << " s: nothing was copied.\" >> " << log << "\n"
                  << "    exit 1\n"
                  << "  fi\n"
                  << "  sleep 1\n"
                  << "done\n"
                  << "echo \"The program has quit.\" >> " << log << "\n";
            }
            s << "failed=0\n";
            for (const auto& c : plan.copies)
            {
                if (! c.from.existsAsFile())   // (a folder, or one not made yet: its contents)
                    s << "mkdir -p " << shQuoted (c.to) << " && cp -a " << shQuoted (c.from) << "/. " << shQuoted (c.to) << "/ >> " << log << " 2>&1"
                      << " || { echo \"Some files couldn't be copied (see above) into:\" >> " << log << "; echo " << shQuoted (c.to) << " >> " << log << "; failed=1; }\n";
                else
                    s << "cp -a " << shQuoted (c.from) << " " << shQuoted (c.to) << " >> " << log << " 2>&1"
                      << " || { echo \"Couldn't copy:\" >> " << log << "; echo " << shQuoted (c.from) << " >> " << log << "; failed=1; }\n";
            }
            s << "[ \"$failed\" = 0 ] && echo \"Copied.\" >> " << log << "\n";
            if (plan.thenStart != juce::File())
                s << "echo \"Starting:\" >> " << log << "; echo " << shQuoted (plan.thenStart) << " >> " << log << "\n"
                  << "chmod +x " << shQuoted (plan.thenStart) << " 2>/dev/null\n"
                  << "nohup " << shQuoted (plan.thenStart) << " >/dev/null 2>&1 &\n";
            s << "exit $failed\n";
        }
        return s;
    }

    juce::String helperCommandLine (const juce::String& scriptPath)
    {
        return "/d /c \"\"" + scriptPath + "\"\"";
    }

    bool startHelper (const HelperPlan& plan, const juce::File& folder, juce::String& error, juce::File* written)
    {
        const auto platform = thisPlatform();
        if (! folder.createDirectory())
        {
            error = "Couldn't make " + folder.getFullPathName();
            return false;
        }
        const auto script = folder.getChildFile (helperFileName (platform));
        if (! script.replaceWithText (helperScript (plan, platform), false, false, platform == Platform::windows ? "\r\n" : "\n"))
        {
            error = "Couldn't write " + script.getFullPathName();
            return false;
        }
        if (written != nullptr)
            *written = script;
        if (platform == Platform::windows)
        {
            // Through cmd.exe itself, never the .cmd file's own association: on the owner's PC .cmd had no program set
            // and Windows asked which app should open it (0.299.1). ShellExecute of cmd.exe: a console of its own that
            // outlives us. cmd /c strips the outer pair of quotes, so the path is quoted twice ("" path "").
            const juce::File shell (juce::SystemStats::getEnvironmentVariable ("ComSpec", "C:\\Windows\\System32\\cmd.exe"));
            if (! shell.startAsProcess (helperCommandLine (script.getFullPathName())))
            {
                error = "Couldn't start " + script.getFullPathName();
                return false;
            }
            return true;
        }
        script.setExecutePermission (true);
        // sh -c '...' "$script": the inner nohup runs in the background and is handed to init when this shell ends.
        juce::ChildProcess starter;
        if (! starter.start (juce::StringArray { "/bin/sh", "-c", "nohup /bin/sh \"$0\" >/dev/null 2>&1 &", script.getFullPathName() }, 0))
        {
            error = "Couldn't start " + script.getFullPathName();
            return false;
        }
        starter.waitForProcessToFinish (5000);
        return true;
    }
}
