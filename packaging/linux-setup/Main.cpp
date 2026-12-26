// Double click installer for Linux: a small window with Install (or Update) and Remove.
// Without a window, for scripts and tests: --install | --remove [--presets]
#include <juce_gui_basics/juce_gui_basics.h>
#include "Setup.h"
#include <iostream>

namespace
{
const juce::Colour bg0 { 0xff1f2126 }, bg1 { 0xff111216 }, ink { 0xfff4f5f7 }, dim { 0xffa9adb8 }, mint { 0xff02ebba }, pink { 0xffff1383 };

struct Look : juce::LookAndFeel_V4
{
    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return juce::Font(juce::FontOptions(juce::jmin(19.f, (float) h * .42f), juce::Font::bold)); }
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool hi, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(1.f); g.setColour(down ? c.darker(.2f) : hi ? c.brighter(.15f) : c); g.fillRoundedRectangle(r, 9.f);
        g.setColour(juce::Colours::white.withAlpha(b.hasKeyboardFocus(true) ? .7f : .14f)); g.drawRoundedRectangle(r, 9.f, 1.2f);
    }
};

class Panel : public juce::Component, private juce::Thread
{
public:
    explicit Panel(s87::Setup& s) : Thread("setup"), setup(s)
    {
        const auto png = s.bytes("icon.png"); icon = juce::ImageFileFormat::loadFrom(png.getData(), png.getSize());
        for (auto* b : { &main, &second, &close }) { addAndMakeVisible(*b); b->setLookAndFeel(&look); }
        addChildComponent(presets); presets.setButtonText("Also delete my saved presets"); presets.setColour(juce::ToggleButton::textColourId, ink); presets.setColour(juce::ToggleButton::tickColourId, mint); presets.setColour(juce::ToggleButton::tickDisabledColourId, dim);
        close.setButtonText("Close"); close.onClick = [] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); };
        setup.step = [this](juce::String t) { juce::MessageManager::callAsync([p = juce::Component::SafePointer<Panel>(this), t] { if (p) { p->say(t + "...", {}, dim); } }); };
        setSize(560, 400); home();
    }
    ~Panel() override { stopThread(200000); for (auto* b : { &main, &second, &close }) b->setLookAndFeel(nullptr); }
    bool busy() const { return isThreadRunning(); }

    void home()
    {
        const bool there = setup.installed(); const auto was = setup.installedVersion();
        if (! setup.canInstall()) { askRemove(); return; }
        say(there ? (was.isNotEmpty() && was != setup.version() ? "Version " + was + " is installed." : "It is already installed.") : juce::String("Ready to install."),
            "Installs the VST3 for your DAW, the app and the manual. No password, no internet needed.", ink);
        button(main, there ? (was == setup.version() ? "Install again" : "Update to " + setup.version()) : "Install", mint, [this] { go(false); });
        button(second, "Remove", juce::Colour(0xff33363f), [this] { askRemove(); }); second.setVisible(there); presets.setVisible(false); resized();
    }
    void askRemove()
    {
        const bool has = setup.presets().isDirectory();
        say("Remove " + setup.name() + "?", has ? "Your saved presets stay, unless you tick the box." : "It removes the plugin, the app and the manual.", ink);
        presets.setVisible(has); presets.setToggleState(false, juce::dontSendNotification);
        button(main, "Remove", pink, [this] { go(true); });
        button(second, "Back", juce::Colour(0xff33363f), [this] { home(); }); second.setVisible(setup.canInstall()); resized();
    }
    void paint(juce::Graphics& g) override
    {
        g.setGradientFill({ bg0, 0, 0, bg1, 0, (float) getHeight(), false }); g.fillAll();
        g.drawImage(icon, { 40.f, 36.f, 104.f, 104.f }, juce::RectanglePlacement::centred);
        g.setColour(ink); g.setFont(juce::FontOptions(38.f, juce::Font::bold)); g.drawText(setup.name(), 164, 46, 360, 44, juce::Justification::left);
        g.setColour(dim); g.setFont(juce::FontOptions(18.f)); g.drawText("Version " + setup.version() + "   Studio 87", 164, 94, 360, 26, juce::Justification::left);
        g.setColour(headCol); g.setFont(juce::FontOptions(23.f, juce::Font::bold)); g.drawFittedText(head, 40, 164, 480, 34, juce::Justification::left, 1);
        g.setColour(dim); g.setFont(juce::FontOptions(17.f)); g.drawFittedText(body, 40, 200, 480, 70, juce::Justification::topLeft, 3, 1.f);
    }
    void resized() override
    {
        presets.setBounds(36, 262, 400, 28); const int y = 318;
        main.setBounds(40, y, second.isVisible() ? 230 : 330, 50); second.setBounds(280, y, 110, 50); close.setBounds(second.isVisible() ? 400 : 380, y, second.isVisible() ? 120 : 140, 50);
    }

