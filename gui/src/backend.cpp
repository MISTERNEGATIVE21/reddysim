#include "backend.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextStream>
#include <algorithm>

Backend::Backend(bool autoOpenDefault, QObject *parent) : QObject(parent) {
    loadTheme();

    // Default to workspace examples, or bundled share/reddysim/examples when installed
    const QString cwd = QDir::currentPath();
    const QString shareDir = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/reddysim");
    if (QDir(cwd + QStringLiteral("/examples")).exists()) {
        m_workspaceDir = cwd;
    } else if (QDir(shareDir + QStringLiteral("/examples")).exists()) {
        m_workspaceDir = QDir(shareDir).absolutePath();
    } else if (QDir(QStringLiteral("/home/mister/reddysim/examples")).exists()) {
        m_workspaceDir = QStringLiteral("/home/mister/reddysim");
    } else {
        m_workspaceDir = cwd;
    }

    m_tempVcdPath = QDir::tempPath() + QStringLiteral("/reddysim_gui_live.vcd");
    rescanFiles();

    if (autoOpenDefault) {
        for (const auto &e : m_allFiles) {
            if (e.label.contains(QStringLiteral("fsm_moore1011.v"))) {
                selectFile(e.path);
                break;
            }
        }
        if (m_selectedPath.isEmpty() && !m_allFiles.isEmpty())
            selectFile(m_allFiles.first().path);
        if (!m_selectedPath.isEmpty() && m_selectedKind == QLatin1String("rtl"))
            runWaveAction();
    }
}

void Backend::loadTheme() {
    const QString home = QDir::homePath();
    const QString themePath = home + QStringLiteral("/.local/state/omarchy/current/theme/colors.toml");
    QFile f(themePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    QHash<QString, QString> colors;
    QTextStream in(&f);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        qsizetype eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0)
            continue;
        QString key = line.left(eq).trimmed();
        QString val = line.mid(eq + 1).trimmed();
        qsizetype hashComment = val.indexOf(QLatin1Char(' '));
        if (hashComment > 0 && val.contains(QLatin1Char('#'))) {
            // Keep quoted value clean
            if (val.startsWith(QLatin1Char('"'))) {
                qsizetype endq = val.indexOf(QLatin1Char('"'), 1);
                if (endq > 1) val = val.mid(1, endq - 1);
            }
        }
        val.remove(QLatin1Char('"')).remove(QLatin1Char('\''));
        if (val.startsWith(QLatin1Char('#')) && val.size() >= 7)
            colors.insert(key, val.left(7));
    }

    if (colors.contains(QStringLiteral("background")))
        m_bg = colors.value(QStringLiteral("background"));
    if (colors.contains(QStringLiteral("foreground")))
        m_fg = colors.value(QStringLiteral("foreground"));
    if (colors.contains(QStringLiteral("selection_background")))
        m_selection = colors.value(QStringLiteral("selection_background"));

    QColor bg(m_bg);
    m_isLight = bg.lightnessF() > 0.55;
    m_panel = m_isLight ? bg.darker(104).name() : bg.lighter(128).name();
    m_border = m_isLight ? bg.darker(118).name() : bg.lighter(165).name();
    m_muted = m_isLight ? QStringLiteral("#475569") : QStringLiteral("#94a3b8");
    // Keep REDDY SIM's signature blood-red accent if theme doesn't define a strong red
    if (colors.contains(QStringLiteral("red")))
        m_accent = colors.value(QStringLiteral("red"));
    if (m_highlighter)
        m_highlighter->setLightTheme(m_isLight);
    emit themeChanged();
}

void Backend::attachHighlighter(QQuickTextDocument *doc) {
    if (!doc || !doc->textDocument())
        return;
    if (m_highlighter) {
        m_highlighter->setDocument(doc->textDocument());
        m_highlighter->setLightTheme(m_isLight);
        return;
    }
    m_highlighter = new SvHighlighter(doc->textDocument(), m_isLight);
}

int Backend::sourceLineCount() const {
    if (m_sourceText.isEmpty())
        return 1;
    return static_cast<int>(m_sourceText.count(QLatin1Char('\n'))) + 1;
}

