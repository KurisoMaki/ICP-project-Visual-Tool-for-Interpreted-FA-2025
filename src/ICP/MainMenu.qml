/**
 * @file MainMenu.qml
 * @brief QML file for the main menu of the ICP application.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

import QtQuick 2.12
    Item {
        id: window
        width: 800
        height: 600
        property var navigateBack
        property var pushPage: null
        Rectangle {
            id: mainMenu
            anchors.fill: parent
            color: "#f0f0f0"
            visible: true

            Column {
                anchors.centerIn: parent
                spacing: 20
                width: 300

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "Main Menu"
                    font.pixelSize: 32
                    font.bold: true
                }


                Rectangle {
                    width: parent.width
                    height: 50
                    color: automatEditorMouseArea.pressed ? "#c0c0c0" : "#e0e0e0"
                    radius: 5

                    Text {
                        anchors.centerIn: parent
                        text: "Create new automaton"
                        font.pixelSize: 16
                    }

                    MouseArea {
                        id: automatEditorMouseArea
                        anchors.fill: parent
                        onClicked: {
                            automatonManager.isRunning = false
                            automatonManager.path = "N/A"
                            console.log(automatonManager.isRunning)
                            root.pushPage("AutomatEditor.qml")
                        }
                    }
                }
                Rectangle {
                    width: parent.width
                    height: 50
                    color: existingAutomatonsMouseArea.pressed ? "#c0c0c0" : "#e0e0e0"
                    radius: 5

                    Text {
                        anchors.centerIn: parent
                        text: "View running automatons"
                        font.pixelSize: 16
                    }

                    MouseArea {
                        id: existingAutomatonsMouseArea
                        anchors.fill: parent
                        onClicked: {
                            root.pushPage("ExistingAutomatons.qml")
                        }
                    }
                }
                Rectangle {
                    width: parent.width
                    height: 50
                    color: exitMouseArea.pressed ? "#c0c0c0" : "#e0e0e0"
                    radius: 5

                    Text {
                        anchors.centerIn: parent
                        text: "Exit"
                        font.pixelSize: 16
                    }

                    MouseArea {
                        id: exitMouseArea
                        anchors.fill: parent
                        onClicked: {
                            Qt.quit()
                        }
                    }
                }
            }
        }
    }

