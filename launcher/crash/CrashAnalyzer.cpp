// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */

#include "CrashAnalyzer.h"

#include <QRegularExpression>
#include <QSet>

namespace CrashAnalyzer {
namespace {

QString firstLine(const QString& text, const QRegularExpression& re, QString* cap1 = nullptr)
{
    const auto m = re.match(text);
    if (!m.hasMatch())
        return QString();
    if (cap1 && m.lastCapturedIndex() >= 1)
        *cap1 = m.captured(1);
    // return the full line containing the match
    const int s = text.lastIndexOf('\n', m.capturedStart()) + 1;
    int e = text.indexOf('\n', m.capturedEnd());
    if (e < 0)
        e = text.size();
    return text.mid(s, e - s).trimmed().left(240);
}

using RE = QRegularExpression;
const auto kI = RE::CaseInsensitiveOption;

}  // namespace

QList<Finding> analyze(const QString& text)
{
    QList<Finding> out;
    auto add = [&out](Finding f) { out.append(f); };
    QString cap;

    // Suspect from a crash report ("Suspected Mods: Name (modid)")
    QString suspectedMod;
    {
        const auto m = RE("Suspected Mods?:\\s*\\n?\\s*([^\\n]+)").match(text);
        if (m.hasMatch()) {
            const QString s = m.captured(1).trimmed();
            if (s.compare("None", Qt::CaseInsensitive) != 0 && !s.startsWith("None"))
                suspectedMod = s;
        }
    }

    if (auto ev = firstLine(text, RE("Unsupported (?:major\\.minor|class file) version|UnsupportedClassVersionError|class file version (\\d+)"), &cap); !ev.isEmpty()) {
        QString need;
        const auto m = RE("class file version (\\d+)\\.\\d+").match(text);
        if (m.hasMatch())
            need = QString("Java %1").arg(m.captured(1).toInt() - 44);
        else if (const auto m2 = RE("(?:major\\.minor|major) version (\\d+)").match(text); m2.hasMatch())
            need = QString("Java %1").arg(m2.captured(1).toInt() - 44);
        Finding f;
        f.id = "java-version";
        f.title = "Wrong Java version";
        f.cause = need.isEmpty() ? "A mod or Minecraft needs a newer Java than the one this instance uses."
                                 : QString("Something in this instance needs %1 or newer, but an older Java is selected.").arg(need);
        f.fix = need.isEmpty() ? "Open Settings > Java for this instance and pick a newer Java, or let the launcher download one."
                               : QString("Open the instance's Settings > Java and select %1 (or turn on automatic Java selection).").arg(need);
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("java\\.lang\\.OutOfMemoryError|Could not reserve enough space|GC overhead limit exceeded")); !ev.isEmpty()) {
        Finding f;
        f.id = "out-of-memory";
        const bool reserve = ev.contains("reserve", Qt::CaseInsensitive);
        f.title = reserve ? "Memory setting too high for this computer" : "Out of memory";
        f.cause = reserve ? "The game asked Java for more memory than the system could give it."
                          : "The game ran out of memory while running, often because of many mods or large resource packs.";
        f.fix = reserve ? "Lower the maximum memory in Settings > Java (leave at least 2 GB free for the system). 32-bit Java cannot use more than about 1.5 GB."
                        : "Raise the maximum memory in the instance's Settings > Java (4 to 8 GB is typical for modpacks). Close other heavy programs. Remove unneeded mods or high-resolution packs.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("DuplicateModsFoundException|Duplicate mods? found|Found a duplicate mod|duplicate mod")); !ev.isEmpty()) {
        Finding f;
        f.id = "duplicate-mods";
        f.title = "The same mod is installed twice";
        f.cause = "Two jar files in the mods folder provide the same mod, so the loader stops.";
        f.fix = "Open the Mods page and delete the older copy (look for two files with the same name and different versions).";
        f.evidence = ev;
        add(f);
    }

    {
        const RE dep("(?:Mod|mod)\\s+['\"]?([A-Za-z0-9_\\- ]+?)['\"]?\\s+(?:\\([A-Za-z0-9_\\-]+\\)\\s+)?requires\\s+(?:any\\s+version\\s+of\\s+)?(?:mod\\s+)?['\"]?([A-Za-z0-9_\\-]+)");
        const auto m = dep.match(text);
        if (auto ev = firstLine(text, RE("Missing or unsupported mandatory dependencies|Unmet dependency|requires (?:any version of )?[a-z0-9_\\-]+, which is missing|depends on|Could not find required mod|Missing Mods?:|Incompatible mod set")); !ev.isEmpty() || m.hasMatch()) {
            Finding f;
            f.id = "missing-dependency";
            f.title = "A mod is missing something it needs";
            if (m.hasMatch()) {
                f.suspect = m.captured(1).trimmed();
                f.cause = QString("%1 needs the mod \"%2\", which is missing or the wrong version.").arg(f.suspect, m.captured(2));
                f.evidence = firstLine(text, dep);
            } else {
                f.cause = "At least one mod needs another mod (or a different version of it) that is not installed.";
                f.evidence = ev;
            }
            f.fix = "Install the mod it names (matching your Minecraft version and loader), or remove the mod that needs it. Fabric API and Forge-era libraries are common ones.";
            add(f);
        }
    }

