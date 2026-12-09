// Subforge Manager - installs, updates and uninstalls the Subforge plugin.
// made by Hazzard

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "Updater.h"
#include "WinHelpers.h"
#include "../UpdateInfo.h"

namespace
{
    namespace Col
    {
        const juce::Colour bgTop     { 0xff141217 };
        const juce::Colour bgBottom  { 0xff09080b };
        const juce::Colour edge      { 0xff2a2830 };
        const juce::Colour molten1   { 0xffffb347 };
        const juce::Colour molten2   { 0xffff6a1f };
        const juce::Colour molten3   { 0xffd92a1c };
        const juce::Colour text      { 0xfff1edf4 };
        const juce::Colour textDim   { 0xff8c8794 };
        const juce::Colour textFaint { 0xff57535e };
        const juce::Colour ok        { 0xff2ad4a0 };
        const juce::Colour danger    { 0xffff4d4d };
    }

    juce::String utf8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

    juce::Font font (float h, int weight /* 0 regular, 1 semibold, 2 extrabold */, float kern = 0.0f)
    {
        static auto r = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratRegular_ttf,   (size_t) BinaryData::MontserratRegular_ttfSize);
        static auto s = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratSemiBold_ttf,  (size_t) BinaryData::MontserratSemiBold_ttfSize);
        static auto x = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratExtraBold_ttf, (size_t) BinaryData::MontserratExtraBold_ttfSize);
        return juce::Font (juce::FontOptions (weight == 2 ? x : weight == 1 ? s : r).withHeight (h).withKerningFactor (kern));
    }

    juce::ColourGradient molten (juce::Point<float> a, juce::Point<float> b)
    {
        juce::ColourGradient g (Col::molten1, a, Col::molten3, b, false);
        g.addColour (0.5, Col::molten2);
        return g;
    }

    //==========================================================================
    class ManagerLookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        ManagerLookAndFeel()
        {
            setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff17161c));
            setColour (juce::AlertWindow::textColourId, Col::text);
            setColour (juce::AlertWindow::outlineColourId, Col::edge);
            setColour (juce::TextButton::buttonColourId, juce::Colour (0xff24232a));
            setColour (juce::TextButton::textColourOffId, Col::text);
            setColour (juce::ResizableWindow::backgroundColourId, Col::bgBottom);
        }

        juce::Typeface::Ptr getTypefaceForFont (const juce::Font& f) override
        {
            return font (f.getHeight(), f.isBold() ? 1 : 0).getTypefacePtr();
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
        {
            auto r = b.getLocalBounds().toFloat().reduced (1.0f);
            const auto style = b.getProperties()["style"].toString();
            const float cr = r.getHeight() * 0.5f;
            const float a = b.isEnabled() ? 1.0f : 0.35f;

            if (style == "primary")
            {
                for (int i = 1; i <= 3; ++i)
                {
                    g.setColour (Col::molten2.withAlpha ((over ? 0.10f : 0.06f) * a));
                    g.fillRoundedRectangle (r.expanded ((float) i * 2.0f), cr + (float) i * 2.0f);
                }
                g.setGradientFill (molten (r.getTopLeft(), r.getBottomRight()));
                g.setOpacity (a);
                g.fillRoundedRectangle (r, cr);
                g.setOpacity (1.0f);
                g.setColour (juce::Colours::white.withAlpha ((down ? 0.0f : 0.25f) * a));
                g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + cr, r.getRight() - cr);
                if (down)
                {
                    g.setColour (juce::Colours::black.withAlpha (0.15f));
                    g.fillRoundedRectangle (r, cr);
                }
            }
            else
            {
                const auto c = style == "danger" ? Col::danger : Col::textDim;
                g.setColour (juce::Colour (over ? 0xff1f1e24 : 0xff151419).withMultipliedAlpha (a));
                g.fillRoundedRectangle (r, cr);
                g.setColour (c.withAlpha ((over ? 0.9f : 0.5f) * a));
                g.drawRoundedRectangle (r, cr, 1.2f);
            }
        }

        void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
        {
            const auto style = b.getProperties()["style"].toString();
            const float a = b.isEnabled() ? 1.0f : 0.4f;
            g.setColour ((style == "primary" ? juce::Colours::white : style == "danger" ? Col::danger : Col::text).withAlpha (a));
            g.setFont (font (style == "primary" ? 15.0f : 12.5f, 2, 0.1f));
            g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
        }

        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
        {
            auto r = b.getLocalBounds().toFloat();
            auto sw = r.removeFromLeft (40.0f).withSizeKeepingCentre (36.0f, 20.0f);
            const bool on = b.getToggleState();
            if (on) g.setGradientFill (molten (sw.getTopLeft(), sw.getBottomRight()));
            else    g.setColour (juce::Colour (0xff24232a));
            g.fillRoundedRectangle (sw, 10.0f);
            g.setColour (on ? Col::molten1.withAlpha (0.6f) : Col::edge.brighter (over ? 0.3f : 0.0f));
            g.drawRoundedRectangle (sw, 10.0f, 1.0f);
            const auto knob = juce::Rectangle<float> (16.0f, 16.0f).withCentre ({ on ? sw.getRight() - 10.0f : sw.getX() + 10.0f, sw.getCentreY() });
            g.setColour (juce::Colours::white.withAlpha (on ? 1.0f : 0.6f));
            g.fillEllipse (knob);

            g.setColour (Col::text.withAlpha (0.85f));
            g.setFont (font (12.5f, 1));
            g.drawText (b.getButtonText(), r.withTrimmedLeft (8.0f), juce::Justification::centredLeft);
        }

        void drawProgressBar (juce::Graphics& g, juce::ProgressBar&, int w, int h, double progress, const juce::String&) override
        {
            auto r = juce::Rectangle<float> ((float) w, (float) h);
            g.setColour (juce::Colour (0xff08070a));
            g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
            if (progress > 0.0 && progress <= 1.0)
            {
                auto f = r.withWidth (juce::jmax (r.getHeight(), r.getWidth() * (float) progress));
                g.setGradientFill (molten (f.getTopLeft(), f.getTopRight()));
                g.fillRoundedRectangle (f, r.getHeight() * 0.5f);
            }
            g.setColour (juce::Colours::white.withAlpha (0.06f));
            g.drawRoundedRectangle (r.reduced (0.5f), r.getHeight() * 0.5f, 1.0f);
        }
    };

    //==========================================================================
    class Worker : public juce::Thread
    {
    public:
        explicit Worker (std::function<void()> f) : juce::Thread ("SubforgeManagerWorker"), fn (std::move (f)) {}
        ~Worker() override { stopThread (30000); }
        void run() override { fn(); }

    private:
        std::function<void()> fn;
    };

    //==========================================================================
    class MainComponent : public juce::Component
    {
    public:
        enum class State { checking, offline, notInstalled, upToDate, updateAvailable, working, finished, failed };

        MainComponent (bool autoInstall, bool silentCheck)
            : startInstall (autoInstall), silent (silentCheck)
        {
            primary.getProperties().set ("style", "primary");
            secondary.getProperties().set ("style", "danger");
            addAndMakeVisible (primary);
            addAndMakeVisible (secondary);
            addAndMakeVisible (autoCheck);
            addAndMakeVisible (progressBar);
            progressBar.setVisible (false);

            autoCheck.setButtonText (utf8 ("Avisar quando tiver atualiza\xc3\xa7\xc3\xa3o (ao ligar o PC)"));
            autoCheck.setToggleState (Updater::getAutoCheck() || ! Updater::isPluginInstalled(), juce::dontSendNotification);
            autoCheck.onClick = [this] { Updater::setAutoCheck (autoCheck.getToggleState()); };

            primary.onClick   = [this] { onPrimary(); };
            secondary.onClick = [this] { onUninstall(); };

            installed = Updater::installedVersion();
            setSize (560, 440);
            refresh();
            checkForUpdates();
        }

        ~MainComponent() override { worker.reset(); }

        std::function<void (bool)> onSilentResult; // true = show window

        // only used by the screenshot tool (--preview-shot): fakes a state
        void showDemo (const juce::String& installedVer, const juce::String& latestVer, int s, const juce::String& text)
        {
            demo = true;
            demoInstalled = installedVer;
            latest.ok = true;
            latest.version = latestVer;
            setStatus ((State) s, text);
        }

        void paint (juce::Graphics& g) override
        {
            using namespace juce;
            const auto b = getLocalBounds().toFloat();
            g.setGradientFill (ColourGradient (Col::bgTop, 0.0f, 0.0f, Col::bgBottom, 0.0f, b.getHeight(), false));
            g.fillAll();
            g.setGradientFill (ColourGradient (Col::molten2.withAlpha (0.14f), 80.0f, -40.0f,
                                               Colours::transparentBlack, 420.0f, 260.0f, true));
            g.fillRect (b);

            // emblem + wordmark
            const Point<float> ec (50.0f, 48.0f);
            Path hex;
            for (int i = 0; i < 6; ++i)
            {
                const auto p = ec.getPointOnCircumference (20.0f, MathConstants<float>::pi / 3.0f * (float) i);
                if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
            }
            hex.closeSubPath();
            g.setGradientFill (molten (ec.translated (-20.0f, -20.0f), ec.translated (20.0f, 20.0f)));
            g.fillPath (hex);
            Path wave;
            for (int i = 0; i <= 24; ++i)
            {
                const float t = (float) i / 24.0f;
                const Point<float> p (ec.x - 11.0f + 22.0f * t, ec.y + 5.5f * std::sin (t * MathConstants<float>::twoPi));
                if (i == 0) wave.startNewSubPath (p); else wave.lineTo (p);
            }
            g.setColour (Colours::white);
            g.strokePath (wave, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded));

            auto f = font (26.0f, 2, 0.16f);
            const float subW = GlyphArrangement::getStringWidth (f, "SUB");
            g.setFont (f);
            g.setGradientFill (molten ({ 82.0f, 30.0f }, { 82.0f + subW, 60.0f }));
            g.drawText ("SUB", Rectangle<float> (82.0f, 28.0f, subW + 6.0f, 30.0f), Justification::centredLeft);
            g.setColour (Col::text);
            g.setFont (font (26.0f, 0, 0.16f));
            g.drawText ("FORGE", Rectangle<float> (84.0f + subW, 28.0f, 200.0f, 30.0f), Justification::centredLeft);
            g.setColour (Col::textDim);
            g.setFont (font (9.0f, 1, 0.42f));
            g.drawText ("MANAGER", Rectangle<float> (83.0f, 57.0f, 200.0f, 12.0f), Justification::centredLeft);

            // status card
            const auto card = Rectangle<float> (28.0f, 98.0f, b.getWidth() - 56.0f, 150.0f);
            g.setColour (Colour (0xff17161c));
            g.fillRoundedRectangle (card, 14.0f);
            g.setColour (Colours::white.withAlpha (0.06f));
            g.drawRoundedRectangle (card.reduced (0.5f), 14.0f, 1.0f);

            auto row = [&] (float y, const String& label, const String& value, Colour valueColour)
            {
                g.setColour (Col::textDim);
                g.setFont (font (11.0f, 2, 0.14f));
                g.drawText (label, Rectangle<float> (card.getX() + 22.0f, y, 200.0f, 18.0f), Justification::centredLeft);
                g.setColour (valueColour);
                g.setFont (font (15.0f, 1));
                g.drawText (value, Rectangle<float> (card.getX() + 200.0f, y, card.getWidth() - 222.0f, 18.0f), Justification::centredRight);
            };
            row (card.getY() + 22.0f, utf8 ("VERS\xc3\x83O INSTALADA"),
                 installed.isEmpty() ? utf8 ("n\xc3\xa3o instalado") : "v" + installed,
                 installed.isEmpty() ? Col::textDim : Col::text);
            row (card.getY() + 54.0f, utf8 ("\xc3\x9aLTIMA VERS\xc3\x83O"),
                 latest.ok ? "v" + latest.version : (state == State::checking ? "verificando..." : "-"),
                 latest.ok ? Col::text : Col::textDim);

            g.setColour (Colours::white.withAlpha (0.05f));
            g.drawHorizontalLine ((int) (card.getY() + 92.0f), card.getX() + 22.0f, card.getRight() - 22.0f);

            // status pill
            Colour pc = Col::textDim;
            String msg = statusText;
            switch (state)
            {
                case State::upToDate:        pc = Col::ok;      break;
                case State::finished:        pc = Col::ok;      break;
                case State::updateAvailable: pc = Col::molten1; break;
                case State::notInstalled:    pc = Col::molten1; break;
                case State::failed:          pc = Col::danger;  break;
                case State::offline:         pc = Col::danger;  break;
                case State::checking:
                case State::working:         break;
            }
            g.setColour (pc);
            g.fillEllipse (card.getX() + 22.0f, card.getY() + 112.0f, 9.0f, 9.0f);
            g.setColour (Col::text);
            g.setFont (font (13.0f, 1));
            g.drawFittedText (msg, Rectangle<int> ((int) card.getX() + 40, (int) card.getY() + 104, (int) card.getWidth() - 60, 26),
                              Justification::centredLeft, 2);

            // footer
            g.setColour (Col::textFaint);
            g.setFont (font (9.5f, 1, 0.1f));
            g.drawText ("MANAGER v" + Updater::managerVersion(), Rectangle<float> (28.0f, b.getHeight() - 28.0f, 200.0f, 14.0f),
                        Justification::centredLeft);
            auto f1 = font (9.5f, 0, 0.06f), f2 = font (9.5f, 2, 0.06f);
            const float w1 = GlyphArrangement::getStringWidth (f1, "made by "), w2 = GlyphArrangement::getStringWidth (f2, "Hazzard");
            const float sx = b.getWidth() - 28.0f - w1 - w2;
            g.setFont (f1);
            g.drawText ("made by ", Rectangle<float> (sx, b.getHeight() - 28.0f, w1 + 2.0f, 14.0f), Justification::centredLeft);
            g.setColour (Col::molten2.withAlpha (0.75f));
            g.setFont (f2);
            g.drawText ("Hazzard", Rectangle<float> (sx + w1, b.getHeight() - 28.0f, w2 + 4.0f, 14.0f), Justification::centredLeft);
        }

        void resized() override
        {
            const int w = getWidth();
            primary.setBounds (28, 270, w - 56, 52);
            progressBar.setBounds (28, 334, w - 56, 8);
            secondary.setBounds (28, 352, 180, 34);
            autoCheck.setBounds (222, 352, w - 250, 34);
        }

    private:
        void setStatus (State s, const juce::String& text)
        {
            state = s;
            statusText = text;
            refresh();
        }

        void refresh()
        {
            const bool busy = state == State::working || state == State::checking;
            installed = demo ? demoInstalled : Updater::installedVersion();

            juce::String label = "INSTALAR";
            if (installed.isNotEmpty())
                label = (latest.ok && UpdateInfo::compareVersions (installed, latest.version) < 0) ? "ATUALIZAR" : "REINSTALAR";
            primary.setButtonText (label);
            primary.setEnabled (! busy && latest.ok);
            secondary.setButtonText ("DESINSTALAR");
            secondary.setEnabled (! busy && (installed.isNotEmpty() || Updater::isPluginInstalled()));
            progressBar.setVisible (state == State::working);
            repaint();
        }

        void checkForUpdates()
        {
            setStatus (State::checking, utf8 ("Procurando a vers\xc3\xa3o mais nova..."));
            juce::Component::SafePointer<MainComponent> safe (this);
            worker = std::make_unique<Worker> ([safe]
            {
                auto rel = Updater::fetchLatest();
                juce::MessageManager::callAsync ([safe, rel]
                {
                    if (safe != nullptr)
                        safe->onReleaseFetched (rel);
                });
            });
            worker->startThread();
        }

        void onReleaseFetched (const Updater::Release& rel)
        {
            if (demo)
                return;
            latest = rel;
            installed = Updater::installedVersion();

            if (! rel.ok)
                setStatus (State::offline, rel.error);
            else
            {
                Updater::storeLatestSeen (rel.version);
                if (installed.isEmpty())
                    setStatus (State::notInstalled, utf8 ("Pronto para instalar o Subforge no FL Studio."));
                else if (UpdateInfo::compareVersions (installed, rel.version) < 0)
                    setStatus (State::updateAvailable, utf8 ("Atualiza\xc3\xa7\xc3\xa3o dispon\xc3\xadvel! Feche o FL Studio e clique em ATUALIZAR."));
                else
                    setStatus (State::upToDate, utf8 ("Tudo certo: voc\xc3\xaa est\xc3\xa1 com a vers\xc3\xa3o mais nova."));
            }

            if (silent && onSilentResult)
                onSilentResult (state == State::updateAvailable);

            if (startInstall && rel.ok)
            {
                startInstall = false;
                runInstall();
            }
        }

        void onPrimary()
        {
            if (! WinHelpers::isElevated())
            {
                const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
                if (WinHelpers::relaunchElevated (exe.toWideCharPointer(), L"--install"))
                    juce::JUCEApplication::getInstance()->systemRequestedQuit();
                else
                    setStatus (State::failed, utf8 ("\xc3\x89 preciso permitir como administrador para instalar."));
                return;
            }
            runInstall();
        }

        void runInstall()
        {
            setStatus (State::working, "Preparando...");
            progress = 0.0;
            juce::Component::SafePointer<MainComponent> safe (this);
            const auto rel = latest;
            const bool wantAuto = autoCheck.getToggleState();
            worker = std::make_unique<Worker> ([safe, rel, wantAuto]
            {
                juce::String error;
                const bool ok = Updater::install (rel, [safe] (float f, const juce::String& m)
                {
                    juce::MessageManager::callAsync ([safe, f, m]
                    {
                        if (safe != nullptr) { safe->progress = f; safe->statusText = m; safe->repaint(); }
                    });
                }, error);
                if (ok)
                    Updater::setAutoCheck (wantAuto);

                juce::MessageManager::callAsync ([safe, ok, error, rel]
                {
                    if (safe == nullptr) return;
                    if (ok)
                        safe->setStatus (State::finished, "Subforge v" + rel.version
                                         + utf8 (" instalado! Abra o FL Studio e procure \"Subforge\" (F10 > Find plugins, se n\xc3\xa3o aparecer)."));
                    else
                        safe->setStatus (State::failed, error);
                });
            });
            worker->startThread();
        }

        void onUninstall()
        {
            if (! WinHelpers::isElevated())
            {
                const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
                if (WinHelpers::relaunchElevated (exe.toWideCharPointer(), L"--uninstall"))
                    juce::JUCEApplication::getInstance()->systemRequestedQuit();
                else
                    setStatus (State::failed, utf8 ("\xc3\x89 preciso permitir como administrador para desinstalar."));
                return;
            }
            confirmUninstall();
        }

    public:
        void confirmUninstall()
        {
            juce::Component::SafePointer<MainComponent> safe (this);
            juce::AlertWindow::showAsync (
                juce::MessageBoxOptions()
                    .withIconType (juce::MessageBoxIconType::QuestionIcon)
                    .withTitle ("Desinstalar o Subforge?")
                    .withMessage (utf8 ("O plugin e o Subforge Manager ser\xc3\xa3o removidos deste PC.\n"
                                        "Feche o FL Studio antes de continuar."))
                    .withButton ("Desinstalar")
                    .withButton ("Cancelar")
                    .withAssociatedComponent (this),
                [safe] (int result)
                {
                    if (safe == nullptr || result != 1)
                        return;
                    juce::String error;
                    if (Updater::uninstall (error))
                    {
                        safe->setStatus (State::finished, utf8 ("Subforge removido. Pode fechar esta janela."));
                        safe->removedEverything = true;
                    }
                    else
                    {
                        safe->setStatus (State::failed, error);
                    }
                });
        }

        bool removedEverything = false;

    private:
        juce::TextButton primary, secondary;
        juce::ToggleButton autoCheck;
        double progress = 0.0;
        juce::ProgressBar progressBar { progress };

        State state = State::checking;
        juce::String statusText;
        juce::String installed;
        Updater::Release latest;
        bool startInstall, silent;
        bool demo = false;
        juce::String demoInstalled;
        std::unique_ptr<Worker> worker;
    };

    //==========================================================================
    class MainWindow : public juce::DocumentWindow
    {
    public:
        MainWindow (bool autoInstall, bool silentCheck, bool uninstallNow)
            : DocumentWindow ("Subforge Manager", Col::bgBottom, DocumentWindow::closeButton | DocumentWindow::minimiseButton)
        {
            setUsingNativeTitleBar (true);
            auto* content = new MainComponent (autoInstall, silentCheck);
            comp = content;
            setContentOwned (content, true);
            setResizable (false, false);
            centreWithSize (getWidth(), getHeight());

            if (silentCheck)
            {
                // stay hidden unless there is an update to tell the user about
                content->onSilentResult = [this] (bool show)
                {
                    if (show) setVisible (true);
                    else      juce::JUCEApplication::getInstance()->systemRequestedQuit();
                };
            }
            else
            {
                setVisible (true);
            }

            if (uninstallNow)
                juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainComponent> (content)]
                                                 { if (safe != nullptr) safe->confirmUninstall(); });
        }

        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }

        bool removedEverything() const { return comp != nullptr && comp->removedEverything; }

    private:
        juce::Component::SafePointer<MainComponent> comp;
    };
}