QString Backend::consoleHtml() const {
    const QString baseCol = m_isLight ? QStringLiteral("#1e293b") : QStringLiteral("#e2e8f0");
    const QString okCol = m_isLight ? QStringLiteral("#15803d") : QStringLiteral("#4ade80");
    const QString errCol = m_isLight ? QStringLiteral("#b91c1c") : QStringLiteral("#f87171");
    const QString warnCol = m_isLight ? QStringLiteral("#b45309") : QStringLiteral("#fbbf24");
    const QString hdrCol = m_isLight ? QStringLiteral("#0369a1") : QStringLiteral("#67e8f9");
    const QString synthCol = m_isLight ? QStringLiteral("#be185d") : QStringLiteral("#f9a8d4");

    QString html = QStringLiteral("<pre style='margin:0; font-family:monospace; color:%1;'>").arg(baseCol);
    const auto lines = m_consoleText.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        QString esc = line.toHtmlEscaped();
        QString col = baseCol;
        if (line.startsWith(QLatin1String("==="))) col = hdrCol;
        else if (line.contains(QLatin1String("[PASS]")) || line.startsWith(QLatin1String("ok:")) || line.contains(QLatin1String("0 failed"))) col = okCol;
        else if (line.contains(QLatin1String("[FAIL]")) || line.contains(QLatin1String("[ERROR]")) || line.contains(QLatin1String("ERROR")) || line.contains(QLatin1String("failed"))) col = errCol;
        else if (line.contains(QLatin1String("[WARN")) || line.contains(QLatin1String("WARNING")) || line.contains(QLatin1String("Stuck/"))) col = warnCol;
        else if (line.contains(QLatin1String("DFF")) || line.contains(QLatin1String("area"), Qt::CaseInsensitive) || line.contains(QLatin1String("MEM"))) col = synthCol;
        html += QStringLiteral("<span style='color:%1;'>%2</span>\n").arg(col, esc);
    }
    html += QStringLiteral("</pre>");
    return html;
}

void Backend::clearConsole() {
    m_consoleText.clear();
    m_hasMissingExpect = false;
    emit consoleChanged();
}

void Backend::createNewFile(const QString &rawName, const QString &templateKind) {
    QString name = rawName.trimmed();
    if (name.isEmpty())
        return;
    if (!name.contains(QLatin1Char('.'))) {
        if (templateKind == QLatin1String("v")) name += QStringLiteral(".v");
        else if (templateKind == QLatin1String("stim")) name += QStringLiteral(".stim");
        else if (templateKind == QLatin1String("expect")) name += QStringLiteral(".expect");
        else name += QStringLiteral(".sv");
    }
    const QString fullPath = m_workspaceDir + QLatin1Char('/') + name;
    QString modName = QFileInfo(name).completeBaseName().replace(QLatin1Char('-'), QLatin1Char('_'));
    QString content;
    if (templateKind == QLatin1String("stim")) {
        content = QStringLiteral("// Stimulus script for %1\nset rst_n = 0\ntick 2\nset rst_n = 1\ntick 4\n").arg(modName);
    } else if (templateKind == QLatin1String("expect")) {
        content = QStringLiteral("// Waveform verification rules for %1\ntransitions clk >= 4\nnever_xz rst_n\n").arg(modName);
    } else if (templateKind == QLatin1String("tb")) {
        content = QStringLiteral("// Self-checking SystemVerilog-2023 testbench\nmodule %1;\n    int x;\n    initial begin\n        x = 42;\n        assert (x == 42);\n        $display(\"%1: x=%d\", x);\n        $finish;\n    end\nendmodule\n").arg(modName);
    } else {
        content = QStringLiteral("// SystemVerilog-2023 module: %1\nmodule %1 (\n    input  logic       clk,\n    input  logic       rst_n,\n    input  logic       en,\n    output logic [7:0] q\n);\n    always_ff @(posedge clk or negedge rst_n) begin\n        if (!rst_n)\n            q <= 8'd0;\n        else if (en)\n            q <= q + 8'd1;\n    end\nendmodule\n").arg(modName);
    }
    QSaveFile f(fullPath);
    f.setDirectWriteFallback(false);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_statusText = QStringLiteral("Failed to create %1").arg(name);
        emit statusChanged();
        return;
    }
    f.write(content.toUtf8());
    if (!f.commit()) {
        m_statusText = QStringLiteral("Failed to commit %1").arg(name);
        emit statusChanged();
        return;
    }
    rescanFiles();
    selectFile(fullPath);
    setActiveTab(1);
    m_statusText = QStringLiteral("Created %1").arg(name);
    emit statusChanged();
}