    {
        QString mixinMod;
        if (auto ev = firstLine(text, RE("Mixin apply failed|MixinApplyError|InvalidMixinException|MixinTransformerError|Mixin transformation of [^\\n]+ failed|Critical injection failure"), &cap); !ev.isEmpty()) {
            const auto m = RE("([A-Za-z0-9_\\-]+)\\.mixins?\\.json").match(text);
            if (m.hasMatch())
                mixinMod = m.captured(1);
            Finding f;
            f.id = "mixin-failure";
            f.title = "Two mods are clashing (Mixin error)";
            f.suspect = mixinMod;
            f.cause = mixinMod.isEmpty() ? "A mod tried to change game code that another mod or the game version had already changed."
                                         : QString("A mod's patch (\"%1\" mixin config) does not fit this game version or conflicts with another mod.").arg(mixinMod);
            f.fix = "Update the mod named above and its neighbours to versions made for this Minecraft version. If it started after adding a mod, remove that newest mod.";
            f.evidence = ev;
            add(f);
        }
    }

    if (auto ev = firstLine(text, RE("NoSuchMethodError|NoSuchFieldError|NoClassDefFoundError|ClassNotFoundException|AbstractMethodError|IncompatibleClassChangeError"), &cap); !ev.isEmpty()) {
        Finding f;
        f.id = "mod-incompatible";
        f.title = "Mod versions do not match";
        f.cause = "A mod called code that does not exist in the version of the game or library it found. This usually means a mod built for a different Minecraft version or loader.";
        const auto m = RE("(?:NoClassDefFoundError|ClassNotFoundException)[:\\s]+([A-Za-z0-9_./$]+)").match(text);
        if (m.hasMatch()) {
            const QString cls = m.captured(1).replace('/', '.');
            if (!cls.startsWith("net.minecraft") && !cls.startsWith("java.")) {
                const QStringList parts = cls.split('.');
                f.suspect = parts.size() > 3 ? parts[2] : (parts.size() > 1 ? parts[1] : parts.value(0));
            }
        }
        if (f.suspect.isEmpty() && !suspectedMod.isEmpty())
            f.suspect = suspectedMod;
        f.fix = "Check every mod is made for the same Minecraft version and loader (Fabric, Forge, NeoForge, Quilt). Update the suspect and the mods that depend on it.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("EXCEPTION_ACCESS_VIOLATION|SIGSEGV|# Problematic frame|A fatal error has been detected by the Java Runtime")); !ev.isEmpty()) {
        Finding f;
        f.id = "native-crash";
        QString lib;
        const auto m = RE("#\\s*C\\s+\\[([^+\\]\\s]+)").match(text);
        if (m.hasMatch())
            lib = m.captured(1);
        const QString low = lib.toLower();
        const bool gpu = low.contains("nvoglv") || low.contains("atio") || low.contains("amdxx") || low.contains("ig9") || low.contains("ig7") || low.contains("igd") || low.contains("nvidia") || low.contains("libgl") || low.contains("dri") || low.contains("opengl");
        f.title = gpu ? "Graphics driver crash" : "Java crashed natively";
        f.suspect = lib;
        f.cause = gpu ? QString("The graphics driver (%1) crashed the game. This is usually an old or broken driver, or a mod or shader that pushes it too far.").arg(lib)
                      : "The Java process itself crashed, not just the game. Causes include a bad native library (shown above), broken drivers or faulty RAM.";
        f.fix = gpu ? "Update your graphics driver from the GPU maker's site. Turn off shaders and try again. Try lowering render distance."
                    : "Update Java and your graphics driver. Remove recently added mods that use native code (voice chat, performance mods) and try again.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("GLFW error 65543|GLFW error 65542|WGL: The driver does not appear to support OpenGL|GLX: Failed to create context|OpenGL 3\\.2 is required|Pixel format not accelerated|GL_INVALID_OPERATION"), &cap); !ev.isEmpty()) {
        Finding f;
        f.id = "opengl";
        f.title = "Graphics (OpenGL) problem";
        f.cause = "The game could not start OpenGL. The driver is missing, too old, or Windows/Linux is using a basic software renderer.";
        f.fix = "Install your GPU's own driver. On laptops with two GPUs, run the launcher on the dedicated GPU. In a virtual machine or remote session, OpenGL may not work.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("Address already in use|Failed to bind to port|BindException")); !ev.isEmpty()) {
        Finding f;
        f.id = "port-in-use";
        f.title = "Server port already in use";
        f.cause = "Another program (or another copy of the server) is already using the port.";
        f.fix = "Close the other server, or change the port in server.properties.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("No space left on device|There is not enough space on the disk|Not enough space")); !ev.isEmpty()) {
        Finding f;
        f.id = "disk-full";
        f.title = "Disk is full";
        f.cause = "The drive that holds this instance has no free space left.";
        f.fix = "Free up space or move the instance to another drive. Old snapshots and backups are safe to remove.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("PKIX path building failed|SSLHandshakeException|unable to find valid certification path")); !ev.isEmpty()) {
        Finding f;
        f.id = "ssl";
        f.title = "Secure connection failed";
        f.cause = "Java does not trust the server's certificate. This happens on old Java builds, or when a proxy or antivirus intercepts HTTPS.";
        f.fix = "Update Java, and pause HTTPS scanning in antivirus software. Check the system clock is correct.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("Unrecognized (?:VM )?option|Unrecognized option|Could not create the Java Virtual Machine|Invalid maximum heap size")); !ev.isEmpty()) {
        Finding f;
        f.id = "jvm-args";
        f.title = "Bad Java arguments";
        f.cause = "A Java argument is not supported by this Java version, or the memory values are invalid.";
        f.fix = "Open Settings > Java > Java arguments and clear custom flags, or pick the Java version those flags were written for.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("Ticking (?:entity|block entity)|Exception in server tick loop|Exception ticking world")); !ev.isEmpty()) {
        Finding f;
        f.id = "tick-crash";
        f.title = "Crash while the world was running";
        const auto m = RE("Entity Type:\\s*([^\\n(]+)").match(text);
        const auto b = RE("Block entity type:\\s*([^\\n(]+)").match(text);
        QString what = m.hasMatch() ? m.captured(1).trimmed() : (b.hasMatch() ? b.captured(1).trimmed() : QString());
        f.suspect = what;
        f.cause = what.isEmpty() ? "Something in the world (an entity or block) crashed while updating."
                                 : QString("The game crashed while updating \"%1\".").arg(what);
        f.fix = "Back up the world, then load it without the mod that adds this entity or block, or remove the item with an NBT editor. Updating the mod that adds it often fixes this.";
        f.evidence = ev;
        add(f);
    }

