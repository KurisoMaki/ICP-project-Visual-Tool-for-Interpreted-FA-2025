/**
 * @file CustomButton.qml
 * @brief Custom button component for the ICP application.
 * @authors Bedřich Petrášek (xpetra31)
 */

import QtQuick 2.12

Rectangle {
    id: button
    width: 120
    height: 30
    color: buttonMouseArea.pressed ? "#c0c0c0" : (buttonMouseArea.containsMouse ? "#e0e0e0" : "#d0d0d0")
    border.color: "#808080"
    border.width: 1
    radius: 3

    property string text: ""
    signal clicked()

    Text {
        anchors.centerIn: parent
        text: button.text
        color: "black"
    }

    MouseArea {
        id: buttonMouseArea
        anchors.fill: parent
        hoverEnabled: true
        onClicked: button.clicked()
    }
}

