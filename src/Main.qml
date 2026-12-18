import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 860
    height: 710
    minimumWidth: 700
    minimumHeight: 680
    visible: true
    title: "Opsi · Opsididitaain"
    color: theme.background

    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.background: theme.background
    Material.foreground: theme.foreground

    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    Shortcut {
        sequence: "?"
        onActivated: help.opened ? help.close() : help.open()
    }
    Shortcut {
        sequence: "Q"
        onActivated: Qt.quit()
    }
    readonly property bool loaded: backend.counts.length > 0
    onLoadedChanged: if (!loaded) selected = [true,true,true,true,false]
    readonly property bool done: backend.saved.length > 0
    readonly property color line: Qt.alpha(theme.foreground, 0.16)
    property var selected: [true, true, true, true, false]
    readonly property bool ready: selected.some((v, i) => v && backend.counts[i] > 0)
    function primary() {
        if (backend.busy || help.visible)
            return;
        if (done)
            backend.reveal();
        else if (!loaded)
            backend.pick(0);
        else if (ready)
            backend.save(selected);
    }
    Shortcut {
        sequence: "Space"
        onActivated: win.primary()
    }
    Shortcut {
        sequence: "Ctrl+O"
        enabled: !help.visible
        onActivated: backend.pick(0)
    }
    Shortcut {
        sequence: "Ctrl+D"
        enabled: !help.visible
        onActivated: backend.pick(1)
    }
    component Txt: Label {
        textFormat: Text.PlainText
        font.pixelSize: 15
        color: theme.foreground
    }
    component Action: Button {
        id: btn
        property bool filled: false
        enabled: !backend.busy
        focusPolicy: Qt.NoFocus
        leftPadding: 19
        rightPadding: 19
        implicitHeight: 44
        opacity: enabled ? 1 : 0.45
        contentItem: Txt {
            text: btn.text
            font.bold: true
            color: btn.filled ? theme.accentForeground : theme.foreground
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        background: Rectangle {
            radius: theme.radius
            border.color: btn.filled ? theme.accent : win.line
            color: btn.filled ? theme.accent : Qt.alpha(theme.foreground, btn.hovered ? 0.12 : 0.03)
            opacity: btn.down ? 0.6 : 1
        }
    }
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 32
        spacing: 16
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true
        RowLayout {
            spacing: 12
            Image {
                source: "qrc:/opsi.svg"
                sourceSize: Qt.size(40, 40)
            }
            Txt {
                text: "Opsi"
                font.pixelSize: 26
                font.bold: true
            }
            Item {
                Layout.fillWidth: true
            }
            Rectangle {
                implicitWidth: 8
                implicitHeight: 8
                radius: 4
                color: theme.light ? "#23805e" : "#93dcae"
            }
            Txt {
                text: qsTr("Local only")
                opacity: 0.8
            }
            Action {
                text: qsTr("Guide  ?")
                onClicked: help.open()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: win.line
        }
        RowLayout {
            Layout.topMargin: 6
            spacing: 12
            Repeater {
                model: [qsTr("Import"), qsTr("Review"), qsTr("Export")]
                delegate: RowLayout {
                    required property int index
                    required property string modelData
                    id: stepRow
                    property bool active: index <= (win.done ? 2 : win.loaded ? 1 : 0)
                    spacing: 10
                    Rectangle {
                        implicitWidth: 26
                        implicitHeight: 26
                        radius: 13
                        color: stepRow.active ? theme.accent : win.line
                        Txt {
                            anchors.centerIn: parent
                            text: index + 1
                            font.bold: true
                            color: stepRow.active ? theme.accentForeground : theme.foreground
                        }
                    }
                    Txt {
                        text: modelData
                        font.bold: true
                        opacity: stepRow.active ? 1 : 0.65
                    }
                    Rectangle {
                        visible: index < 2
                        Layout.fillWidth: true
                        implicitHeight: 1
                        color: win.line
                    }
                }
            }
        }
        Txt {
            Layout.topMargin: 10
            text: win.done ? qsTr("Your archive is ready") : win.loaded ? qsTr("Choose what to take") : qsTr("Bring your Claude history with you")
            font.pixelSize: 30
            font.bold: true
        }
        Txt {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            opacity: 0.8
            text: win.done ? qsTr("Unzip the archive and open START.md for a prompt to use with your next model.") : win.loaded ? qsTr("Selected categories include source files. Check for sensitive data before sharing.") : qsTr("Turn your export into Markdown and original files you can use with another AI.")
        }
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Qt.alpha(theme.accent, drop.containsDrag ? 0.18 : 0.055)
            border.color: Qt.alpha(theme.accent, 0.44)
            radius: theme.radius
            ColumnLayout {
                visible: !win.loaded || win.done
                anchors.centerIn: parent
                width: parent.width - 36
                spacing: 12
                Image {
                    Layout.alignment: Qt.AlignHCenter
                    source: "qrc:/parcel.svg"
                    sourceSize: Qt.size(252, 133)
                }
                Txt {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    text: win.done ? backend.saved : qsTr("Drop a Claude ZIP or folder here")
                    elide: Text.ElideMiddle
                    font.pixelSize: 19
                    font.bold: true
                }
                Txt {
                    Layout.alignment: Qt.AlignHCenter
                    text: win.done ? qsTr("Keep this unencrypted ZIP private.") : qsTr("You can also add JSON, memory notes and skill files.")
                    opacity: 0.8
                }
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 8
                    spacing: 10
                    Action {
                        objectName: "choose"
                        filled: true
                        text: win.done ? qsTr("Open folder") : qsTr("Choose files")
                        onClicked: win.primary()
                    }
                    Action {
                        text: win.done ? qsTr("Start over") : qsTr("Choose folder")
                        onClicked: win.done ? backend.clear() : backend.pick(1)
                    }
                }
            }
            ColumnLayout {
                visible: win.loaded && !win.done
                anchors.fill: parent
                anchors.margins: 16
                spacing: 0
                Repeater {
                    model: [qsTr("Chats"), qsTr("Memories"), qsTr("Skill files"), qsTr("Projects"), qsTr("Other files")]
                    delegate: RowLayout {
                        required property int index
                        required property string modelData
                        Layout.fillHeight: true
                        CheckBox {
                            text: modelData
                            enabled: !!backend.counts[index] && !backend.busy
                            checked: enabled && win.selected[index]
                            onClicked: {
                                let s = win.selected.slice();
                                s[index] = checked;
                                win.selected = s;
                            }
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        Txt {
                            text: backend.counts[index] || qsTr("None detected")
                            opacity: backend.counts[index] ? 1 : 0.6
                            rightPadding: 12
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 1
                    color: win.line
                }
                RowLayout {
                    Layout.topMargin: 10
                    Action {
                        text: qsTr("Add files")
                        onClicked: backend.pick(0)
                    }
                    Action {
                        text: qsTr("Clear")
                        onClicked: backend.clear()
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    Action {
                        text: qsTr("Create ZIP")
                        filled: true
                        enabled: win.ready && !backend.busy
                        onClicked: win.primary()
                    }
                }
            }
            DropArea {
                id: drop
                enabled: !backend.busy && !win.done
                anchors.fill: parent
                onDropped: event => {
                    if (event.hasUrls)
                        backend.add(Array.from(event.urls, String));
                }
            }
        }
        Txt {
            Layout.fillWidth: true
            wrapMode: Text.WrapAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight
            color: backend.status ? theme.accent : theme.foreground
            opacity: 0.82
            text: backend.busy ? qsTr("Waiting for files or processing locally…") : backend.status || (win.loaded ? backend.paths.join("  ·  ") : qsTr("Find your export in Claude under Settings → Privacy → Export data."))
        }
    }
    Dialog {
        id: help
        objectName: "help"
        anchors.centerIn: parent
        modal: true
        focus: true
        width: 560
        title: qsTr("Moving with Opsi")
        standardButtons: Dialog.Close
        background: Rectangle {
            color: theme.background
            border.color: win.line
            radius: theme.radius
        }
        contentItem: Txt {
            wrapMode: Text.Wrap
            lineHeight: 1.3
            text: qsTr("Save your Claude export while you have access. Opsi can only read files you already have. Add missing memories as memories.md and drop skill folders separately.\n\nReview the selection. Other files may include account details or recordings. Folders include all non-hidden files. Avoid unrelated folders.\n\nSave under a new filename. Unzip locally and use index.json to find chats. Attach selected Markdown to a new conversation. Review scripts before installing skills.\n\nCtrl+O    Add files\nCtrl+D    Add folder\nSpace     Main action\n?             Guide\nQ            Quit")
        }
    }
}