    if (auto ev = firstLine(text, RE("Mod loading issue for:?|Failed to load mod|Error loading mod|ModLoadingException|LoadingFailedException"), &cap); !ev.isEmpty()) {
        const bool already = !out.isEmpty() && (out.last().id == "missing-dependency");
        if (!already) {
            Finding f;
            f.id = "mod-load-failure";
            f.title = "A mod failed to load";
            const auto m = RE("(?:Mod loading issue for|Failed to load mod|Error loading mod)[:\\s]+['\"]?([A-Za-z0-9_\\-]+)").match(text);
            if (m.hasMatch())
                f.suspect = m.captured(1);
            else if (!suspectedMod.isEmpty())
                f.suspect = suspectedMod;
            f.cause = "The loader stopped while loading a mod. The line below usually says why.";
            f.fix = "Update or remove the suspect mod. Make sure it matches your Minecraft version and loader.";
            f.evidence = ev;
            add(f);
        }
    }

    // Generic fallback with a suspect from the crash report
    if (out.isEmpty() && (text.contains("---- Minecraft Crash Report ----") || text.contains("Exception in thread"))) {
        Finding f;
        f.id = "unknown-crash";
        f.title = "The game crashed";
        f.suspect = suspectedMod;
        const auto d = RE("Description:\\s*([^\\n]+)").match(text);
        f.cause = d.hasMatch() ? QString("The crash report says: %1.").arg(d.captured(1).trimmed()) : "No known cause matched this crash.";
        f.fix = f.suspect.isEmpty() ? "Look at the first \"Caused by\" line in the crash report. Try removing the most recently added mod."
                                    : QString("The report points at %1. Update or remove it and try again.").arg(f.suspect);
        f.evidence = firstLine(text, RE("Caused by:[^\\n]*|Exception in thread[^\\n]*"));
        f.severity = Severity::Warning;
        add(f);
    }
    return out;
}

QList<Finding> analyzeAll(const QStringList& texts)
{
    QList<Finding> out;
    QSet<QString> seen;
    for (const auto& t : texts) {
        for (const auto& f : analyze(t)) {
            if (seen.contains(f.id))
                continue;
            seen.insert(f.id);
            out.append(f);
        }
    }
    return out;
}

QString toPlainText(const QList<Finding>& findings)
{
    if (findings.isEmpty())
        return QStringLiteral("No known problems found in these logs.");
    QStringList parts;
    for (const auto& f : findings) {
        QString s = f.title + "\n";
        if (!f.suspect.isEmpty())
            s += "Suspect: " + f.suspect + "\n";
        s += "Cause: " + f.cause + "\nFix: " + f.fix;
        if (!f.evidence.isEmpty())
            s += "\nLog line: " + f.evidence;
        parts << s;
    }
    return parts.join("\n\n");
}

}  // namespace CrashAnalyzer
