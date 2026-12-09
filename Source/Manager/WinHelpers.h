#pragma once

// Tiny Windows-only helpers kept out of the JUCE translation units so that
// <windows.h> never clashes with JUCE headers. On other platforms they are no-ops.
namespace WinHelpers
{
    /** True if the current process runs with administrator rights. */
    bool isElevated();

    /** Starts this executable again "as administrator" (UAC prompt) with the given
        arguments. Returns false if the user cancelled or it failed. */
    bool relaunchElevated (const wchar_t* exePath, const wchar_t* arguments);
}
