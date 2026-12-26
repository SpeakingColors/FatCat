// What the Linux installer does, without any window (Main.cpp shows it). Everything goes in the home folder: no password.
#pragma once
#include <juce_core/juce_core.h>
#include <sys/stat.h>

namespace s87
{
using juce::File; using juce::String; using juce::StringArray;

struct Setup
{
    // layout of the file: program, zip, 8 byte zip length (little endian), "S87SETUP"
    static constexpr int kFoot = 16;
    juce::MemoryBlock zipData; juce::int64 stubSize = 0; File self;
    juce::var info; std::unique_ptr<juce::MemoryInputStream> zs; std::unique_ptr<juce::ZipFile> zip;

    bool load(const File& exe)
    {
        self = exe; juce::FileInputStream in(exe);
        if (! in.openedOk() || in.getTotalLength() < kFoot) return false;
        const auto total = in.getTotalLength(); char magic[9] = {};
        in.setPosition(total - kFoot); const auto len = in.readInt64(); in.read(magic, 8);
        if (String(magic) != "S87SETUP" || len <= 0 || len > total - kFoot) return false;
        stubSize = total - kFoot - len; in.setPosition(stubSize);
        if ((juce::int64) in.readIntoMemoryBlock(zipData, (ssize_t) len) != len) return false;
        zs = std::make_unique<juce::MemoryInputStream>(zipData, false); zip = std::make_unique<juce::ZipFile>(*zs);
        info = juce::JSON::parse(text("setup.json"));
        return name().isNotEmpty() && slug().isNotEmpty();
    }
    String text(const String& entry) const { juce::MemoryBlock b = bytes(entry); return b.toString(); }
    juce::MemoryBlock bytes(const String& entry) const
    {
        juce::MemoryBlock b; const int i = zip->getIndexOfFileName(entry);
        if (i >= 0) if (std::unique_ptr<juce::InputStream> s { zip->createStreamForEntry(i) }) s->readIntoMemoryBlock(b);
        return b;
    }
    bool has(const String& entry) const { return zip->getIndexOfFileName(entry) >= 0; }

    String name() const { return info["name"].toString(); }
    String slug() const { return info["slug"].toString(); }
    String version() const { return info["version"].toString(); }
    bool canInstall() const { return (bool) info["payload"]; }

    static File home() { return File::getSpecialLocation(File::userHomeDirectory); }
    static File xdg(const char* var, const char* def) { const auto v = juce::SystemStats::getEnvironmentVariable(var, {}); return File::isAbsolutePath(v) ? File(v) : home().getChildFile(def); }
    static File dataHome() { return xdg("XDG_DATA_HOME", ".local/share"); }
    static File vst3Dir() { return home().getChildFile(".vst3"); }
    File bundle() const { return vst3Dir().getChildFile(name() + ".vst3"); }
    /** Other plugins that belong to the product, "vst3/Name FX.vst3" or "clap/Name.clap", and where each one goes. */
    StringArray also() const { StringArray l; if (auto* a = info["also"].getArray()) for (auto& v : *a) if (! v.toString().contains("..")) l.add(v.toString()); return l; }
    static File alsoFile(const String& a) { return home().getChildFile(a.startsWith("clap/") ? ".clap" : ".vst3").getChildFile(a.fromFirstOccurrenceOf("/", false, false)); }
    File appDir() const { return dataHome().getChildFile("Studio 87").getChildFile(name()); }
    File app() const { return appDir().getChildFile(name()); }
    File manual() const { return appDir().getChildFile(name() + " manual.pdf"); }
    File remover() const { return appDir().getChildFile("Remove " + name()); }
    File desktop() const { return dataHome().getChildFile("applications/studio87-" + slug() + ".desktop"); }
    File icon() const { return dataHome().getChildFile("icons/hicolor/256x256/apps/studio87-" + slug() + ".png"); }
    File presets() const { return home().getChildFile(".config/Studio 87").getChildFile(name()); }

    bool installed() const { return bundle().exists() || appDir().exists() || flatpakExtensionInstalled(); }
    String installedVersion() const
    {
        const auto v = juce::JSON::parse(bundle().getChildFile("Contents/Resources/moduleinfo.json").loadFileAsString());
        return v["Version"].toString();
    }

