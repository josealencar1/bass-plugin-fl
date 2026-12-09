#include "Updater.h"
#include "../UpdateInfo.h"

#ifndef SUBFORGE_VERSION
 #define SUBFORGE_VERSION "0.0.0"
#endif

namespace
{
    const juce::String uninstallKey = "HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Subforge\\";
    const juce::String runKey       = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run\\";
    const juce::String runValue     = "SubforgeManager";

    juce::File installDir()      { return UpdateInfo::managerInstallDir(); }
    juce::File versionFile()     { return installDir().getChildFile ("version.txt"); }
    juce::File installedExe()
    {
       #if JUCE_WINDOWS
        return installDir().getChildFile (UpdateInfo::managerExe);
       #else
        return installDir().getChildFile ("SubforgeManager");
       #endif
    }

    [[maybe_unused]] juce::File startMenuShortcut()
    {
       #if JUCE_WINDOWS
        const auto pd = juce::SystemStats::getEnvironmentVariable ("ProgramData", "C:\\ProgramData");
        return juce::File (pd).getChildFile ("Microsoft\\Windows\\Start Menu\\Programs\\Subforge Manager.lnk");
       #else
        return {};
       #endif
    }

    std::unique_ptr<juce::InputStream> openUrl (const juce::String& url, int& status, bool api)
    {
        juce::String headers = "User-Agent: SubforgeManager/" SUBFORGE_VERSION "\r\n";
        if (api)
            headers << "Accept: application/vnd.github+json\r\n";

        return juce::URL (url).createInputStream (
            juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                .withExtraHeaders (headers)
                .withConnectionTimeoutMs (15000)
                .withNumRedirectsToFollow (10)
                .withStatusCode (&status));
    }

    bool download (const juce::String& url, const juce::File& dest, const Updater::Progress& progress,
                   float from, float to, const juce::String& message, juce::String& error)
    {
        int status = 0;
        auto in = openUrl (url, status, false);
        if (in == nullptr || status >= 400)
        {
            error = juce::String (juce::CharPointer_UTF8 ("Falha ao baixar (sem internet ou servidor fora do ar). C\xc3\xb3" "digo: ")) + juce::String (status);
            return false;
        }

        dest.deleteFile();
        dest.getParentDirectory().createDirectory();
        juce::FileOutputStream out (dest);
        if (! out.openedOk())
        {
            error = juce::String (juce::CharPointer_UTF8 ("N\xc3\xa3o foi poss\xc3\xadvel gravar o arquivo tempor\xc3\xa1rio."));
            return false;
        }

        const auto total = in->getTotalLength();
        juce::int64 done = 0;
        juce::HeapBlock<char> buffer (65536);
        for (;;)
        {
            const int n = in->read (buffer, 65536);
            if (n <= 0)
                break;
            out.write (buffer, (size_t) n);
            done += n;
            if (progress && total > 0)
                progress (from + (to - from) * (float) ((double) done / (double) total),
                          message + "  " + juce::String ((double) done / 1048576.0, 1) + " MB");
        }
        out.flush();

        if (done == 0 || (total > 0 && done != total))
        {
            error = "O download veio incompleto. Tente de novo.";
            return false;
        }
        return true;
    }

    juce::File findBundle (const juce::File& root)
    {
        if (root.getFileName().equalsIgnoreCase ("Subforge.vst3") && root.isDirectory())
            return root;
        for (const auto& entry : juce::RangedDirectoryIterator (root, true, "*.vst3", juce::File::findDirectories))
            if (entry.getFile().getFileName().equalsIgnoreCase ("Subforge.vst3"))
                return entry.getFile();
        return {};
    }

    void writeUninstallEntry (const juce::String& version)
    {
       #if JUCE_WINDOWS
        const auto exe = installedExe().getFullPathName();
        juce::WindowsRegistry::setValue (uninstallKey + "DisplayName", "Subforge (made by Hazzard)");
        juce::WindowsRegistry::setValue (uninstallKey + "DisplayVersion", version);
        juce::WindowsRegistry::setValue (uninstallKey + "Publisher", "Hazzard");
        juce::WindowsRegistry::setValue (uninstallKey + "DisplayIcon", exe);
        juce::WindowsRegistry::setValue (uninstallKey + "InstallLocation", installDir().getFullPathName());
        juce::WindowsRegistry::setValue (uninstallKey + "UninstallString", "\"" + exe + "\" --uninstall");
        juce::WindowsRegistry::setValue (uninstallKey + "URLInfoAbout", UpdateInfo::releasesPageUrl());
        juce::WindowsRegistry::setValue (uninstallKey + "NoModify", (juce::uint32) 1);
        juce::WindowsRegistry::setValue (uninstallKey + "NoRepair", (juce::uint32) 1);
        juce::WindowsRegistry::setValue (uninstallKey + "EstimatedSize", (juce::uint32) 12000);
       #else
        juce::ignoreUnused (version);
       #endif
    }
}