void Backend::generateExpectFile() {
    if (m_selectedPath.isEmpty())
        return;
    QFileInfo fi(m_selectedPath);
    const QString expectPath = fi.path() + QLatin1Char('/') + fi.completeBaseName() + QStringLiteral(".expect");
    QString content = QStringLiteral("// Auto-generated waveform checks for %1\n").arg(fi.fileName());
    if (!m_wave.traces.isEmpty()) {
        for (const auto &sig : m_wave.traces) {
            if (sig.name.contains(QLatin1String("clk"), Qt::CaseInsensitive))
                content += QStringLiteral("transitions %1 >= 4\n").arg(sig.name);
            else
                content += QStringLiteral("never_xz %1\n").arg(sig.name);
        }
    } else {
        content += QStringLiteral("transitions clk >= 4\nnever_xz rst_n\n");
    }
    QSaveFile f(expectPath);
    f.setDirectWriteFallback(false);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return;
    f.write(content.toUtf8());
    if (!f.commit())
        return;
    m_hasMissingExpect = false;
    rescanFiles();
    selectFile(expectPath);
    setActiveTab(1);
    m_statusText = QStringLiteral("Generated %1").arg(QFileInfo(expectPath).fileName());
    emit statusChanged();
}

QString Backend::findReddysimBinary() const {
    const QString siblingBin = QCoreApplication::applicationDirPath() + QStringLiteral("/reddysim");
    if (QFileInfo::exists(siblingBin))
        return siblingBin;
    const QString onPath = QStandardPaths::findExecutable(QStringLiteral("reddysim"));
    if (!onPath.isEmpty())
        return onPath;
    const QString homeBin = QDir::homePath() + QStringLiteral("/.local/bin/reddysim");
    if (QFileInfo::exists(homeBin))
        return homeBin;
    const QString projBin = QStringLiteral("/home/mister/reddysim/reddysim");
    if (QFileInfo::exists(projBin))
        return projBin;
    return QStringLiteral("reddysim");
}

QString Backend::findMatchingStim(const QString &vPath) const {
    if (vPath.endsWith(QLatin1String(".v")) || vPath.endsWith(QLatin1String(".sv"))) {
        QFileInfo fi(vPath);
        QString cand = fi.path() + QLatin1Char('/') + fi.completeBaseName() + QStringLiteral(".stim");
        if (QFileInfo::exists(cand))
            return cand;
        if (vPath.contains(QStringLiteral("moore1011"))) {
            QString fsm = fi.path() + QStringLiteral("/fsm.stim");
            if (QFileInfo::exists(fsm))
                return fsm;
        }
    }
    return QString();
}

void Backend::openWorkspace(const QString &dir) {
    QString clean = dir;
    if (clean.startsWith(QLatin1String("file://")))
        clean = clean.mid(7);
    if (!QDir(clean).exists())
        return;
    m_workspaceDir = QDir(clean).absolutePath();
    emit workspaceChanged();
    rescanFiles();
}

void Backend::rescanFiles() {
    m_allFiles.clear();
    auto scan = [&](const QString &dir, const QString &prefix) {
        QDir d(dir);
        if (!d.exists())
            return;
        const auto list = d.entryInfoList(QDir::Files | QDir::Readable, QDir::Name);
        for (const QFileInfo &fi : list) {
            const QString suf = fi.suffix().toLower();
            QString kind;
            if (suf == QLatin1String("v") || suf == QLatin1String("sv")) kind = QStringLiteral("rtl");
            else if (suf == QLatin1String("vcd")) kind = QStringLiteral("vcd");
            else if (suf == QLatin1String("stim")) kind = QStringLiteral("stim");
            else if (suf == QLatin1String("expect")) kind = QStringLiteral("expect");
            else continue;
            QString lbl = prefix.isEmpty() ? fi.fileName() : (prefix + QLatin1Char('/') + fi.fileName());
            m_allFiles.append({fi.absoluteFilePath(), lbl, kind});
        }
    };

    scan(m_workspaceDir, QString());
    scan(m_workspaceDir + QStringLiteral("/examples"), QStringLiteral("examples"));

    std::sort(m_allFiles.begin(), m_allFiles.end(), [](const Entry &a, const Entry &b) {
        auto rank = [](const QString &k) {
            if (k == QLatin1String("rtl")) return 0;
            if (k == QLatin1String("vcd")) return 1;
            return 2;
        };
        int ra = rank(a.kind), rb = rank(b.kind);
        if (ra != rb) return ra < rb;
        return a.label < b.label;
    });

    rebuildFilteredFiles();
    m_statusText = QStringLiteral("Indexed %1 file(s)").arg(m_allFiles.size());
    emit statusChanged();
}