private:
    void button(juce::TextButton& b, const juce::String& t, juce::Colour c, std::function<void()> f)
    {
        b.setButtonText(t); b.setColour(juce::TextButton::buttonColourId, c); b.setColour(juce::TextButton::textColourOffId, c.getPerceivedBrightness() > .55f ? juce::Colour(0xff101114) : ink); b.setVisible(true); b.setEnabled(true); b.onClick = std::move(f);
    }
    void say(const juce::String& h, const juce::String& b, juce::Colour c) { head = h; body = b; headCol = c; repaint(); }
    void go(bool rem) { if (isThreadRunning()) return; removing = rem; alsoPresets = presets.getToggleState(); presets.setVisible(false); for (auto* b : { &main, &second, &close }) b->setEnabled(false); startThread(); }
    void run() override
    {
        const auto r = removing ? setup.remove(alsoPresets) : setup.install();
        juce::MessageManager::callAsync([p = juce::Component::SafePointer<Panel>(this), r] { if (p) p->done(r); });
    }
    void done(const juce::Result& r)
    {
        waitForThreadToExit(2000); close.setEnabled(true); second.setVisible(false);
        if (r.failed()) { say("That did not work.", r.getErrorMessage(), pink); button(main, "Try again", mint, [this, rem = removing] { go(rem); }); }
        else if (removing) { say(setup.name() + " is removed.", {}, mint); main.setVisible(false); }
        else { say("Done.", setup.note.isNotEmpty() ? setup.note : "Open your DAW: " + setup.name() + " is in its VST3 list. If the DAW was open, restart it or rescan plugins.", mint);
               button(main, "Open " + setup.name(), mint, [this] { juce::Process::openDocument(setup.app().getFullPathName(), {}); }); }
        resized(); repaint();
    }

    s87::Setup& setup; Look look; juce::Image icon; juce::TextButton main, second, close; juce::ToggleButton presets;
    juce::String head, body; juce::Colour headCol = ink; bool removing = false, alsoPresets = false;
};

struct Window : juce::DocumentWindow
{
    Window(s87::Setup& s, const juce::String& t) : DocumentWindow(t, bg1, closeButton | minimiseButton)
    {
        setUsingNativeTitleBar(true); auto* p = new Panel(s); setContentOwned(p, true); const auto png = s.bytes("icon.png"); setIcon(juce::ImageFileFormat::loadFrom(png.getData(), png.getSize()));
        if (auto* peer = getPeer()) peer->setIcon(juce::ImageFileFormat::loadFrom(png.getData(), png.getSize()));
        setResizable(false, false); centreWithSize(getWidth(), getHeight()); setVisible(true);
    }
    void closeButtonPressed() override { if (! static_cast<Panel*>(getContentComponent())->busy()) juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
};

struct App : juce::JUCEApplication
{
    const juce::String getApplicationName() override { return "Studio 87 Setup"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise(const juce::String& line) override
    {
        const bool ok = setup.load(juce::File::getSpecialLocation(juce::File::currentExecutableFile)); const auto args = juce::StringArray::fromTokens(line, true);
        if (args.contains("--install") || args.contains("--remove"))
        {
            const auto r = ! ok ? juce::Result::fail("damaged installer") : args.contains("--install") ? setup.install() : setup.remove(args.contains("--presets"));
            std::cout << (r.failed() ? "failed: " + r.getErrorMessage() : juce::String("done")) << (setup.note.isNotEmpty() ? "\nnote: " + setup.note : juce::String()) << std::endl;
            setApplicationReturnValue(r.failed() || setup.note.isNotEmpty() ? 1 : 0); quit(); return;
        }
        if (! ok) { juce::AlertWindow::showAsync(juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::WarningIcon).withTitle("Damaged file").withMessage("This installer is incomplete. Please download it again.").withButton("OK"), [](int) { juce::JUCEApplication::quit(); }); return; }
        win = std::make_unique<Window>(setup, setup.name() + " Setup");
    }
    void shutdown() override { win.reset(); }
    s87::Setup setup; std::unique_ptr<Window> win;
};
}
START_JUCE_APPLICATION(App)