    // ---- DAWs installed as a Flatpak look for plugins in a Flatpak extension
    static juce::Array<File> flatpakRoots() { return { dataHome().getChildFile("flatpak"), File(juce::SystemStats::getEnvironmentVariable("S87_FLATPAK_SYSTEM", "/var/lib/flatpak")) }; }
    /** Names of the Flatpak DAWs that load plugin extensions of this runtime version. */
    static StringArray flatpakDaws(const String& runtime)
    {
        StringArray out;
        for (auto& r : flatpakRoots())
            for (auto& a : r.getChildFile("app").findChildFiles(File::findDirectories, false))
            {
                StringArray l; l.addLines(a.getChildFile("current/active/metadata").loadFileAsString()); bool in = false;
                for (auto& s : l)
                {
                    if (s.startsWithChar('[')) in = s.trim() == "[Extension org.freedesktop.LinuxAudio.Plugins]";
                    else if (in && (s.startsWith("version=") || s.startsWith("versions=")))
                        if (StringArray::fromTokens(s.fromFirstOccurrenceOf("=", false, false).trim(), ";", {}).contains(runtime)) out.addIfNotAlreadyThere(a.getFileName());
                }
            }
        return out;
    }
    String extId() const { return info["flatpak_id"].toString(); }
    bool flatpakExtensionInstalled() const { return extId().isNotEmpty() && flatpakRoots()[0].getChildFile("runtime").getChildFile(extId()).isDirectory(); }
    static String run(const StringArray& cmd, int& code)
    {
        juce::ChildProcess p; code = -1; if (! p.start(cmd)) return "could not start " + cmd[0];
        const auto t = p.readAllProcessOutput(); p.waitForProcessToFinish(180000); code = (int) p.getExitCode(); return t;
    }

    // ---- file helpers
    static bool makeExecutable(const File& f) { return chmod(f.getFullPathName().toRawUTF8(), 0755) == 0; }
    juce::Result write(const String& entry, const File& to, bool exec = false) const
    {
        const auto b = bytes(entry); if (b.isEmpty()) return juce::Result::fail("this installer is damaged (" + entry + "), please download it again");
        if (! to.getParentDirectory().createDirectory()) return juce::Result::fail("cannot write in " + to.getParentDirectory().getFullPathName());
        // written next to the target, then renamed: a program that is running or a full disk never leaves half a file
        const File tmp = to.getSiblingFile(to.getFileName() + ".new"); tmp.deleteFile();
        if (! tmp.replaceWithData(b.getData(), b.getSize())) { tmp.deleteFile(); return juce::Result::fail("cannot write " + to.getFullPathName() + " (disk full?)"); }
        if (exec) makeExecutable(tmp);
        if (! tmp.moveFileTo(to)) { tmp.deleteFile(); return juce::Result::fail("cannot replace " + to.getFullPathName()); }
        return juce::Result::ok();
    }

    std::function<void(String)> step = [](String) {};
    String note;      // something worth telling after a successful install

    juce::Result install()
    {
        note = {}; step("Copying the plugin");
        const File tmp = vst3Dir().getChildFile("." + name() + ".installing"); tmp.deleteRecursively();
        const String pre = "vst3/"; int files = 0;
        for (int i = 0; i < zip->getNumEntries(); ++i)
        {
            const auto e = zip->getEntry(i)->filename;
            if (! e.startsWith(pre) || e.endsWithChar('/') || e.contains("..")) continue;
            const auto r = write(e, tmp.getChildFile(e.substring(pre.length())), e.endsWith(".so")); ++files;
            if (r.failed()) { tmp.deleteRecursively(); return r; }
        }
        if (files == 0) return juce::Result::fail("this installer is damaged, please download it again");
        const File old = vst3Dir().getChildFile("." + name() + ".old"); old.deleteRecursively();
        if (bundle().exists() && ! bundle().moveFileTo(old)) { tmp.deleteRecursively(); return juce::Result::fail("cannot replace " + bundle().getFullPathName()); }
        if (! tmp.moveFileTo(bundle())) { old.moveFileTo(bundle()); tmp.deleteRecursively(); return juce::Result::fail("cannot write " + bundle().getFullPathName()); }
        old.deleteRecursively();
        for (auto& a : also())
        {
            const auto to = alsoFile(a); to.deleteRecursively(); const String p = "also/" + a;
            for (int i = 0; i < zip->getNumEntries(); ++i)
            {
                const auto e = zip->getEntry(i)->filename; if (e.endsWithChar('/') || e.contains("..") || ! (e == p || e.startsWith(p + "/"))) continue;
                const auto r = write(e, e == p ? to : to.getChildFile(e.substring(p.length() + 1)), e.endsWith(".so") || e.endsWith(".clap")); if (r.failed()) return r;
            }
            if (! to.exists()) return juce::Result::fail("this installer is damaged (" + a + "), please download it again");
        }
        if (auto* r = info["replaces"].getArray()) for (auto& v : *r) if (v.toString().endsWith(".vst3")) vst3Dir().getChildFile(File::createLegalFileName(v.toString())).deleteRecursively();

        step("Adding it to your application menu");
        for (auto r : { write("app", app(), true), write("manual.pdf", manual()), write("icon.png", icon()) }) if (r.failed()) return r;
        const auto r = writeRemover(); if (r.failed()) return r;
        const auto q = [](const File& f) { return "\"" + f.getFullPathName().replace("%", "%%") + "\""; };
        String d; d << "[Desktop Entry]\nType=Application\nName=" << name() << "\nComment=" << info["comment"].toString() << "\nExec=" << q(app()) << "\nIcon=" << icon().getFullPathName()
          << "\nCategories=AudioVideo;Audio;\nStartupWMClass=" << name() << "\nActions=manual;remove;\n\n[Desktop Action manual]\nName=Open the manual\nExec=xdg-open " << q(manual())
          << "\n\n[Desktop Action remove]\nName=Remove " << name() << "\nExec=" << q(remover()) << "\n";
        desktop().getParentDirectory().createDirectory(); if (! desktop().replaceWithText(d, false, false, "\n")) return juce::Result::fail("cannot write " + desktop().getFullPathName());

        const auto runtime = info["flatpak_runtime"].toString(); const auto daws = flatpakDaws(runtime);
        if (has("extension.flatpak") && ! daws.isEmpty())
        {
            step("Adding it to " + daws.joinIntoString(", "));
            const File fp = File::getSpecialLocation(File::tempDirectory).getNonexistentChildFile("s87-" + slug(), ".flatpak");
            const auto w = write("extension.flatpak", fp); if (w.failed()) return w;
            int code; const auto out = run({ "flatpak", "install", "--user", "-y", "--noninteractive", "--reinstall", "--bundle", fp.getFullPathName() }, code); fp.deleteFile();
            if (code != 0) note = "Your Flatpak DAW (" + daws.joinIntoString(", ") + ") could not be prepared: " + out.trim().getLastCharacters(160);
        }
        return juce::Result::ok();
    }

