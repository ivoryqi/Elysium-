// UNBUILT / UNRUN. Uses only QtQuick.Controls basics so it follows the system palette.
import QtQuick 2.12
import QtQuick.Controls 2.12
import QtQuick.Layouts 1.12
import QtQuick.Window 2.12

import org.elysium.launcher 1.0

ApplicationWindow {
    id: root
    width: 900
    height: 600
    visible: true
    title: qsTr("Elysium Launcher")
    color: palette.window

    Launcher {
        id: launcher
        Component.onCompleted: refresh()
    }

    property var instances: {
        try { return JSON.parse(launcher.instancesJson || "[]") } catch (e) { return [] }
    }
    property string selectedDir: ""

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Label {
            text: qsTr("Instances")
            font.pixelSize: 20
            color: palette.text
        }

        ListView {
            id: list
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: root.instances
            delegate: ItemDelegate {
                width: list.width
                highlighted: modelData.dir === root.selectedDir
                text: modelData.name + "   " + modelData.mc + (modelData.loader ? "   " + modelData.loader : "")
                onClicked: root.selectedDir = modelData.dir
            }
        }

        RowLayout {
            spacing: 8
            TextField { id: playerField; placeholderText: qsTr("Offline player name"); text: "Player" }
            Button {
                text: qsTr("Launch")
                enabled: root.selectedDir !== "" && !launcher.busy && playerField.text.length > 0
                onClicked: launcher.launchOffline(root.selectedDir, playerField.text)
            }
        }

        RowLayout {
            spacing: 8
            TextField { id: nameField; placeholderText: qsTr("New instance name") }
            TextField { id: mcField; placeholderText: qsTr("Minecraft version, e.g. 1.20.1") }
            Button {
                text: qsTr("Create")
                enabled: nameField.text.length > 0 && mcField.text.length > 0
                onClicked: launcher.createInstance(nameField.text, mcField.text)
            }
        }

        RowLayout {
            spacing: 8
            TextField { id: modField; placeholderText: qsTr("Modrinth slug, e.g. sodium") }
            Button {
                text: qsTr("Install mod into selected")
                enabled: root.selectedDir !== "" && modField.text.length > 0 && !launcher.busy
                onClicked: launcher.installMod(root.selectedDir, modField.text)
            }
        }

        Label {
            Layout.fillWidth: true
            text: launcher.status
            color: palette.text
            wrapMode: Text.Wrap
        }
    }
}