namespace Updater
{
juce::String managerVersion() { return SUBFORGE_VERSION; }

juce::File vst3Folder()
{
   #if JUCE_WINDOWS
    auto common = juce::SystemStats::getEnvironmentVariable ("CommonProgramW6432", {});
    if (common.isEmpty())
        common = juce::SystemStats::getEnvironmentVariable ("CommonProgramFiles", "C:\\Program Files\\Common Files");
    return juce::File (common).getChildFile ("VST3");
   #elif JUCE_MAC
    return juce::File ("~/Library/Audio/Plug-Ins/VST3");
   #else
    return juce::File ("~/.vst3");
   #endif
}

juce::File pluginBundle() { return vst3Folder().getChildFile ("Subforge.vst3"); }

bool isPluginInstalled() { return pluginBundle().isDirectory(); }

juce::String installedVersion()
{
    if (! isPluginInstalled())
        return {};
    const auto v = versionFile().loadFileAsString().trim();
    return v.isNotEmpty() ? v : juce::String ("?");
}

Release fetchLatest()
{
    Release r;
    int status = 0;
    auto in = openUrl (UpdateInfo::latestReleaseApiUrl(), status, true);
    if (in == nullptr)
    {
        r.error = juce::String (juce::CharPointer_UTF8 ("Sem conex\xc3\xa3o com a internet."));
        return r;
    }
    const auto text = in->readEntireStreamAsString();
    if (status == 404)
    {
        r.error = juce::String (juce::CharPointer_UTF8 ("Nenhuma vers\xc3\xa3o publicada ainda."));
        return r;
    }
    if (status >= 400)
    {
        r.error = "GitHub respondeu com erro " + juce::String (status) + ". Tente mais tarde.";
        return r;
    }

    const auto json = juce::JSON::parse (text);
    r.version = json.getProperty ("tag_name", "").toString().trimCharactersAtStart ("vV");
    r.notes   = json.getProperty ("body", "").toString();

    if (auto* assets = json.getProperty ("assets", juce::var()).getArray())
        for (auto& a : *assets)
        {
            const auto name = a.getProperty ("name", "").toString();
            const auto url  = a.getProperty ("browser_download_url", "").toString();
            if (name.equalsIgnoreCase (UpdateInfo::pluginAsset)) r.pluginUrl = url;
            if (name.equalsIgnoreCase (UpdateInfo::managerExe))  r.managerUrl = url;
        }

    if (r.version.isEmpty() || r.pluginUrl.isEmpty())
    {
        r.error = juce::String (juce::CharPointer_UTF8 ("A \xc3\xbaltima vers\xc3\xa3o publicada n\xc3\xa3o tem o arquivo do plugin."));
        return r;
    }
    r.ok = true;
    return r;
}

bool install (const Release& rel, const Progress& progress, juce::String& error)
{
    auto report = [&] (float f, const juce::String& m) { if (progress) progress (f, m); };

    const auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("SubforgeInstall");
    temp.deleteRecursively();
    temp.createDirectory();

    // 1. download plugin
    const auto zipFile = temp.getChildFile (UpdateInfo::pluginAsset);
    if (! download (rel.pluginUrl, zipFile, progress, 0.02f, 0.60f, "Baixando o plugin...", error))
        return false;

    // 2. unzip
    report (0.62f, "Descompactando...");
    const auto unpacked = temp.getChildFile ("unpacked");
    {
        juce::ZipFile zip (zipFile);
        if (zip.getNumEntries() == 0 || zip.uncompressTo (unpacked).failed())
        {
            error = juce::String (juce::CharPointer_UTF8 ("O arquivo baixado est\xc3\xa1 corrompido. Tente de novo."));
            return false;
        }
    }
    const auto newBundle = findBundle (unpacked);
    if (! newBundle.isDirectory())
    {
        error = juce::String (juce::CharPointer_UTF8 ("O pacote baixado n\xc3\xa3o cont\xc3\xa9m o Subforge.vst3."));
        return false;
    }

    // 3. replace the plugin
    report (0.70f, "Instalando o plugin...");
    vst3Folder().createDirectory();
    const auto target = pluginBundle();
    const auto legacy = vst3Folder().getChildFile ("Hazzard Bass.vst3"); // old name
    if (legacy.isDirectory())
        legacy.deleteRecursively();

    if (target.exists() && ! target.deleteRecursively())
    {
        error = juce::String (juce::CharPointer_UTF8 ("O plugin est\xc3\xa1 em uso. Feche o FL Studio (e outros DAWs) e tente de novo."));
        return false;
    }
    if (! newBundle.copyDirectoryTo (target))
    {
        error = juce::String (juce::CharPointer_UTF8 ("N\xc3\xa3o foi poss\xc3\xadvel copiar o plugin para ")) + vst3Folder().getFullPathName()
              + ". Rode o Subforge Manager como administrador.";
        return false;
    }

    // 4. the manager itself (copy this exe or download the newest one)
    report (0.85f, "Instalando o Subforge Manager...");
    installDir().createDirectory();
    const auto exe = installedExe();
    const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile);