void Backend::setFilterMode(const QString &mode) {
    if (m_filterMode == mode)
        return;
    m_filterMode = mode;
    rebuildFilteredFiles();
}

void Backend::setSearchQuery(const QString &q) {
    if (m_searchQuery == q)
        return;
    m_searchQuery = q;
    rebuildFilteredFiles();
}

void Backend::cycleFilter() {
    if (m_filterMode == QLatin1String("ALL")) setFilterMode(QStringLiteral("RTL"));
    else if (m_filterMode == QLatin1String("RTL")) setFilterMode(QStringLiteral("VCD"));
    else if (m_filterMode == QLatin1String("VCD")) setFilterMode(QStringLiteral("STIM"));
    else setFilterMode(QStringLiteral("ALL"));
}

void Backend::rebuildFilteredFiles() {
    m_filteredFiles.clear();
    const QString needle = m_searchQuery.trimmed().toLower();
    for (const auto &e : m_allFiles) {
        if (m_filterMode == QLatin1String("RTL") && e.kind != QLatin1String("rtl")) continue;
        if (m_filterMode == QLatin1String("VCD") && e.kind != QLatin1String("vcd")) continue;
        if (m_filterMode == QLatin1String("STIM") && e.kind != QLatin1String("stim") && e.kind != QLatin1String("expect")) continue;
        if (!needle.isEmpty() && !e.label.toLower().contains(needle)) continue;
        QVariantMap row;
        row.insert(QStringLiteral("path"), e.path);
        row.insert(QStringLiteral("label"), e.label);
        row.insert(QStringLiteral("kind"), e.kind);
        m_filteredFiles.append(row);
    }
    emit filesChanged();
}

void Backend::selectFile(const QString &path) {
    for (const auto &e : m_allFiles) {
        if (e.path == path) {
            m_selectedPath = e.path;
            m_selectedLabel = e.label;
            m_selectedKind = e.kind;
            emit selectionChanged();

            QFile f(e.path);
            if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                m_sourceText = QString::fromUtf8(f.readAll());
                m_savedSourceText = m_sourceText;
                m_sourceDirty = false;
                emit sourceChanged();
            }
            return;
        }
    }
}

void Backend::selectFileByIndex(int filteredIdx) {
    if (filteredIdx < 0 || filteredIdx >= m_filteredFiles.size())
        return;
    selectFile(m_filteredFiles[filteredIdx].toMap().value(QStringLiteral("path")).toString());
}

void Backend::stepFileSelection(int delta) {
    if (m_filteredFiles.isEmpty())
        return;
    int cur = -1;
    for (int i = 0; i < m_filteredFiles.size(); ++i) {
        if (m_filteredFiles[i].toMap().value(QStringLiteral("path")).toString() == m_selectedPath) {
            cur = i;
            break;
        }
    }
    int next = std::clamp((cur < 0 ? 0 : cur + delta), 0, static_cast<int>(m_filteredFiles.size()) - 1);
    selectFileByIndex(next);
}

void Backend::setSourceText(const QString &t) {
    if (m_sourceText == t)
        return;
    m_sourceText = t;
    m_sourceDirty = (m_sourceText != m_savedSourceText);
    emit sourceChanged();
}

void Backend::saveSource() {
    if (m_selectedPath.isEmpty())
        return;
    QSaveFile f(m_selectedPath);
    f.setDirectWriteFallback(false);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        m_statusText = QStringLiteral("Failed to save %1").arg(m_selectedLabel);
        emit statusChanged();
        return;
    }
    f.write(m_sourceText.toUtf8());
    if (!f.commit()) {
        m_statusText = QStringLiteral("Commit failed for %1").arg(m_selectedLabel);
        emit statusChanged();
        return;
    }
    m_savedSourceText = m_sourceText;
    m_sourceDirty = false;
    emit sourceChanged();
    m_statusText = QStringLiteral("Saved %1").arg(m_selectedLabel);
    emit statusChanged();
}