//==============================================================================
class SubforgeManagerApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "Subforge Manager"; }
    const juce::String getApplicationVersion() override { return Updater::managerVersion(); }
    bool moreThanOneInstanceAllowed() override          { return true; } // needed: the elevated copy runs while the first one closes

    void initialise (const juce::String& commandLine) override
    {
        juce::LookAndFeel::setDefaultLookAndFeel (&lnf);
        Updater::cleanupOldFiles();

        if (commandLine.contains ("--preview-shot"))
        {
            writePreviewShots (commandLine.fromFirstOccurrenceOf ("--preview-shot", false, false).trim().unquoted());
            quit();
            return;
        }

        const bool install   = commandLine.contains ("--install");
        const bool uninstall = commandLine.contains ("--uninstall");
        const bool check     = commandLine.contains ("--check");

        if (uninstall && ! WinHelpers::isElevated())
        {
            const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
            WinHelpers::relaunchElevated (exe.toWideCharPointer(), L"--uninstall");
            quit();
            return;
        }

        window = std::make_unique<MainWindow> (install, check && ! install && ! uninstall, uninstall);
    }

    void shutdown() override
    {
        const bool removeSelf = window != nullptr && window->removedEverything();
        window.reset();
        if (removeSelf)
            Updater::scheduleSelfRemoval();
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

    void systemRequestedQuit() override { quit(); }

    void anotherInstanceStarted (const juce::String&) override
    {
        if (window != nullptr)
        {
            window->setVisible (true);
            window->toFront (true);
        }
    }

private:
    void writePreviewShots (const juce::String& folder)
    {
        const juce::File dir (folder);
        dir.createDirectory();
        struct Shot { const char* file; const char* inst; const char* lat; int state; juce::String text; };
        const Shot shots[] = {
            { "manager-update.png",  "1.1.0", "1.2.0", 4, utf8 ("Atualiza\xc3\xa7\xc3\xa3o dispon\xc3\xadvel! Feche o FL Studio e clique em ATUALIZAR.") },
            { "manager-install.png", "",      "1.2.0", 2, utf8 ("Pronto para instalar o Subforge no FL Studio.") },
            { "manager-ok.png",      "1.2.0", "1.2.0", 3, utf8 ("Tudo certo: voc\xc3\xaa est\xc3\xa1 com a vers\xc3\xa3o mais nova.") },
        };
        for (const auto& sh : shots)
        {
            MainComponent c (false, true);
            c.showDemo (sh.inst, sh.lat, sh.state, sh.text);
            const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
            juce::FileOutputStream out (dir.getChildFile (sh.file));
            out.setPosition (0); out.truncate();
            juce::PNGImageFormat().writeImageToStream (img, out);
        }
    }

    ManagerLookAndFeel lnf;
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION (SubforgeManagerApp)
