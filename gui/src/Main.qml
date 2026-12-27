import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1320
    height: 820
    minimumWidth: 920
    minimumHeight: 600
    visible: true
    title: "REDDY SIM — " + (backend.selectedLabel !== "" ? backend.selectedLabel : "Verilog Engine & Wave Viewer")
    color: backend.bgColor

    Material.theme: backend.isLight ? Material.Light : Material.Dark
    Material.accent: backend.accentColor
    Material.background: backend.bgColor
    Material.foreground: backend.fgColor

    // Keyboard shortcuts (disabled when typing in search/source editor)
    property bool typingFocused: searchField.activeFocus || sigSearchField.activeFocus || sourceArea.activeFocus

    Shortcut { sequence: "Ctrl+F"; onActivated: { if (backend.activeTab === 0) sigSearchField.forceActiveFocus(); else searchField.forceActiveFocus() } }
    Shortcut { sequence: "Ctrl+S"; onActivated: backend.saveSource() }
    Shortcut { sequence: "Ctrl+R"; onActivated: backend.runWaveAction() }
    Shortcut { sequence: "Ctrl+L"; onActivated: backend.runLint() }
    Shortcut { sequence: "Ctrl+1"; onActivated: backend.activeTab = 0 }
    Shortcut { sequence: "Ctrl+2"; onActivated: backend.activeTab = 1 }
    Shortcut { sequence: "Ctrl+3"; onActivated: backend.activeTab = 2 }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Escape"; onActivated: { if (backend.showShortcuts) backend.showShortcuts = false; else if (searchField.activeFocus) searchField.focus = false } }
    Shortcut { enabled: !win.typingFocused; sequence: "?"; onActivated: backend.showShortcuts = !backend.showShortcuts }
    Shortcut { enabled: !win.typingFocused; sequence: "f"; onActivated: backend.fitAll() }
    Shortcut { enabled: !win.typingFocused; sequence: "+"; onActivated: backend.zoomAt(0.7, 0.5) }
    Shortcut { enabled: !win.typingFocused; sequence: "="; onActivated: backend.zoomAt(0.7, 0.5) }
    Shortcut { enabled: !win.typingFocused; sequence: "-"; onActivated: backend.zoomAt(1.4, 0.5) }
    Shortcut { enabled: !win.typingFocused; sequence: "n"; onActivated: backend.jumpNextEdge() }
    Shortcut { enabled: !win.typingFocused; sequence: "p"; onActivated: backend.jumpPrevEdge() }
    Shortcut { enabled: !win.typingFocused; sequence: "r"; onActivated: backend.cycleSelectedRadix() }
    Shortcut { enabled: !win.typingFocused; sequence: "m"; onActivated: backend.setMarkerAtTime(backend.cursorTime) }
    Shortcut { enabled: !win.typingFocused; sequence: "j"; onActivated: { if (backend.activeTab === 0) backend.selectedSignal = Math.min(backend.waveSignals.length - 1, backend.selectedSignal + 1); else backend.stepFileSelection(1) } }
    Shortcut { enabled: !win.typingFocused; sequence: "k"; onActivated: { if (backend.activeTab === 0) backend.selectedSignal = Math.max(0, backend.selectedSignal - 1); else backend.stepFileSelection(-1) } }
    Shortcut { enabled: !win.typingFocused; sequence: "h"; onActivated: backend.stepCursor(-1) }
    Shortcut { enabled: !win.typingFocused; sequence: "l"; onActivated: backend.stepCursor(1) }
    Shortcut { enabled: !win.typingFocused; sequence: "q"; onActivated: Qt.quit() }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Top crimson header toolbar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            color: backend.isLight ? "#88131d" : "#260b0f"

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 2
                color: backend.accentColor
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 10

                Image {
                    source: "qrc:/reddysim.svg"
                    Layout.preferredWidth: 32
                    Layout.preferredHeight: 32
                    sourceSize.width: 64
                    sourceSize.height: 64
                    smooth: true
                }

                ColumnLayout {
                    spacing: -2
                    Label {
                        text: "REDDY SIM"
                        color: "#ffffff"
                        font.pixelSize: 16
                        font.weight: Font.ExtraBold
                        font.letterSpacing: 1
                    }
                    Label {
                        text: "Blood-red + Eddy current"
                        color: "#fca5a5"
                        font.pixelSize: 10
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.preferredHeight: 28
                    color: "#ffffff"
                    opacity: 0.16
                    Layout.leftMargin: 6
                    Layout.rightMargin: 4
                }

                // Primary Action Buttons
                Rectangle {
                    radius: 6
                    color: (!backend.busy && (backend.selectedKind === "rtl" || backend.selectedKind === "vcd")) ? "#e03e4b" : "#553338"
                    Layout.preferredHeight: 32
                    Layout.preferredWidth: waveBtnLbl.implicitWidth + 24
                    Text {
                        id: waveBtnLbl
                        anchors.centerIn: parent
                        text: "▶  Wave"
                        color: "#ffffff"
                        font.weight: Font.Bold
                        font.pixelSize: 12
                    }
                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        enabled: !backend.busy && (backend.selectedKind === "rtl" || backend.selectedKind === "vcd")
                        onClicked: backend.runWaveAction()
                    }
                }

                Button {
                    text: "⚡ Run TB"
                    flat: true
                    enabled: !backend.busy && backend.selectedKind === "rtl"
                    onClicked: backend.runTestbench()
                    contentItem: Text { text: parent.text; color: "#fde68a"; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Button {
                    text: "✓ Lint"
                    flat: true
                    enabled: !backend.busy && backend.selectedKind === "rtl"
                    onClicked: backend.runLint()
                    contentItem: Text { text: parent.text; color: "#86efac"; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Button {
                    text: "Synth"
                    flat: true
                    enabled: !backend.busy && backend.selectedKind === "rtl"
                    onClicked: backend.runSynth()
                    contentItem: Text { text: parent.text; color: "#f9a8d4"; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Button {
                    text: "Verify"
                    flat: true
                    enabled: !backend.busy && (backend.selectedKind === "rtl" || backend.selectedKind === "vcd")
                    onClicked: backend.runVerifyWave()
                    contentItem: Text { text: parent.text; color: "#67e8f9"; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Button {
                    text: "Info"
                    flat: true
                    enabled: !backend.busy && backend.selectedKind === "rtl"
                    onClicked: backend.runInfo()
                    contentItem: Text { text: parent.text; color: "#e2e8f0"; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Button {
                    text: "Emit C"
                    flat: true
                    enabled: !backend.busy && backend.selectedKind === "rtl"
                    onClicked: backend.runEmitC()
                    contentItem: Text { text: parent.text; color: "#bae6fd"; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Button {
                    text: "Emit Blood"
                    flat: true
                    enabled: !backend.busy && backend.selectedKind === "rtl"
                    onClicked: backend.runEmitBlood()
                    contentItem: Text { text: parent.text; color: "#fecaca"; font.pixelSize: 12; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }

                Item { Layout.fillWidth: true }

                // Workspace tabs
                Rectangle {
                    color: "#55000000"
                    radius: 6
                    Layout.preferredHeight: 34
                    Layout.preferredWidth: tabRow.implicitWidth + 8

                    RowLayout {
                        id: tabRow
                        anchors.centerIn: parent
                        spacing: 2

                        Repeater {
                            model: ["Waves", "Source", "Console"]
                            delegate: Rectangle {
                                required property int index
                                required property string modelData
                                radius: 5
                                color: backend.activeTab === index ? backend.accentColor : "transparent"
                                Layout.preferredHeight: 28
                                Layout.preferredWidth: tabLbl.implicitWidth + 22

                                Text {
                                    id: tabLbl
                                    anchors.centerIn: parent
                                    text: modelData + (index === 1 && backend.sourceDirty ? " ●" : "")
                                    color: backend.activeTab === index ? "#ffffff" : "#cbd5e1"
                                    font.pixelSize: 12
                                    font.weight: backend.activeTab === index ? Font.Bold : Font.Normal
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: backend.activeTab = index
                                }
                            }
                        }
                    }
                }

                Button {
                    text: "?"
                    flat: true
                    Layout.preferredWidth: 36
                    onClicked: backend.showShortcuts = !backend.showShortcuts
                    contentItem: Text { text: "?"; color: "#e2e8f0"; font.pixelSize: 14; font.weight: Font.Bold; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                }
            }
        }

        // Main Split Area: Sidebar + Workspace
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Left File Explorer Sidebar
            Rectangle {
                Layout.preferredWidth: 292
                Layout.fillHeight: true
                color: backend.panelColor

                Rectangle {
                    anchors.right: parent.right
                    width: 1
                    height: parent.height
                    color: backend.borderColor
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "FILES"
                            color: backend.mutedColor
                            font.pixelSize: 11
                            font.weight: Font.Bold
                            font.letterSpacing: 1
                        }
                        Item { Layout.fillWidth: true }
                        ToolButton {
                            text: "↻"
                            onClicked: backend.rescanFiles()
                            contentItem: Text { text: "↻"; color: backend.fgColor; font.pixelSize: 14; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                        }
                    }

                    TextField {
                        id: searchField
                        Layout.fillWidth: true
                        Layout.preferredHeight: 34
                        placeholderText: "Filter files..."
                        text: backend.searchQuery
                        onTextChanged: backend.searchQuery = text
                        font.pixelSize: 12
                    }

                    // Filter Pills
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 4
                        Repeater {
                            model: ["ALL", "RTL", "VCD", "STIM"]
                            delegate: Rectangle {
                                required property string modelData
                                Layout.fillWidth: true
                                Layout.preferredHeight: 24
                                radius: 4
                                color: backend.filterMode === modelData ? backend.accentColor : (backend.isLight ? "#e2e8f0" : "#25222a")
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData
                                    font.pixelSize: 10
                                    font.weight: Font.Bold
                                    color: backend.filterMode === modelData ? "#ffffff" : backend.mutedColor
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: backend.filterMode = modelData
                                }
                            }
                        }
                    }

                    // File list
                    ListView {
                        id: fileList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: backend.files
                        spacing: 2

                        delegate: Rectangle {
                            required property var modelData
                            width: fileList.width
                            height: 32
                            radius: 5
                            color: modelData.path === backend.selectedPath
                                ? (backend.isLight ? "rgba(224,62,75,0.14)" : "#3a1920")
                                : (rowMa.containsMouse ? (backend.isLight ? "#e2e8f0" : "#24212a") : "transparent")

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 7

                                Rectangle {
                                    Layout.preferredWidth: 32
                                    Layout.preferredHeight: 18
                                    radius: 3
                                    color: modelData.kind === "rtl" ? (backend.isLight ? "#dcfce7" : "#12321f")
                                         : (modelData.kind === "vcd" ? (backend.isLight ? "#dbeafe" : "#142740")
                                         : (backend.isLight ? "#fef3c7" : "#3a2e10"))
                                    Text {
                                        anchors.centerIn: parent
                                        text: modelData.kind === "rtl" ? "RTL" : (modelData.kind === "vcd" ? "VCD" : "STM")
                                        font.pixelSize: 9
                                        font.weight: Font.Bold
                                        color: modelData.kind === "rtl" ? "#4ade80"
                                             : (modelData.kind === "vcd" ? "#60a5fa" : "#fbbf24")
                                    }
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: modelData.label
                                    elide: Text.ElideMiddle
                                    font.pixelSize: 12
                                    font.family: "monospace"
                                    color: modelData.path === backend.selectedPath ? backend.fgColor : backend.mutedColor
                                    font.weight: modelData.path === backend.selectedPath ? Font.DemiBold : Font.Normal
                                }
                            }

                            MouseArea {
                                id: rowMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: backend.selectFile(modelData.path)
                                onDoubleClicked: {
                                    backend.selectFile(modelData.path)
                                    backend.runWaveAction()
                                }
                            }
                        }
                    }
                }
            }

            // Right Workspace Stack
            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: backend.activeTab

                // TAB 0: Interactive Surfer-Style Waveform Viewer
                ColumnLayout {
                    spacing: 0

                    // Wave Sub-Toolbar
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 40
                        color: backend.isLight ? "#f1f5f9" : "#14131a"

                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: backend.borderColor }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 6

                            Button { text: "◀|"; flat: true; Layout.preferredWidth: 38; onClicked: backend.jumpPrevEdge(); ToolTip.visible: hovered; ToolTip.text: "Prev edge (p)" }
                            Button { text: "|▶"; flat: true; Layout.preferredWidth: 38; onClicked: backend.jumpNextEdge(); ToolTip.visible: hovered; ToolTip.text: "Next edge (n)" }
                            Button { text: "−"; flat: true; Layout.preferredWidth: 34; onClicked: backend.zoomAt(1.35, 0.5); ToolTip.visible: hovered; ToolTip.text: "Zoom out (-)" }
                            Button { text: "+"; flat: true; Layout.preferredWidth: 34; onClicked: backend.zoomAt(0.7, 0.5); ToolTip.visible: hovered; ToolTip.text: "Zoom in (+)" }
                            Button { text: "Fit"; flat: true; onClicked: backend.fitAll(); ToolTip.visible: hovered; ToolTip.text: "Fit all (f)" }
                            Button { text: "Radix"; flat: true; onClicked: backend.cycleSelectedRadix(); ToolTip.visible: hovered; ToolTip.text: "Cycle radix (r)" }
                            Button {
                                text: backend.hasMarker ? "Clear m" : "Mark (m)"
                                flat: true
                                onClicked: { if (backend.hasMarker) backend.clearMarker(); else backend.setMarkerAtTime(backend.cursorTime) }
                            }

                            Item { Layout.fillWidth: true }

                            Label {
                                visible: backend.hasWave
                                text: "t = " + Math.round(backend.cursorTime) + " " + backend.timescale.replace(/^1/, "")
                                color: "#e879f9"
                                font.family: "monospace"
                                font.pixelSize: 12
                                font.weight: Font.Bold
                            }
                            Label {
                                visible: backend.hasWave && backend.hasMarker
                                text: "  m = " + Math.round(backend.markerTime) + "  Δt = " + Math.round(Math.abs(backend.cursorTime - backend.markerTime)) + " " + backend.timescale.replace(/^1/, "")
                                color: "#f59e0b"
                                font.family: "monospace"
                                font.pixelSize: 12
                                font.weight: Font.Bold
                            }
                        }
                    }

                    // Signal Table + Waveform Canvas Split
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: 0

                        // Pinned Signal Names / Width / Live Value Column
                        Rectangle {
                            Layout.preferredWidth: 270
                            Layout.fillHeight: true
                            color: backend.isLight ? "#ffffff" : "#131218"

                            Rectangle { anchors.right: parent.right; width: 1; height: parent.height; color: backend.borderColor }

                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 0

                                // Signal filter bar (super handy for 440+ signal VCDs)
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 34
                                    color: backend.panelColor
                                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: backend.borderColor }
                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 8
                                        anchors.rightMargin: 8
                                        spacing: 6
                                        TextField {
                                            id: sigSearchField
                                            Layout.fillWidth: true
                                            Layout.preferredHeight: 28
                                            placeholderText: "Filter " + backend.totalSignalCount + " signals (Ctrl+F)..."
                                            text: backend.signalFilter
                                            onTextChanged: backend.signalFilter = text
                                            font.pixelSize: 11
                                        }
                                    }
                                }

                                // Header aligned with WaveCanvas rulerHeight (28px)
                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 28
                                    color: backend.isLight ? "#e2e8f0" : "#171820"
                                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: backend.borderColor }

                                    RowLayout {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 8
                                        spacing: 6
                                        Label { Layout.fillWidth: true; text: "Signal"; color: backend.mutedColor; font.pixelSize: 11; font.weight: Font.Bold }
                                        Label { Layout.preferredWidth: 28; text: "W"; color: backend.mutedColor; font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 68; text: "Value"; color: backend.mutedColor; font.pixelSize: 11; horizontalAlignment: Text.AlignRight }
                                        Label { Layout.preferredWidth: 32; text: "Rdx"; color: backend.mutedColor; font.pixelSize: 11; horizontalAlignment: Text.AlignCenter }
                                    }
                                }

                                ListView {
                                    id: sigList
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    clip: true
                                    model: backend.waveSignals
                                    boundsBehavior: Flickable.StopAtBounds
                                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                                    delegate: Rectangle {
                                        required property var modelData
                                        width: sigList.width
                                        height: 36
                                        color: modelData.index === backend.selectedSignal
                                            ? (backend.isLight ? "rgba(224,62,75,0.12)" : "rgba(224,62,75,0.20)")
                                            : "transparent"

                                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: backend.isLight ? "rgba(15,23,42,0.06)" : "rgba(255,255,255,0.05)" }

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: 10
                                            anchors.rightMargin: 8
                                            spacing: 6

                                            Text {
                                                Layout.fillWidth: true
                                                text: (modelData.index === backend.selectedSignal ? "▸ " : "") + modelData.name
                                                elide: Text.ElideRight
                                                color: backend.fgColor
                                                font.family: "monospace"
                                                font.pixelSize: 12
                                                font.weight: modelData.index === backend.selectedSignal ? Font.Bold : Font.Normal
                                            }
                                            Text {
                                                Layout.preferredWidth: 28
                                                text: modelData.width + "b"
                                                color: backend.mutedColor
                                                font.family: "monospace"
                                                font.pixelSize: 11
                                                horizontalAlignment: Text.AlignRight
                                            }
                                            Text {
                                                Layout.preferredWidth: 68
                                                text: modelData.value
                                                elide: Text.ElideRight
                                                color: modelData.width <= 1 ? (modelData.value === "1" ? "#4ade80" : "#38bdf8") : "#fbbf24"
                                                font.family: "monospace"
                                                font.pixelSize: 12
                                                font.weight: Font.Bold
                                                horizontalAlignment: Text.AlignRight
                                            }
                                            Rectangle {
                                                Layout.preferredWidth: 32
                                                Layout.preferredHeight: 20
                                                radius: 3
                                                color: backend.isLight ? "#e2e8f0" : "#24212b"
                                                Text {
                                                    anchors.centerIn: parent
                                                    text: modelData.radix
                                                    color: backend.mutedColor
                                                    font.pixelSize: 9
                                                    font.weight: Font.Bold
                                                }
                                                MouseArea {
                                                    anchors.fill: parent
                                                    cursorShape: Qt.PointingHandCursor
                                                    onClicked: backend.cycleSignalRadix(modelData.index)
                                                }
                                            }
                                        }

                                        MouseArea {
                                            anchors.fill: parent
                                            anchors.rightMargin: 42
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: backend.selectedSignal = modelData.index
                                        }
                                    }
                                }
                            }
                        }

                        // Interactive High-DPI Waveform Canvas
                        WaveCanvas {
                            id: waveCanvasItem
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            topOffset: 34
                            scrollY: Math.max(0, Math.round(sigList.contentY))
                        }
                    }
                }

                // TAB 1: Source Code Editor
                ColumnLayout {
                    spacing: 0
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        color: backend.isLight ? "#f1f5f9" : "#14131a"
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: backend.borderColor }
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            Label {
                                text: backend.selectedLabel + (backend.sourceDirty ? "  (unsaved)" : "")
                                color: backend.fgColor
                                font.family: "monospace"
                                font.pixelSize: 12
                                font.weight: Font.DemiBold
                            }
                            Item { Layout.fillWidth: true }
                            Button { text: "Save (Ctrl+S)"; flat: true; enabled: backend.sourceDirty; onClicked: backend.saveSource() }
                            Button { text: "Save & Wave (Ctrl+R)"; highlighted: true; onClicked: { backend.saveSource(); backend.runWaveAction() } }
                        }
                    }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        TextArea {
                            id: sourceArea
                            text: backend.sourceText
                            onTextChanged: { if (text !== backend.sourceText) backend.sourceText = text }
                            font.family: "monospace"
                            font.pixelSize: 13
                            color: backend.fgColor
                            background: Rectangle { color: backend.isLight ? "#ffffff" : "#0e0f14" }
                            wrapMode: TextEdit.NoWrap
                            selectByMouse: true
                            padding: 14
                        }
                    }
                }

                // TAB 2: Console / Output Log
                ColumnLayout {
                    spacing: 0
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 38
                        color: backend.isLight ? "#f1f5f9" : "#14131a"
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: backend.borderColor }
                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            Label { text: backend.consoleTitle; color: backend.fgColor; font.pixelSize: 12; font.weight: Font.Bold }
                        }
                    }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        TextArea {
                            readOnly: true
                            text: backend.consoleText
                            font.family: "monospace"
                            font.pixelSize: 13
                            color: backend.fgColor
                            background: Rectangle { color: backend.isLight ? "#ffffff" : "#0e0f14" }
                            selectByMouse: true
                            wrapMode: TextEdit.NoWrap
                            padding: 14
                        }
                    }
                }
            }
        }

        // Bottom Status Bar
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 28
            color: backend.isLight ? "#e2e8f0" : "#16141b"
            Rectangle { anchors.top: parent.top; width: parent.width; height: 1; color: backend.borderColor }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                spacing: 12

                BusyIndicator {
                    visible: backend.busy
                    running: backend.busy
                    Layout.preferredWidth: 16
                    Layout.preferredHeight: 16
                }

                Label {
                    text: backend.statusText
                    color: backend.fgColor
                    font.pixelSize: 11
                }

                Item { Layout.fillWidth: true }

                Label {
                    text: backend.workspaceDir
                    color: backend.mutedColor
                    font.family: "monospace"
                    font.pixelSize: 11
                }

                Label {
                    text: "Wheel: zoom · Drag: pan · Click: cursor · Shift+Click: marker · ?: shortcuts"
                    color: backend.mutedColor
                    font.pixelSize: 11
                }
            }
        }
    }

    // Keyboard Shortcuts Modal Overlay
    Popup {
        visible: backend.showShortcuts
        anchors.centerIn: parent
        width: 440
        modal: true
        focus: true
        padding: 20
        onClosed: backend.showShortcuts = false

        background: Rectangle {
            color: backend.panelColor
            border.color: backend.accentColor
            border.width: 2
            radius: 10
        }

        ColumnLayout {
            anchors.fill: parent
            spacing: 8
            Label { text: "Keyboard Shortcuts"; font.pixelSize: 16; font.weight: Font.Bold; color: backend.fgColor }
            GridLayout {
                columns: 2
                columnSpacing: 22
                rowSpacing: 6
                Repeater {
                    model: [
                        ["Ctrl+R", "Simulate & open waveform"],
                        ["Ctrl+L", "Run lint"],
                        ["Ctrl+S", "Save source file"],
                        ["Ctrl+1 / 2 / 3", "Switch Waves / Source / Console"],
                        ["j / k", "Move signal (or file) selection"],
                        ["h / l", "Step waveform cursor"],
                        ["n / p", "Jump to next / previous edge"],
                        ["r", "Cycle radix (HEX / DEC / BIN / SGN)"],
                        ["m / Shift+Click", "Place measurement marker (Δt)"],
                        ["+ / - / Wheel", "Zoom in / out"],
                        ["f", "Fit full waveform"],
                        ["q / Ctrl+Q", "Quit"]
                    ]
                    delegate: RowLayout {
                        required property var modelData
                        Layout.columnSpan: 2
                        Layout.fillWidth: true
                        Label { Layout.preferredWidth: 130; text: modelData[0]; font.family: "monospace"; color: backend.accentColor; font.weight: Font.Bold }
                        Label { Layout.fillWidth: true; text: modelData[1]; color: backend.fgColor }
                    }
                }
            }
        }
    }
}