void Backend::setActiveTab(int t) {
    if (m_activeTab == t)
        return;
    m_activeTab = t;
    emit tabChanged();
}

void Backend::setSplitView(bool s) {
    if (m_splitView == s)
        return;
    m_splitView = s;
    emit uiChanged();
}

void Backend::setShowShortcuts(bool s) {
    if (m_showShortcuts == s)
        return;
    m_showShortcuts = s;
    emit uiChanged();
}

void Backend::setShowNewFile(bool s) {
    if (m_showNewFile == s)
        return;
    m_showNewFile = s;
    emit uiChanged();
}

void Backend::setShowOpenFolder(bool s) {
    if (m_showOpenFolder == s)
        return;
    m_showOpenFolder = s;
    emit uiChanged();
}

bool Backend::hasWave() const {
    return !m_wave.traces.isEmpty();
}

void Backend::setSelectedSignal(int idx) {
    if (idx < 0 || idx >= m_wave.traces.size() || m_selectedSignal == idx)
        return;
    m_selectedSignal = idx;
    emit viewChanged();
}

void Backend::startProcess(const QString &title, const QStringList &args, const QString &openVcdOnSuccess) {
    if (m_proc) {
        m_proc->kill();
        m_proc->deleteLater();
        m_proc = nullptr;
    }
    m_procTitle = title;
    m_procPendingVcd = openVcdOnSuccess;
    m_procStdout.clear();
    m_procStderr.clear();
    m_busy = true;
    m_statusText = QStringLiteral("Running %1...").arg(title);
    emit busyChanged();
    emit statusChanged();

    auto *p = new QProcess(this);
    p->setWorkingDirectory(m_workspaceDir);
    m_proc = p;

    connect(p, &QProcess::readyReadStandardOutput, this, [this, p]() {
        m_procStdout += QString::fromUtf8(p->readAllStandardOutput());
    });
    connect(p, &QProcess::readyReadStandardError, this, [this, p]() {
        m_procStderr += QString::fromUtf8(p->readAllStandardError());
    });
    connect(p, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this,
            [this, p](int exitCode, QProcess::ExitStatus status) {
                m_procStdout += QString::fromUtf8(p->readAllStandardOutput());
                m_procStderr += QString::fromUtf8(p->readAllStandardError());
                const QString combined = (m_procStdout + (m_procStderr.isEmpty() ? QString() : (QLatin1Char('\n') + m_procStderr))).trimmed();
                m_consoleTitle = m_procTitle;
                m_consoleText = combined.isEmpty() ? QStringLiteral("(no output)") : combined;
                m_busy = false;
                const bool ok = (status == QProcess::NormalExit && exitCode == 0);
                if (m_procTitle.startsWith(QLatin1String("Lint")))
                    m_lintStatus = ok ? 1 : 2;
                m_statusText = ok ? QStringLiteral("%1 succeeded").arg(m_procTitle)
                                  : QStringLiteral("%1 failed (exit %2)").arg(m_procTitle).arg(exitCode);
                const QString pendingVcd = m_procPendingVcd;
                m_procPendingVcd.clear();
                m_proc = nullptr;
                p->deleteLater();
                emit busyChanged();
                emit consoleChanged();
                emit statusChanged();
                if (ok && !pendingVcd.isEmpty() && QFileInfo::exists(pendingVcd)) {
                    openVcdFile(pendingVcd, m_selectedLabel);
                    setActiveTab(0);
                } else if (!ok) {
                    setActiveTab(2);
                }
            });

    p->start(findReddysimBinary(), args);
}

void Backend::runWaveAction() {
    if (m_selectedPath.isEmpty())
        return;
    if (m_sourceDirty)
        saveSource();
    if (m_selectedKind == QLatin1String("vcd")) {
        openVcdFile(m_selectedPath, m_selectedLabel);
        setActiveTab(0);
        return;
    }
    if (m_selectedKind != QLatin1String("rtl")) {
        m_statusText = QStringLiteral("Select a .v/.sv or .vcd file");
        emit statusChanged();
        return;
    }
    QStringList args = {QStringLiteral("sim"), m_selectedPath, QStringLiteral("--vcd"), m_tempVcdPath};
    const QString stim = findMatchingStim(m_selectedPath);
    if (!stim.isEmpty()) {
        args << QStringLiteral("--stim") << stim;
    } else {
        args << QStringLiteral("--cycles") << QStringLiteral("20");
    }
    startProcess(QStringLiteral("Simulate & Wave (%1)").arg(m_selectedLabel), args, m_tempVcdPath);
}