    /** The installer without the plugin in it, kept in the program's folder: that is the uninstaller. */
    juce::Result writeRemover() const
    {
        auto j = info.clone(); j.getDynamicObject()->setProperty("payload", false);
        juce::ZipFile::Builder b; const auto js = juce::JSON::toString(j); const auto ic = bytes("icon.png");
        b.addEntry(std::make_unique<juce::MemoryInputStream>(js.toRawUTF8(), js.getNumBytesAsUTF8(), true), 9, "setup.json", {});
        b.addEntry(std::make_unique<juce::MemoryInputStream>(ic, true), 0, "icon.png", {});
        juce::MemoryOutputStream z; b.writeToStream(z, nullptr);
        juce::FileInputStream in(self); const File tmp = remover().getSiblingFile(".remover.new"); tmp.deleteFile(); tmp.getParentDirectory().createDirectory();
        { juce::FileOutputStream o(tmp); if (! o.openedOk()) return juce::Result::fail("cannot write in " + tmp.getParentDirectory().getFullPathName());
          o.writeFromInputStream(in, stubSize); o.write(z.getData(), z.getDataSize()); o.writeInt64((juce::int64) z.getDataSize()); o.write("S87SETUP", 8); o.flush();
          if (o.getStatus().failed()) { tmp.deleteFile(); return o.getStatus(); } }
        makeExecutable(tmp); return tmp.moveFileTo(remover()) ? juce::Result::ok() : juce::Result::fail("cannot write " + remover().getFullPathName());
    }

    juce::Result remove(bool alsoPresets)
    {
        step("Removing " + name()); bool ok = bundle().deleteRecursively();
        for (auto& a : also()) ok = alsoFile(a).deleteRecursively() && ok;
        if (flatpakExtensionInstalled()) { int code; const auto out = run({ "flatpak", "uninstall", "--user", "-y", "--noninteractive", extId() }, code); if (code != 0) return juce::Result::fail(out.trim().getLastCharacters(200)); }
        ok = desktop().deleteFile() && ok; ok = icon().deleteFile() && ok; ok = appDir().deleteRecursively() && ok;
        home().getChildFile(".config/" + name() + ".settings").deleteFile();      // audio device choice of the standalone app
        if (alsoPresets) ok = presets().deleteRecursively() && ok;
        for (auto f : { appDir().getParentDirectory(), presets().getParentDirectory() }) if (f.isDirectory() && f.getNumberOfChildFiles(File::findFilesAndDirectories) == 0) f.deleteFile();
        return ok ? juce::Result::ok() : juce::Result::fail("some files could not be deleted");
    }
};
}