    juce::File newExe;
    if (rel.managerUrl.isNotEmpty() && juce::String (SUBFORGE_VERSION) != rel.version)
    {
        newExe = temp.getChildFile ("manager.download");
        juce::String dlError;
        if (! download (rel.managerUrl, newExe, progress, 0.85f, 0.95f, "Atualizando o Manager...", dlError))
            newExe = juce::File();
    }
    if (! newExe.existsAsFile() && self != exe)
        newExe = self;

    if (newExe.existsAsFile())
    {
        // a running exe can't be overwritten on Windows, but it can be renamed
        const auto old = exe.withFileExtension (".old");
        old.deleteFile();
        if (exe.existsAsFile())
            exe.moveFileTo (old);
        if (! newExe.copyFileTo (exe))
        {
            old.moveFileTo (exe); // roll back
        }
       #if ! JUCE_WINDOWS
        exe.setExecutePermission (true);
       #endif
    }

    // 5. bookkeeping
    report (0.96f, "Finalizando...");
    versionFile().replaceWithText (rel.version);
    writeUninstallEntry (rel.version);
   #if JUCE_WINDOWS
    if (exe.existsAsFile())
    {
        startMenuShortcut().getParentDirectory().createDirectory();
        exe.createShortcut ("Subforge Manager - made by Hazzard", startMenuShortcut());
    }
   #endif
    storeLatestSeen (rel.version);
    temp.deleteRecursively();

    report (1.0f, "Pronto!");
    return true;
}

bool uninstall (juce::String& error)
{
    const auto target = pluginBundle();
    if (target.exists() && ! target.deleteRecursively())
    {
        error = juce::String (juce::CharPointer_UTF8 ("O plugin est\xc3\xa1 em uso. Feche o FL Studio e tente de novo."));
        return false;
    }
    vst3Folder().getChildFile ("Hazzard Bass.vst3").deleteRecursively();

    setAutoCheck (false);
   #if JUCE_WINDOWS
    juce::WindowsRegistry::deleteKey (uninstallKey.dropLastCharacters (1));
    startMenuShortcut().deleteFile();
   #endif
    versionFile().deleteFile();
    UpdateInfo::latestVersionFile().getParentDirectory().deleteRecursively();
    return true;
}

bool getAutoCheck()
{
   #if JUCE_WINDOWS
    return juce::WindowsRegistry::valueExists (runKey + runValue);
   #else
    return false;
   #endif
}

void setAutoCheck (bool enabled)
{
   #if JUCE_WINDOWS
    if (enabled)
    {
        const auto exe = installedExe().existsAsFile() ? installedExe()
                                                       : juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        juce::WindowsRegistry::setValue (runKey + runValue, "\"" + exe.getFullPathName() + "\" --check");
    }
    else
    {
        juce::WindowsRegistry::deleteValue (runKey + runValue);
    }
   #else
    juce::ignoreUnused (enabled);
   #endif
}

void storeLatestSeen (const juce::String& version)
{
    auto f = UpdateInfo::latestVersionFile();
    f.getParentDirectory().createDirectory();
    f.replaceWithText (version);
}

void cleanupOldFiles()
{
    installedExe().withFileExtension (".old").deleteFile();
}

void scheduleSelfRemoval()
{
   #if JUCE_WINDOWS
    const auto self = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    if (! self.isAChildOf (installDir()))
    {
        installDir().deleteRecursively();
        return;
    }
    // wait ~2 s for this process to exit, then delete the folder
    juce::ChildProcess cmd;
    cmd.start ("cmd.exe /c ping 127.0.0.1 -n 3 > nul & rmdir /s /q \"" + installDir().getFullPathName() + "\"", 0);
   #else
    installDir().deleteRecursively();
   #endif
}
} // namespace Updater
