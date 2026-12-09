#pragma once

#include <juce_core/juce_core.h>

/*
    Shared between the plugin and Subforge Manager.

    Updates are published as GitHub Releases of the repository below. The Manager
    checks the latest release, installs it, and writes the newest version it saw to
    a small text file. The plugin only *reads* that file (no network inside the DAW)
    to show an "update available" badge.
*/
namespace UpdateInfo
{
    inline constexpr auto repoOwner   = "josealencar1";
    inline constexpr auto repoName    = "bass-plugin-fl";
    inline constexpr auto pluginAsset = "Subforge-VST3-Windows.zip";
    inline constexpr auto managerExe  = "SubforgeManager.exe";

    inline juce::String latestReleaseApiUrl()
    {
        return "https://api.github.com/repos/" + juce::String (repoOwner) + "/" + juce::String (repoName) + "/releases/latest";
    }

    inline juce::String releasesPageUrl()
    {
        return "https://github.com/" + juce::String (repoOwner) + "/" + juce::String (repoName) + "/releases/latest";
    }

    /** "v1.2.10" -> {1, 2, 10}; anything unparsable becomes 0. */
    inline juce::Array<int> parseVersion (juce::String v)
    {
        v = v.trim().trimCharactersAtStart ("vV");
        juce::Array<int> parts;
        for (auto& p : juce::StringArray::fromTokens (v, ".", ""))
            parts.add (p.retainCharacters ("0123456789").getIntValue());
        while (parts.size() < 3)
            parts.add (0);
        return parts;
    }

    /** < 0 if a is older than b, 0 if equal, > 0 if newer. */
    inline int compareVersions (const juce::String& a, const juce::String& b)
    {
        const auto x = parseVersion (a), y = parseVersion (b);
        for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i)
        {
            const int xi = i < x.size() ? x[i] : 0, yi = i < y.size() ? y[i] : 0;
            if (xi != yi)
                return xi < yi ? -1 : 1;
        }
        return 0;
    }

    /** Per-user file where the Manager stores the newest version it found. */
    inline juce::File latestVersionFile()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Subforge").getChildFile ("latest-version.txt");
    }

    /** Where the Manager installs itself (Windows: C:\Program Files\Subforge). */
    inline juce::File managerInstallDir()
    {
       #if JUCE_WINDOWS
        auto pf = juce::SystemStats::getEnvironmentVariable ("ProgramW6432", {});
        if (pf.isEmpty())
            pf = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getFullPathName();
        return juce::File (pf).getChildFile ("Subforge");
       #else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Subforge").getChildFile ("Manager");
       #endif
    }
}
