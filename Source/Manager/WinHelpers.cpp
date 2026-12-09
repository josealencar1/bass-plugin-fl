#include "WinHelpers.h"

#if defined (_WIN32)

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
 #define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

#pragma comment (lib, "advapi32.lib")
#pragma comment (lib, "shell32.lib")

namespace WinHelpers
{
    bool isElevated()
    {
        BOOL elevated = FALSE;
        HANDLE token = nullptr;
        if (OpenProcessToken (GetCurrentProcess(), TOKEN_QUERY, &token))
        {
            TOKEN_ELEVATION info {};
            DWORD size = 0;
            if (GetTokenInformation (token, TokenElevation, &info, sizeof (info), &size))
                elevated = info.TokenIsElevated;
            CloseHandle (token);
        }
        return elevated != FALSE;
    }

    bool relaunchElevated (const wchar_t* exePath, const wchar_t* arguments)
    {
        SHELLEXECUTEINFOW sei {};
        sei.cbSize       = sizeof (sei);
        sei.lpVerb       = L"runas";
        sei.lpFile       = exePath;
        sei.lpParameters = arguments;
        sei.nShow        = SW_SHOWNORMAL;
        return ShellExecuteExW (&sei) != FALSE;
    }
}

#else

namespace WinHelpers
{
    bool isElevated() { return true; }
    bool relaunchElevated (const wchar_t*, const wchar_t*) { return false; }
}

#endif
