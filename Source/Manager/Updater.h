#pragma once

#include <juce_core/juce_core.h>
#include <functional>

/*
    Subforge Manager - install / update / uninstall logic (made by Hazzard).
    Everything here is blocking: call it from a background thread.
*/
namespace Updater
{
    struct Release
    {
        bool ok = false;
        juce::String version;      // "1.2.0"
        juce::String pluginUrl;    // zip with Subforge.vst3
        juce::String managerUrl;   // SubforgeManager.exe (optional)
        juce::String notes;
        juce::String error;
    };

    using Progress = std::function<void (float fraction, const juce::String& message)>;

    Release fetchLatest();

    juce::String installedVersion();       // empty if not installed
    juce::String managerVersion();         // version of this executable
    bool isPluginInstalled();

    juce::File vst3Folder();
    juce::File pluginBundle();

    bool install (const Release&, const Progress&, juce::String& error);
    bool uninstall (juce::String& error);

    bool getAutoCheck();
    void setAutoCheck (bool enabled);

    /** Remembers the newest version seen (read by the plugin for its badge). */
    void storeLatestSeen (const juce::String& version);

    /** Removes leftovers of a previous self-update. */
    void cleanupOldFiles();

    /** After uninstall: removes the Manager's own folder once this process exits. */
    void scheduleSelfRemoval();
}
