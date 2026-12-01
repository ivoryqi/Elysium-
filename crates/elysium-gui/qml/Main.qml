// Compiled into the binary by cxx-qt but never rendered or run. Uses QtQuick.Controls basics only,
// so colours come from the system palette.
import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Window 2.12

import org.elysium.launcher 1.0

ApplicationWindow {
    id: root
    width: 1000
    height: 680
    visible: true
    title: qsTr("Elysium Launcher")
    color: palette.window

    Launcher {
        id: launcher
        Component.onCompleted: refresh()
    }

    function parse(s) {
        try { return JSON.parse(s || "[]") } catch (e) { return [] }
    }
    property var instances: parse(launcher.instancesJson)
    property var detail: {
        try { return JSON.parse(launcher.detailJson || "{}") } catch (e) { return {} }
    }
    property var hits: parse(launcher.searchJson)
    property string selectedDir: ""

    function select(dir) {
        selectedDir = dir
        launcher.loadInstance(dir)
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 12
            Label { text: qsTr("Elysium"); font.bold: true; font.pixelSize: 18 }
            Item { Layout.fillWidth: true }
            Label { text: launcher.accountName ? qsTr("Account: %1").arg(launcher.accountName) : qsTr("Not logged in") }
            BusyIndicator { running: launcher.busy; implicitHeight: 28; implicitWidth: 28 }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 12

        // Left: instance list + create
        ColumnLayout {
            Layout.preferredWidth: 280
            Layout.fillHeight: true
            spacing: 8

            Label { text: qsTr("Instances"); font.pixelSize: 16 }
            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: root.instances
                delegate: ItemDelegate {
                    width: list.width
                    highlighted: modelData.dir === root.selectedDir
                    text: modelData.name + "\n" + modelData.mc + (modelData.loader ? "  " + modelData.loader : "")
                    onClicked: root.select(modelData.dir)
                }
            }
            TextField { id: nameField; Layout.fillWidth: true; placeholderText: qsTr("New instance name") }
            TextField { id: mcField; Layout.fillWidth: true; placeholderText: qsTr("Minecraft version") }
            Button {
                Layout.fillWidth: true
                text: qsTr("Create instance")
                enabled: nameField.text.length > 0 && mcField.text.length > 0
                onClicked: launcher.createInstance(nameField.text, mcField.text)
            }
        }

        // Right: detail tabs
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 8

            Label {
                text: root.selectedDir === "" ? qsTr("Select or create an instance") : (root.detail.name + "  (" + root.detail.mc + ")")
                font.pixelSize: 18
            }

            TabBar {
                id: tabs
                Layout.fillWidth: true
                TabButton { text: qsTr("Play") }
                TabButton { text: qsTr("Loader") }
                TabButton { text: qsTr("Mods") }
                TabButton { text: qsTr("Settings") }
                TabButton { text: qsTr("Account") }
                TabButton { text: qsTr("Log") }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                currentIndex: tabs.currentIndex
                enabled: root.selectedDir !== "" || tabs.currentIndex === 4

                // Play
                ColumnLayout {
                    spacing: 8
                    Label { text: qsTr("Leave the offline name empty to use the logged-in Microsoft account."); wrapMode: Text.Wrap; Layout.fillWidth: true }
                    TextField { id: offlineField; placeholderText: qsTr("Offline player name (optional)") }
                    Button {
                        text: qsTr("Launch")
                        enabled: root.selectedDir !== "" && !launcher.busy
                        onClicked: { launcher.launchGame(root.selectedDir, offlineField.text); tabs.currentIndex = 5 }
                    }
                    Item { Layout.fillHeight: true }
                }

                // Loader
                ColumnLayout {
                    spacing: 8
                    Label { text: qsTr("Current: %1").arg(root.detail.loader ? root.detail.loader + " " + root.detail.loaderVersion : qsTr("vanilla")) }
                    ComboBox { id: loaderBox; model: ["", "fabric", "quilt", "forge", "neoforge"]; displayText: currentText === "" ? qsTr("vanilla (none)") : currentText }
                    TextField { id: loaderVer; placeholderText: qsTr("Loader version, e.g. 0.16.10"); enabled: loaderBox.currentText !== "" }
                    Button {
                        text: qsTr("Apply loader")
                        onClicked: launcher.setLoader(root.selectedDir, loaderBox.currentText, loaderVer.text)
                    }
                    Label { text: qsTr("Forge/NeoForge install the first time you launch (needs a matching Java)."); wrapMode: Text.Wrap; Layout.fillWidth: true }
                    Item { Layout.fillHeight: true }
                }

                // Mods
                ColumnLayout {
                    spacing: 8
                    RowLayout {
                        TextField { id: searchField; Layout.fillWidth: true; placeholderText: qsTr("Search Modrinth"); onAccepted: searchBtn.clicked() }
                        Button { id: searchBtn; text: qsTr("Search"); onClicked: launcher.searchMods(root.selectedDir, searchField.text) }
                    }
                    ListView {
                        id: hitList
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: root.hits
                        delegate: ItemDelegate {
                            width: hitList.width
                            contentItem: RowLayout {
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    Label { text: modelData.title; font.bold: true }
                                    Label { text: modelData.description; elide: Text.ElideRight; Layout.fillWidth: true; opacity: 0.7 }
                                }
                                Button {
                                    text: qsTr("Install")
                                    enabled: !launcher.busy
                                    onClicked: launcher.installMod(root.selectedDir, modelData.slug)
                                }
                            }
                        }
                    }
                }

                // Settings
                GridLayout {
                    columns: 2
                    columnSpacing: 8
                    rowSpacing: 8
                    Label { text: qsTr("Name") }
                    TextField { id: setName; Layout.fillWidth: true; text: root.detail.name || "" }
                    Label { text: qsTr("Min memory (MB)") }
                    SpinBox { id: setMin; from: 128; to: 65536; stepSize: 128; editable: true; value: root.detail.minMem || 512 }
                    Label { text: qsTr("Max memory (MB)") }
                    SpinBox { id: setMax; from: 256; to: 65536; stepSize: 256; editable: true; value: root.detail.maxMem || 2048 }
                    Label { text: qsTr("Extra JVM args") }
                    TextField { id: setJvm; Layout.fillWidth: true; text: root.detail.jvmArgs || "" }
                    Label { text: qsTr("Java path (optional)") }
                    TextField { id: setJava; Layout.fillWidth: true; text: root.detail.javaPath || ""; placeholderText: qsTr("auto-detect") }
                    Item { }
                    Button {
                        text: qsTr("Save settings")
                        onClicked: launcher.saveSettings(root.selectedDir, setName.text, setMin.value, setMax.value, setJvm.text, setJava.text)
                    }
                    Item { Layout.columnSpan: 2; Layout.fillHeight: true }
                }

                // Account
                ColumnLayout {
                    spacing: 8
                    Label { text: launcher.accountName ? qsTr("Logged in as %1").arg(launcher.accountName) : qsTr("Not logged in") }
                    Button { text: qsTr("Log in with Microsoft"); enabled: !launcher.busy; onClicked: launcher.loginStart() }
                    Label { text: launcher.loginInfo; wrapMode: Text.Wrap; Layout.fillWidth: true }
                    Item { Layout.fillHeight: true }
                }

                // Log
                ColumnLayout {
                    spacing: 8
                    RowLayout { Button { text: qsTr("Clear"); onClicked: launcher.clearLog() } }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        TextArea {
                            readOnly: true
                            text: launcher.log
                            font.family: "monospace"
                            wrapMode: TextEdit.NoWrap
                            onTextChanged: cursorPosition = length
                        }
                    }
                }
            }

            Label { Layout.fillWidth: true; text: launcher.status; wrapMode: Text.Wrap }
        }
    }
}