void Backend::runTestbench() {
    if (m_selectedKind != QLatin1String("rtl"))
        return;
    if (m_sourceDirty) saveSource();
    startProcess(QStringLiteral("Run TB (%1)").arg(m_selectedLabel), {QStringLiteral("run"), m_selectedPath});
    setActiveTab(2);
}

void Backend::runLint() {
    if (m_selectedKind != QLatin1String("rtl"))
        return;
    if (m_sourceDirty) saveSource();
    startProcess(QStringLiteral("Lint (%1)").arg(m_selectedLabel), {QStringLiteral("lint"), m_selectedPath});
    setActiveTab(2);
}

void Backend::runSynth() {
    if (m_selectedKind != QLatin1String("rtl"))
        return;
    if (m_sourceDirty) saveSource();
    startProcess(QStringLiteral("Synth (%1)").arg(m_selectedLabel), {QStringLiteral("synth"), m_selectedPath});
    setActiveTab(2);
}

void Backend::runVerifyWave() {
    if (m_selectedPath.isEmpty())
        return;
    QFileInfo fi(m_selectedPath);
    QString expectPath = fi.path() + QLatin1Char('/') + fi.completeBaseName() + QStringLiteral(".expect");
    if (!QFileInfo::exists(expectPath)) {
        m_hasMissingExpect = true;
        m_consoleTitle = QStringLiteral("Verify Wave");
        m_consoleText = QStringLiteral("No matching .expect file found:\n  %1\n\nClick \"Generate .expect\" above, or create one with rules like:\n  transitions clk >= 10\n  never_xz det\n  eventually det == 1\n  range state in 0..4\n  at 60 expect det == 1\n").arg(expectPath);
        emit consoleChanged();
        m_statusText = QStringLiteral("Missing %1.expect").arg(fi.completeBaseName());
        emit statusChanged();
        setActiveTab(2);
        return;
    }
    m_hasMissingExpect = false;
    QStringList args = {QStringLiteral("verify-wave"), m_selectedPath, QStringLiteral("--expect"), expectPath};
    const QString stim = findMatchingStim(m_selectedPath);
    if (!stim.isEmpty()) args << QStringLiteral("--stim") << stim;
    startProcess(QStringLiteral("Verify Wave (%1)").arg(m_selectedLabel), args);
    setActiveTab(2);
}

void Backend::runInfo() {
    if (m_selectedKind != QLatin1String("rtl"))
        return;
    if (m_sourceDirty) saveSource();
    startProcess(QStringLiteral("Hierarchy (%1)").arg(m_selectedLabel), {QStringLiteral("info"), m_selectedPath});
    setActiveTab(2);
}

void Backend::runSim() {
    if (m_selectedKind != QLatin1String("rtl"))
        return;
    if (m_sourceDirty) saveSource();
    QStringList args = {QStringLiteral("sim"), m_selectedPath};
    const QString stim = findMatchingStim(m_selectedPath);
    if (!stim.isEmpty()) args << QStringLiteral("--stim") << stim;
    else args << QStringLiteral("--cycles") << QStringLiteral("16");
    startProcess(QStringLiteral("Sim (%1)").arg(m_selectedLabel), args);
    setActiveTab(2);
}

void Backend::runEmitC() {
    if (m_selectedKind != QLatin1String("rtl"))
        return;
    if (m_sourceDirty) saveSource();
    startProcess(QStringLiteral("Emit C (%1)").arg(m_selectedLabel),
                 {QStringLiteral("emit-c"), m_selectedPath, QStringLiteral("-o"), QStringLiteral("obj_reddysim")});
    setActiveTab(2);
}

void Backend::runEmitBlood() {
    if (m_selectedKind != QLatin1String("rtl"))
        return;
    if (m_sourceDirty) saveSource();
    startProcess(QStringLiteral("Emit Blood (%1)").arg(m_selectedLabel),
                 {QStringLiteral("emit-blood"), m_selectedPath});
    setActiveTab(2);
}

