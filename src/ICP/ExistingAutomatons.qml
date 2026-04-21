/**
  * @file ExistingAutomatons.qml
  * @brief QML file for displaying existing automatons and their details.
  * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)  
*/

import QtQuick 2.12
import QtQuick.Layouts 1.12
import QtQuick.Controls 2.12

Rectangle {
    id: root
    width: 800
    height: 600
    property var navigateBack: null
    property var pushPage: null

    Component.onCompleted: {
        console.log("ExistingAutomatons.qml: Component.onCompleted - initial load.");
        existingAutomatonListModel.loadFromDatabase();
    }

    onVisibleChanged: {
        if (visible) {
            console.log("ExistingAutomatons.qml: Page became visible, reloading database.");
            existingAutomatonListModel.loadFromDatabase();
        } else {
            console.log("ExistingAutomatons.qml: Page became hidden.");
        }
    }

    Row {
        width: parent.width
        height: parent.height
        Rectangle { 
            width: 150
            height: parent.height
            color: "#f0f0f0"
            border.color: "#cccccc"
            Column {
                anchors.centerIn: parent
                spacing: 10
                CustomButton {
                    text: "Go Back"
                    onClicked: {
                        root.navigateBack()
                    }
                }
                CustomButton {
                    text: "Load From File"
                    onClicked: {
                        automatonManager.isRunning = false;
                        automatonManager.path = "LOAD"
                        root.pushPage("AutomatEditor.qml")
                    }
                }
            }
        }
        Item { 
            width: parent.width - 150
            height: parent.height

            Column {
                spacing: 10
                anchors.fill: parent
                anchors.margins: 10

                Repeater {
                    model: existingAutomatonListModel
                    delegate: Rectangle {
                        id: delegateItemRoot 

                        width: parent.width
                        height: 75
                        color: "#f0f0f0"
                        border.color: "#cccccc"
                        radius: 5

                        RowLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 10

                            ColumnLayout {
                                Layout.fillWidth: true
                                
                                Text {
                                    text: "<b>Name:</b> " + model.name
                                    font.pixelSize: 14
                                    elide: Text.ElideRight   
                                }
                                Text {
                                    text: "<b>Port:</b> " + model.port
                                    font.pixelSize: 14
                                }
                                Text {
                                    text: "<b>Path:</b> " + model.completePath
                                    font.pixelSize: 11 
                                    wrapMode: Text.NoWrap 
                                    elide: Text.ElideMiddle 
                                    Layout.fillWidth: true
                                }
                            }

                            ColumnLayout {
                                id: buttonColumn
                                spacing: 5
                                Layout.alignment: Qt.AlignTop | Qt.AlignRight

                                Row {
                                    spacing: 5
                                    CustomButton {
                                        text: "Connect"
                                        width: 80; height: 25
                                        onClicked: {
                                            console.log("Attempting to Connect to port: " + model.port + " for automaton: " + model.name);
                                            automatonManager.isRunning = true;
                                            automatonManager.path = model.completePath;
                                            automatonManager.port = model.port;
                                            root.pushPage("AutomatEditor.qml");
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}