#pragma once

#include "vcd_parser.h"
#include "sv_highlighter.h"

#include <QColor>
#include <QObject>
#include <QProcess>
#include <QQuickTextDocument>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class Backend : public QObject {
    Q_OBJECT

    // Project / Files
    Q_PROPERTY(QString workspaceDir READ workspaceDir NOTIFY workspaceChanged)
    Q_PROPERTY(QVariantList files READ files NOTIFY filesChanged)
    Q_PROPERTY(QString filterMode READ filterMode WRITE setFilterMode NOTIFY filesChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filesChanged)
    Q_PROPERTY(QString selectedPath READ selectedPath NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedLabel READ selectedLabel NOTIFY selectionChanged)
    Q_PROPERTY(QString selectedKind READ selectedKind NOTIFY selectionChanged)

    // Source Editor
    Q_PROPERTY(QString sourceText READ sourceText WRITE setSourceText NOTIFY sourceChanged)
    Q_PROPERTY(bool sourceDirty READ sourceDirty NOTIFY sourceChanged)
    Q_PROPERTY(int sourceLineCount READ sourceLineCount NOTIFY sourceChanged)

    // Console / Output
    Q_PROPERTY(QString consoleText READ consoleText NOTIFY consoleChanged)
    Q_PROPERTY(QString consoleHtml READ consoleHtml NOTIFY consoleChanged)
    Q_PROPERTY(QString consoleTitle READ consoleTitle NOTIFY consoleChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(int lintStatus READ lintStatus NOTIFY statusChanged) // 0=none, 1=ok, 2=err

    // Waveform State
    Q_PROPERTY(bool hasWave READ hasWave NOTIFY waveChanged)
    Q_PROPERTY(QString waveTitle READ waveTitle NOTIFY waveChanged)
    Q_PROPERTY(QString timescale READ timescale NOTIFY waveChanged)
    Q_PROPERTY(double startTime READ startTime NOTIFY waveChanged)
    Q_PROPERTY(double endTime READ endTime NOTIFY waveChanged)
    Q_PROPERTY(double viewStart READ viewStart NOTIFY viewChanged)
    Q_PROPERTY(double viewSpan READ viewSpan NOTIFY viewChanged)
    Q_PROPERTY(double cursorTime READ cursorTime NOTIFY viewChanged)
    Q_PROPERTY(bool hasMarker READ hasMarker NOTIFY viewChanged)
    Q_PROPERTY(double markerTime READ markerTime NOTIFY viewChanged)
    Q_PROPERTY(int selectedSignal READ selectedSignal WRITE setSelectedSignal NOTIFY viewChanged)
    Q_PROPERTY(QVariantList waveSignals READ waveSignals NOTIFY waveChanged)
    Q_PROPERTY(QString signalFilter READ signalFilter WRITE setSignalFilter NOTIFY waveChanged)
    Q_PROPERTY(int totalSignalCount READ totalSignalCount NOTIFY waveChanged)
    Q_PROPERTY(int waveVersion READ waveVersion NOTIFY viewChanged)

    // UI Tab: 0 = Waves, 1 = Source, 2 = Console
    Q_PROPERTY(int activeTab READ activeTab WRITE setActiveTab NOTIFY tabChanged)
    Q_PROPERTY(bool splitView READ splitView WRITE setSplitView NOTIFY uiChanged)
    Q_PROPERTY(bool showShortcuts READ showShortcuts WRITE setShowShortcuts NOTIFY uiChanged)
    Q_PROPERTY(bool showNewFile READ showNewFile WRITE setShowNewFile NOTIFY uiChanged)
    Q_PROPERTY(bool showOpenFolder READ showOpenFolder WRITE setShowOpenFolder NOTIFY uiChanged)
    Q_PROPERTY(bool hasMissingExpect READ hasMissingExpect NOTIFY consoleChanged)

    // Theme (follows Omarchy colors.toml live with blood-red accent option)
    Q_PROPERTY(QString bgColor READ bgColor NOTIFY themeChanged)
    Q_PROPERTY(QString panelColor READ panelColor NOTIFY themeChanged)
    Q_PROPERTY(QString borderColor READ borderColor NOTIFY themeChanged)
    Q_PROPERTY(QString fgColor READ fgColor NOTIFY themeChanged)
    Q_PROPERTY(QString mutedColor READ mutedColor NOTIFY themeChanged)
    Q_PROPERTY(QString accentColor READ accentColor NOTIFY themeChanged)
    Q_PROPERTY(QString selectionColor READ selectionColor NOTIFY themeChanged)
    Q_PROPERTY(bool isLight READ isLight NOTIFY themeChanged)

public:
    explicit Backend(bool autoOpenDefault = true, QObject *parent = nullptr);

    QString workspaceDir() const { return m_workspaceDir; }
    QVariantList files() const { return m_filteredFiles; }
    QString filterMode() const { return m_filterMode; }
    void setFilterMode(const QString &mode);
    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &q);
    QString selectedPath() const { return m_selectedPath; }
    QString selectedLabel() const { return m_selectedLabel; }
    QString selectedKind() const { return m_selectedKind; }

    QString sourceText() const { return m_sourceText; }
    void setSourceText(const QString &t);
    bool sourceDirty() const { return m_sourceDirty; }
    int sourceLineCount() const;

    QString consoleText() const { return m_consoleText; }
    QString consoleHtml() const;
    QString consoleTitle() const { return m_consoleTitle; }
    bool busy() const { return m_busy; }
    QString statusText() const { return m_statusText; }
    int lintStatus() const { return m_lintStatus; }

    bool hasWave() const;
    QString waveTitle() const { return m_wave.title; }
    QString timescale() const { return m_wave.timescale; }
    double startTime() const { return static_cast<double>(m_wave.startTime); }
    double endTime() const { return static_cast<double>(m_wave.endTime); }
    double viewStart() const { return m_viewStart; }
    double viewSpan() const { return m_viewSpan; }
    double cursorTime() const { return m_cursorTime; }
    bool hasMarker() const { return m_hasMarker; }
    double markerTime() const { return m_markerTime; }
    int selectedSignal() const { return m_selectedSignal; }
    void setSelectedSignal(int idx);
    QVariantList waveSignals() const { return m_waveSignalsVariant; }
    QString signalFilter() const { return m_signalFilter; }
    void setSignalFilter(const QString &f);
    int totalSignalCount() const;
    int waveVersion() const { return m_waveVersion; }

    int activeTab() const { return m_activeTab; }
    void setActiveTab(int t);
    bool splitView() const { return m_splitView; }
    void setSplitView(bool s);
    bool showShortcuts() const { return m_showShortcuts; }
    void setShowShortcuts(bool s);
    bool showNewFile() const { return m_showNewFile; }
    void setShowNewFile(bool s);
    bool showOpenFolder() const { return m_showOpenFolder; }
    void setShowOpenFolder(bool s);
    bool hasMissingExpect() const { return m_hasMissingExpect; }

    QString bgColor() const { return m_bg; }
    QString panelColor() const { return m_panel; }
    QString borderColor() const { return m_border; }
    QString fgColor() const { return m_fg; }
    QString mutedColor() const { return m_muted; }
    QString accentColor() const { return m_accent; }
    QString selectionColor() const { return m_selection; }
    bool isLight() const { return m_isLight; }

    // File actions
    Q_INVOKABLE void rescanFiles();
    Q_INVOKABLE void selectFile(const QString &path);
    Q_INVOKABLE void selectFileByIndex(int filteredIdx);
    Q_INVOKABLE void stepFileSelection(int delta);
    Q_INVOKABLE void cycleFilter();
    Q_INVOKABLE void openWorkspace(const QString &dir);
    Q_INVOKABLE void saveSource();
    Q_INVOKABLE void attachHighlighter(QQuickTextDocument *doc);
    Q_INVOKABLE void createNewFile(const QString &name, const QString &templateKind);
    Q_INVOKABLE void generateExpectFile();
    Q_INVOKABLE void clearConsole();

    // Engine actions (async QProcess driving Blood `reddysim`)
    Q_INVOKABLE void runWaveAction();
    Q_INVOKABLE void runTestbench();
    Q_INVOKABLE void runLint();
    Q_INVOKABLE void runSynth();
    Q_INVOKABLE void runVerifyWave();
    Q_INVOKABLE void runInfo();
    Q_INVOKABLE void runSim();
    Q_INVOKABLE void runEmitC();
    Q_INVOKABLE void runEmitBlood();
    Q_INVOKABLE void openVcdFile(const QString &path, const QString &label = QString());

    // Waveform interaction & fast rendering helpers
    Q_INVOKABLE void zoomAt(double factor, double anchorFraction);
    Q_INVOKABLE void panByFraction(double frac);
    Q_INVOKABLE void fitAll();
    Q_INVOKABLE void setCursorAtTime(double t);
    Q_INVOKABLE void setMarkerAtTime(double t);
    Q_INVOKABLE void clearMarker();
    Q_INVOKABLE void stepCursor(int dir);
    Q_INVOKABLE void jumpNextEdge();
    Q_INVOKABLE void jumpPrevEdge();
    Q_INVOKABLE void cycleSelectedRadix();
    Q_INVOKABLE void cycleSignalRadix(int sigIdx);
    Q_INVOKABLE QVariantList signalSegments(int sigIdx, double tStart, double tEnd) const;

