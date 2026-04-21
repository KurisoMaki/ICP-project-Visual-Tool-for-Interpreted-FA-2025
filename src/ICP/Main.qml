/**
 * @file Main.qml
 * @brief Main QML file for the Visual Automaton Studio application.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

import QtQuick 2.12
import QtQuick.Controls 2.12 

ApplicationWindow {
    id: root
    visible: true
    width: 800
    height: 600
    minimumWidth: width
    maximumWidth: width
    minimumHeight: height
    maximumHeight: height
    title: "Visual Automaton Studio"
    flags: Qt.Window | Qt.CustomizeWindowHint | Qt.WindowTitleHint | Qt.WindowSystemMenuHint | Qt.WindowMinimizeButtonHint | Qt.WindowCloseButtonHint

    property var pageStack: []
    property int fixedWidth: 800
    property int fixedHeight: 600

    property string currentGlobalDateTime: ""

    // This is horrible, but Linux ignores any other means tried to not allow user to resize this window
    onWidthChanged: {
        if (width !== fixedWidth) {
            width = fixedWidth
        }
    }

    onHeightChanged: {
        if (height !== fixedHeight) {
            height = fixedHeight
        }
    }

        // Timer to update the date and time regularly
    Timer {
        id: dateTimeUpdater
        interval: 1000 // Update every 1000 ms (1 second)
        running: true  // Start immediately
        repeat: true   // Keep repeating
        onTriggered: {
            root.currentGlobalDateTime = new Date().toLocaleString(Qt.locale(), Locale.ShortFormat) 
                                         // Or use Locale.LongFormat, or specific custom format string
            // console.log("Main.qml: Updated currentGlobalDateTime to: " + root.currentGlobalDateTime) // Optional: for debugging
        }
    }

    Text {
        id: globalDateTimeText
        // Anchoring for horizontal center at the top:
        anchors.top: parent.top
        anchors.topMargin: 5
        anchors.horizontalCenter: parent.horizontalCenter // Center horizontally within the parent (ApplicationWindow)
        
        text: root.currentGlobalDateTime 
        font.pixelSize: 11 
        color: "gray"      
        z: 10 
    }

    Item {
        id: pageContainer
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.top: globalDateTimeText.bottom // Page container starts below the date/time text
        anchors.topMargin: 5 // Optional spacing
    }

    function pushPage(pageUrl) {
        var component = Qt.createComponent(pageUrl)
        if (component.status === Component.Ready) {
            var page = component.createObject(pageContainer, {
                navigateBack: popPage,
                pushPage: pushPage
            })
            if (page) {
                if (pageStack.length > 0) {
                    pageStack[pageStack.length - 1].visible = false
                }
                pageStack.push(page)
                page.visible = true
            }
        } else {
            console.error("Failed to load", pageUrl, component.errorString())
        }
    }

    function popPage() {
        if (pageStack.length > 1) {
            var oldPage = pageStack.pop()
            oldPage.destroy()
            pageStack[pageStack.length - 1].visible = true
        }
    }

    Component.onCompleted: {
        root.currentGlobalDateTime = new Date().toLocaleString(Qt.locale(), Locale.ShortFormat);

        console.log("Pushing MainMenu")
        pushPage("MainMenu.qml")
    }
}