void Backend::openVcdFile(const QString &path, const QString &label) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_statusText = QStringLiteral("Cannot open VCD: %1").arg(path);
        emit statusChanged();
        return;
    }
    const QString title = label.isEmpty() ? QFileInfo(path).fileName() : label;
    m_wave = reddysim::parseVcd(QString::fromUtf8(f.readAll()), title);
    m_viewStart = static_cast<double>(m_wave.startTime);
    m_viewSpan = std::max(1.0, static_cast<double>(m_wave.endTime - m_wave.startTime));
    m_cursorTime = m_viewStart + m_viewSpan * 0.5;
    m_hasMarker = false;
    m_selectedSignal = 0;
    rebuildWaveVariant();
    m_waveVersion++;
    emit waveChanged();
    emit viewChanged();
    m_statusText = QStringLiteral("Loaded %1 (%2 signals)").arg(title).arg(m_wave.traces.size());
    emit statusChanged();
}

int Backend::totalSignalCount() const {
    return m_wave.traces.size();
}

void Backend::setSignalFilter(const QString &f) {
    if (m_signalFilter == f)
        return;
    m_signalFilter = f;
    rebuildWaveVariant();
    m_waveVersion++;
    emit waveChanged();
    emit viewChanged();
}

void Backend::rebuildWaveVariant() {
    m_waveSignalsVariant.clear();
    const uint64_t ct = static_cast<uint64_t>(std::max(0.0, m_cursorTime));
    const QString needle = m_signalFilter.trimmed().toLower();
    for (int i = 0; i < m_wave.traces.size(); ++i) {
        const auto &sig = m_wave.traces[i];
        if (!needle.isEmpty() && !sig.name.toLower().contains(needle))
            continue;
        QVariantMap m;
        m.insert(QStringLiteral("index"), i);
        m.insert(QStringLiteral("name"), sig.name);
        m.insert(QStringLiteral("width"), sig.width);
        m.insert(QStringLiteral("radix"), reddysim::radixLabel(sig.radix));
        m.insert(QStringLiteral("edges"), static_cast<int>(sig.changes.size()));
        reddysim::WaveVal wv;
        if (sig.hasValueAt(ct, &wv))
            m.insert(QStringLiteral("value"), reddysim::formatWaveVal(wv, sig.width, sig.radix));
        else
            m.insert(QStringLiteral("value"), QStringLiteral("-"));
        m_waveSignalsVariant.append(m);
    }
}

void Backend::zoomAt(double factor, double anchorFraction) {
    if (!hasWave()) return;
    double full = std::max(1.0, static_cast<double>(m_wave.endTime - m_wave.startTime));
    double anchorT = m_viewStart + m_viewSpan * std::clamp(anchorFraction, 0.0, 1.0);
    double nextSpan = std::clamp(m_viewSpan * factor, 2.0, full);
    double nextStart = anchorT - nextSpan * std::clamp(anchorFraction, 0.0, 1.0);
    nextStart = std::clamp(nextStart, static_cast<double>(m_wave.startTime),
                           std::max(static_cast<double>(m_wave.startTime), static_cast<double>(m_wave.endTime) - nextSpan));
    m_viewStart = nextStart;
    m_viewSpan = nextSpan;
    m_waveVersion++;
    emit viewChanged();
}

void Backend::panByFraction(double frac) {
    if (!hasWave()) return;
    double maxStart = std::max(static_cast<double>(m_wave.startTime), static_cast<double>(m_wave.endTime) - m_viewSpan);
    m_viewStart = std::clamp(m_viewStart + m_viewSpan * frac, static_cast<double>(m_wave.startTime), maxStart);
    m_waveVersion++;
    emit viewChanged();
}

void Backend::fitAll() {
    if (!hasWave()) return;
    m_viewStart = static_cast<double>(m_wave.startTime);
    m_viewSpan = std::max(1.0, static_cast<double>(m_wave.endTime - m_wave.startTime));
    m_waveVersion++;
    emit viewChanged();
}

void Backend::setCursorAtTime(double t) {
    if (!hasWave()) return;
    m_cursorTime = std::clamp(t, static_cast<double>(m_wave.startTime), static_cast<double>(m_wave.endTime));
    rebuildWaveVariant();
    m_waveVersion++;
    emit waveChanged();
    emit viewChanged();
}

void Backend::setMarkerAtTime(double t) {
    if (!hasWave()) return;
    m_hasMarker = true;
    m_markerTime = std::clamp(t, static_cast<double>(m_wave.startTime), static_cast<double>(m_wave.endTime));
    m_waveVersion++;
    emit viewChanged();
}