signals:
    void workspaceChanged();
    void filesChanged();
    void selectionChanged();
    void sourceChanged();
    void consoleChanged();
    void busyChanged();
    void statusChanged();
    void waveChanged();
    void viewChanged();
    void tabChanged();
    void uiChanged();
    void themeChanged();

private:
    struct Entry {
        QString path;
        QString label;
        QString kind; // "rtl", "vcd", "stim"
    };

    void rebuildFilteredFiles();
    void rebuildWaveVariant();
    void loadTheme();
    void startProcess(const QString &title, const QStringList &args, const QString &openVcdOnSuccess = QString());
    QString findReddysimBinary() const;
    QString findMatchingStim(const QString &vPath) const;

    QString m_workspaceDir;
    QVector<Entry> m_allFiles;
    QVariantList m_filteredFiles;
    QString m_filterMode = QStringLiteral("ALL");
    QString m_searchQuery;
    QString m_selectedPath;
    QString m_selectedLabel;
    QString m_selectedKind;

    QString m_sourceText;
    QString m_savedSourceText;
    bool m_sourceDirty = false;

    QString m_consoleText;
    QString m_consoleTitle = QStringLiteral("Console");
    bool m_busy = false;
    QString m_statusText = QStringLiteral("Ready");
    int m_lintStatus = 0;

    reddysim::WaveData m_wave;
    QVariantList m_waveSignalsVariant;
    QString m_signalFilter;
    double m_viewStart = 0.0;
    double m_viewSpan = 10.0;
    double m_cursorTime = 0.0;
    bool m_hasMarker = false;
    double m_markerTime = 0.0;
    int m_selectedSignal = 0;
    int m_waveVersion = 0;

    int m_activeTab = 0;
    bool m_splitView = false;
    bool m_showShortcuts = false;
    bool m_showNewFile = false;
    bool m_showOpenFolder = false;
    bool m_hasMissingExpect = false;
    SvHighlighter *m_highlighter = nullptr;

    QProcess *m_proc = nullptr;
    QString m_procTitle;
    QString m_procPendingVcd;
    QString m_procStdout;
    QString m_procStderr;
    QString m_tempVcdPath;

    // Theme colors
    QString m_bg = QStringLiteral("#111014");
    QString m_panel = QStringLiteral("#18161d");
    QString m_border = QStringLiteral("#2e262c");
    QString m_fg = QStringLiteral("#f1f5f9");
    QString m_muted = QStringLiteral("#94a3b8");
    QString m_accent = QStringLiteral("#e03e4b");
    QString m_selection = QStringLiteral("#3a1920");
    bool m_isLight = false;
};