void Backend::clearMarker() {
    m_hasMarker = false;
    m_waveVersion++;
    emit viewChanged();
}

void Backend::stepCursor(int dir) {
    if (!hasWave()) return;
    double step = std::max(1.0, m_viewSpan / 30.0);
    setCursorAtTime(m_cursorTime + step * dir);
    if (m_cursorTime < m_viewStart) {
        m_viewStart = m_cursorTime;
        m_waveVersion++;
        emit viewChanged();
    } else if (m_cursorTime > m_viewStart + m_viewSpan) {
        m_viewStart = m_cursorTime - m_viewSpan;
        m_waveVersion++;
        emit viewChanged();
    }
}

void Backend::jumpNextEdge() {
    if (!hasWave() || m_selectedSignal < 0 || m_selectedSignal >= m_wave.traces.size())
        return;
    uint64_t nt = 0;
    if (m_wave.traces[m_selectedSignal].nextEdge(static_cast<uint64_t>(m_cursorTime), &nt)) {
        setCursorAtTime(static_cast<double>(nt));
        if (m_cursorTime > m_viewStart + m_viewSpan) {
            m_viewStart = m_cursorTime - m_viewSpan * 0.8;
            m_waveVersion++;
            emit viewChanged();
        }
    }
}

void Backend::jumpPrevEdge() {
    if (!hasWave() || m_selectedSignal < 0 || m_selectedSignal >= m_wave.traces.size())
        return;
    uint64_t pt = 0;
    if (m_wave.traces[m_selectedSignal].prevEdge(static_cast<uint64_t>(m_cursorTime), &pt)) {
        setCursorAtTime(static_cast<double>(pt));
        if (m_cursorTime < m_viewStart) {
            m_viewStart = std::max(static_cast<double>(m_wave.startTime), m_cursorTime - m_viewSpan * 0.2);
            m_waveVersion++;
            emit viewChanged();
        }
    }
}

void Backend::cycleSelectedRadix() {
    cycleSignalRadix(m_selectedSignal);
}

void Backend::cycleSignalRadix(int sigIdx) {
    if (sigIdx < 0 || sigIdx >= m_wave.traces.size())
        return;
    m_wave.traces[sigIdx].radix = reddysim::nextRadix(m_wave.traces[sigIdx].radix);
    rebuildWaveVariant();
    m_waveVersion++;
    emit waveChanged();
    emit viewChanged();
}

QVariantList Backend::signalSegments(int sigIdx, double tStart, double tEnd) const {
    QVariantList out;
    if (sigIdx < 0 || sigIdx >= m_wave.traces.size() || tEnd <= tStart)
        return out;

    const auto &sig = m_wave.traces[sigIdx];
    const auto &ch = sig.changes;
    if (ch.isEmpty())
        return out;

    uint64_t ts = static_cast<uint64_t>(std::max(0.0, tStart));
    uint64_t te = static_cast<uint64_t>(std::max(0.0, tEnd)) + 1;

    // Find starting change at or before tStart
    auto it = std::upper_bound(ch.cbegin(), ch.cend(), ts,
                               [](uint64_t t, const reddysim::WaveChange &c) { return t < c.time; });
    if (it != ch.cbegin())
        --it;

    const int maxSegs = 2500;
    for (; it != ch.cend() && out.size() < maxSegs; ++it) {
        uint64_t segStart = std::max(it->time, ts);
        auto nextIt = it + 1;
        uint64_t segEnd = (nextIt != ch.cend()) ? std::min(nextIt->time, te) : te;
        if (segEnd <= ts)
            continue;
        if (segStart >= te)
            break;

        QVariantMap s;
        s.insert(QStringLiteral("t0"), static_cast<double>(segStart));
        s.insert(QStringLiteral("t1"), static_cast<double>(std::max(segEnd, segStart)));
        s.insert(QStringLiteral("val"), static_cast<qulonglong>(it->val.val));
        s.insert(QStringLiteral("isX"), it->val.isX);
        s.insert(QStringLiteral("isZ"), it->val.isZ);
        s.insert(QStringLiteral("label"), reddysim::formatWaveVal(it->val, sig.width, sig.radix));
        out.append(s);
        if (segEnd >= te)
            break;
    }
    return out;
}
