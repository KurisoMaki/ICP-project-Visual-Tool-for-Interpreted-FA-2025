/// @file AutomatEditor.qml
/// @author Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
/// @brief Defines the main user interface for creating, editing, and simulating finite automata.
///
/// This QML component provides a graphical editor for automaton states and transitions,
/// controls for managing automaton properties (name, inputs, outputs, variables),
/// and an interface for interacting with a backend automaton interpreter during simulation.

import QtQuick 2.12
import QtQuick.Layouts 1.3
import QtQuick.Controls 2.12

Rectangle {
    id: root
    width: 800
    height: 600
    visible: true
    property bool viewOnlyMode: false

    property bool processingMessage: false

    property string currentMessage: ""

    property var states: []
    property var arrows: []
    property bool addingArrow: false
    property var arrowStartState: null
    property string currentMode: "select"
    property var selectedArrow: null
    property var buttons: []
    property var selectedButton: null
    property var inputs : []
    property var variables : []
    property string currentStateName: ""
    property string currentSimulationTime: "0 ms"

    property var navigateBack: null
    property var pushPage: null

    property bool isListening: false

    property bool isInputComboboxExpanded: false;
    property ListModel inputListModel: ListModel {}
    property ListModel outputListModel: ListModel {}
    property ListModel variableListModel: ListModel {}

    property int nextStateIdCounter: 0
    property ListModel liveInputValuesModel: ListModel {}
    property ListModel liveOutputValuesModel: ListModel {}
    property ListModel liveVariableValuesModel: ListModel {}

    property int toolPanelWidth: 150
    property int combinedRightPanelWidth: 300
    property int liveDataPanelWidth: 150

    Component.onCompleted: {
        console.log("QML AutomatEditor: Component.onCompleted started. Path: " + 
                    (automatonManager ? automatonManager.path : "N/A") + 
                    ", IsRunning: " + (automatonManager ? automatonManager.isRunning : "N/A"));

        if (networkController) {
            console.log("QML AutomatEditor: networkController found. Setting up signal connections for this instance.");
            try { networkController.messageReceived.disconnect(handleNetworkMessage); } catch(e){}
            try { networkController.errorOccurred.disconnect(handleNetworkError);   } catch(e){}
            
            networkController.messageReceived.connect(handleNetworkMessage);
            networkController.errorOccurred.connect(handleNetworkError);
            console.log("QML AutomatEditor: Successfully connected to networkController signals for this instance.");
        } else {
            console.error("QML AutomatEditor: networkController is NOT available!");
        }

        loadAutomaton();
        
        if (root.visible) {
            onPageActive(); 
        }
        
        console.log("QML AutomatEditor: Component.onCompleted finished. Initial root.currentStateName: " + root.currentStateName);
    }

    onVisibleChanged: {
        if (visible) {
            console.log("QML AutomatEditor: Page became visible. Calling onPageActive. Path: " + 
                        (automatonManager ? automatonManager.path : "N/A") + 
                        ", IsRunning: " + (automatonManager ? automatonManager.isRunning : "N/A"));
            onPageActive();
        } else {
            console.log("QML AutomatEditor: Page became hidden.");
            if (root.isListening) {
                console.log("QML AutomatEditor: Page hidden - Stopping listening via networkController for port " +
                            (automatonManager ? automatonManager.port : "N/A"));
                if (networkController) {
                    networkController.stopListening();
                }
                root.isListening = false;
            }
        }
    }

    function handleNetworkMessage(message) {
        console.log("<<<< QML: root.handleNetworkMessage TRIGGERED with raw message: >>>>\n" + message + "\n<<<< END QML raw message >>>>");
        root.processMessage(message);
    }
    function handleNetworkError(error) {
        console.error("QML: root.handleNetworkError TRIGGERED with error:", error);
    }

    Canvas {
        id: automatonCanvas
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.left: toolPanel.right
        anchors.leftMargin: 5
        anchors.right: combinedRightPanel.left
        anchors.rightMargin: 5

        onPaint: {
            var ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);

            for (var i = 0; i < arrows.length; i++) {
                var arrow = arrows[i];

                var startState = findStateById(arrow.startState);
                var endState = findStateById(arrow.endState);

                if (startState && endState) {
                    var startX = startState.x + startState.width/2;
                    var startY = startState.y + startState.height/2;
                    var endX = endState.x + endState.width/2;
                    var endY = endState.y + endState.height/2;

                    var isSelected = (selectedArrow === arrow);
                    drawArrow(ctx, startX, startY, endX, endY, arrow.label, arrow.curvature, isSelected);
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: {
                if (root.currentMode === "addState") {
                    stateDialog.visible = true
                    stateDialog.stateX = mouseX
                    stateDialog.stateY = mouseY
                } else if (root.currentMode === "select") {
                    var clickedArrow = getArrowAtPosition(mouseX, mouseY);
                    if (clickedArrow) {
                        selectArrow(clickedArrow);
                    } else {
                        deselectArrow();
                    }
                }
            }
        }

        function drawArrow(ctx, fromX, fromY, toX, toY, label, curvature, isSelected) {
            if (curvature === undefined) curvature = 0;

            ctx.lineWidth = isSelected ? 3 : 2;
            ctx.strokeStyle = isSelected ? "#FF6600" : "black";
            ctx.fillStyle = isSelected ? "#FF6600" : "black";

            var dx = toX - fromX;
            var dy = toY - fromY;
            var length = Math.sqrt(dx * dx + dy * dy);

            if (length > 0) {
                var perpX = -dy / length;
                var perpY = dx / length;

                var radius = 40;

                var normalizedDx = dx / length;
                var normalizedDy = dy / length;
                var startX = fromX + normalizedDx * radius;
                var startY = fromY + normalizedDy * radius;
                var endX = toX - normalizedDx * radius;
                var endY = toY - normalizedDy * radius;

                var midX = (startX + endX) / 2;
                var midY = (startY + endY) / 2;
                var controlX = midX + perpX * curvature * 200;
                var controlY = midY + perpY * curvature * 200;

                ctx.beginPath();
                ctx.moveTo(startX, startY);
                ctx.quadraticCurveTo(controlX, controlY, endX, endY);
                ctx.stroke();

                var endAngle;
                if (Math.abs(curvature) < 0.001) {
                    endAngle = Math.atan2(dy, dx);
                } else {
                    var tangentDx = endX - controlX;
                    var tangentDy = endY - controlY;
                    endAngle = Math.atan2(tangentDy, tangentDx);
                }

                var arrowSize = 10;
                ctx.beginPath();
                ctx.moveTo(endX, endY);
                ctx.lineTo(endX - arrowSize * Math.cos(endAngle - Math.PI/6), endY - arrowSize * Math.sin(endAngle - Math.PI/6));
                ctx.lineTo(endX - arrowSize * Math.cos(endAngle + Math.PI/6), endY - arrowSize * Math.sin(endAngle + Math.PI/6));
                ctx.closePath();
                ctx.fill();

                if (label) {
                    ctx.fillStyle = isSelected ? "#FF6600" : "blue";
                    ctx.font = "12px sans-serif";

                    var t = 0.5;
                    var labelX = (1-t)*(1-t)*startX + 2*(1-t)*t*controlX + t*t*endX;
                    var labelY = (1-t)*(1-t)*startY + 2*(1-t)*t*controlY + t*t*endY;

                    labelY -= 10;
                    labelX += 10;
                    ctx.fillText(label, labelX, labelY);
                }

                if (isSelected) {
                    ctx.strokeStyle = "#FF6600";
                    ctx.lineWidth = 3;
                }
            }
        }
    }

    Rectangle {
        id: arrowControlHandle
        width: 12
        height: 12
        radius: 6
        color: "#FF6600"
        border.color: "white"
        border.width: 1
        visible: selectedArrow !== null
        z: 10

        property var arrowRef: selectedArrow

        Component.onCompleted: updatePosition()

        function updatePosition() {
            if (selectedArrow) {
                var startState = findStateById(selectedArrow.startState);
                var endState = findStateById(selectedArrow.endState);

                if (startState && endState) {
                    var startX = startState.x + startState.width/2;
                    var startY = startState.y + startState.height/2;
                    var endX = endState.x + endState.width/2;
                    var endY = endState.y + endState.height/2;

                    var dx = endX - startX;
                    var dy = endY - startY;
                    var length = Math.sqrt(dx * dx + dy * dy);

                    var perpX = -dy / length;
                    var perpY = dx / length;

                    var midX = (startX + endX) / 2;
                    var midY = (startY + endY) / 2;

                    var curvature = selectedArrow.curvature || 0;
                    var controlX = midX + perpX * curvature * 100;
                    var controlY = midY + perpY * curvature * 100;

                    x = controlX - width/2 + automatonCanvas.x;
                    y = controlY - height/2;
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            drag.target: parent

            onPositionChanged: {
                if (drag.active && parent.arrowRef) {
                    updateArrowCurvature();
                    automatonCanvas.requestPaint();
                }
            }

            onReleased: {
                if (parent.arrowRef) {
                    updateArrowCurvature();
                    automatonCanvas.requestPaint();
                }
            }
        }
    }

    Component {
        id: customButtonComponent
        Rectangle {
            id: button
            width: 120
            height: 30
            color: !enabled ? "#a0a0a0" : (buttonMouseArea.pressed ? "#c0c0c0" : (buttonMouseArea.containsMouse ? "#e0e0e0" : "#d0d0d0"))
            border.color: "#808080"
            border.width: 1
            radius: 3
            enabled: !root.viewOnlyMode || (text === "Back" || text === "Simulate") || (text === "Inject" || text === "Variables")

            property string text: ""
            signal clicked()

            Text {
                anchors.centerIn: parent
                text: button.text
                color: button.enabled ? "black" : "#606060"
            }

            MouseArea {
                id: buttonMouseArea
                anchors.fill: parent
                hoverEnabled: true
                enabled: button.enabled
                onClicked: button.clicked()
            }
        }
    }

    Rectangle {
        id: toolPanel
        width: toolPanelWidth
        height: parent.height
        color: "#f0f0f0"
        anchors.left: parent.left
        anchors.top: parent.top

        Column {
            anchors.centerIn: parent
            spacing: 10

            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    buttons.push(item);
                    item.text = "Add State"
                    item.clicked.connect(function() {
                        root.currentMode = "addState"
                        root.addingArrow = false
                        root.arrowStartState = null
                        deselectArrow()
                        dehighlightButtons()
                        item.color = "#f5ae0a"
                    })
                }
            }

            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    buttons.push(item);
                    item.text = "Add Transition"
                    item.clicked.connect(function() {
                        root.currentMode = "addArrow"
                        root.addingArrow = true
                        root.arrowStartState = null
                        deselectArrow()
                        dehighlightButtons()
                        item.color = "#f5ae0a"
                    })
                }
            }

            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    buttons.push(item);
                    item.text = "Delete"
                    item.clicked.connect(function() {
                        root.currentMode = "delete"
                        root.addingArrow = false
                        deselectArrow()
                        dehighlightButtons()
                        item.color = "#f5ae0a"
                    })
                }
            }

            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    buttons.push(item);
                    item.text = "Select"
                    item.color = "#f5ae0a"
                    item.clicked.connect(function() {
                        root.currentMode = "select"
                        root.addingArrow = false
                        root.arrowStartState = null
                        dehighlightButtons()
                        item.color = "#f5ae0a"
                    })
                }
            }

        Loader {
                id: simulateButtonLoader
                sourceComponent: customButtonComponent
                onLoaded: {
                    var actualButton = item;

                    buttons.push(actualButton);
                    actualButton.text = "Simulate";

                    actualButton.enabled = Qt.binding(function() { return !root.viewOnlyMode; });

                    actualButton.clicked.connect(function() {

                        if (root.viewOnlyMode || !actualButton.enabled) return;

                        syncModelWithUI();
                        var assignedPortFromRun = automatonManager.run(); 
                        console.log("QML: OUT OF RUN, assigned port by automatonManager.run(): " + assignedPortFromRun);
                        
                        automatonManager.port = assignedPortFromRun; 
                        console.log("QML: automatonManager.port SET TO: " + automatonManager.port);
                        
                        if (automatonManager.port <= 0) { 
                            console.error("QML: automatonManager.run() failed or returned invalid port: " + automatonManager.port);
                            return;
                        }

                        var connectTimer = Qt.createQmlObject('import QtQuick 2.0; Timer { interval: 500; running: true; repeat: false }', root);
                        connectTimer.triggered.connect(function() {
                            console.log("QML: Timer triggered, attempting to connect to networkController on port: " + automatonManager.port);
                            if (networkController.connectToAutomaton(automatonManager.port)) { 
                                console.log("QML: networkController.connectToAutomaton reported success for port " + automatonManager.port);
                                
                                var readyMessage = "\"cmd\":\"gui_ready\";";
                                console.log("QML: Sending GUI ready message: " + readyMessage);
                                if (networkController.sendMessage(readyMessage)) {
                                    console.log("QML: GUI ready message sent successfully.");
                                } else {
                                    console.error("QML: Failed to send GUI ready message.");
                                }
                                
                                networkController.startListening(); 
                                root.viewOnlyMode = true;
                            } else {
                                console.error("QML: networkController.connectToAutomaton reported FAILED for port: " + automatonManager.port);
                                root.viewOnlyMode = false;
                            }
                            connectTimer.destroy();
                        });
                        
                        deselectArrow(); 
                        dehighlightButtons();
                        if(actualButton) actualButton.color = "#f5ae0a";
                    });
                }
            }

            Loader {
                id: stopSimulationButtonLoader
                sourceComponent: customButtonComponent
                property var actualButton: null
                onLoaded: {
                    actualButton = item;
                    buttons.push(actualButton);
                    actualButton.text = "Stop Simulation";
                    actualButton.visible = Qt.binding(function() { return root.viewOnlyMode; });
                    actualButton.enabled = Qt.binding(function() { return root.viewOnlyMode; });

                    actualButton.clicked.connect(function() {
                        if (!root.viewOnlyMode || !actualButton.enabled) return;

                        var targetPort = automatonManager.port;
                        console.log("QML: 'Stop Simulation' button clicked for port: " + targetPort);

                        if (automatonManager && typeof automatonManager.requestSendShutdownSignal === "function") {
                            if (automatonManager.requestSendShutdownSignal(targetPort)) {
                                console.log("QML: Shutdown signal sent successfully to interpreter on port " + targetPort);

                            } else {
                                console.error("QML: Failed to send shutdown signal to interpreter on port " + targetPort + ".");
                            }
                        } else {
                            console.error("QML: automatonManager.requestSendShutdownSignal function is not available!");
                        }

                        if (targetPort > 0) {
                            console.log("QML: Requesting removal of entry for port " + targetPort + " from list file.");
                            if (automatonManager.requestRemoveEntryFromFile(targetPort)) {
                                console.log("QML: Entry for port " + targetPort + " successfully requested for removal from list.");
                            } else {
                                console.warn("QML: Failed to request removal of entry for port " + targetPort + " from list (it might have already been removed by the child, or never existed).");
                            }
                        }

                        if (root.isListening) {
                            networkController.stopListening();
                            root.isListening = false;
                            console.log("QML: Stopped network listening.");
                        }
                        
                        root.viewOnlyMode = false;
                        console.log("QML: viewOnlyMode set to false.");
                        
                        deselectArrow();
                        dehighlightButtons();
                        for(var i = 0; i < buttons.length; i++){
                            if(buttons[i].text === "Select"){
                                if (buttons[i]) buttons[i].color = "#f5ae0a";
                                break;
                            }
                        }
                        root.currentMode = "select";
                        console.log("QML: UI reset to select mode.");
                    });
                }
            }

            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    buttons.push(item);
                    item.text = "Back"
                    item.clicked.connect(function() {
                       root.navigateBack()
                    });
                }
            }
            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    buttons.push(item);
                    item.text = "Save"
                    item.clicked.connect(function() {
                        syncModelWithUI();
                        console.log("QML: Attempting to save model for automaton: " + nameTextBox.text);
                        var saveSuccess = automatonManager.saveModelToFile();
                        
                        if (saveSuccess) {
                            console.log("QML: Save successful. Path: " + automatonManager.path);
                        } else {
                            console.error("QML: Save failed. Check C++ logs for reason (e.g., name collision, I/O error, or user cancel).");
                            saveErrorDialog.open();
                        }
                    });
                }
            }
        }
    }

    Dialog {
        id: saveErrorDialog
        title: "Save Error"
        standardButtons: Dialog.Ok
        modal: true
        Text { text: "Could not save the automaton. Please check the name for conflicts or ensure you have write permissions." }
    }

    Rectangle {
        id: combinedRightPanel
        width: combinedRightPanelWidth
        height: parent.height
        color: "#FAFAFA"
        anchors.right: parent.right
        anchors.top: parent.top

        RowLayout {
            anchors.fill: parent
            spacing: 5

            Rectangle {
                id: inputControlsSubPanel
                Layout.preferredWidth: 150
                Layout.fillHeight: true
                color: "#f0f0f0"

                function addInput(inputName) {
                    for (var i = 0; i < inputListModel.count; i++) {
                        if (inputListModel.get(i).stateLabel === inputName) {
                            console.log("QML addInput: Input '" + inputName + "' already exists.");
                            return;
                        }
                    }
                    inputListModel.append({"stateLabel": inputName});
                    console.log("QML addInput: Added '" + inputName + "'. Count: " + inputListModel.count);
                }

                function addOutput(outputName) {
                    for (var i = 0; i < outputListModel.count; i++) {
                        if (outputListModel.get(i).outputNameLabel === outputName) {
                            console.log("QML addOutput: Output '" + outputName + "' already exists.");
                            return; 
                        }
                    }
                    outputListModel.append({"outputNameLabel": outputName});
                    console.log("QML addOutput: Added '" + outputName + "'. Count: " + outputListModel.count);
                }

                ColumnLayout {
                    id: controlsLayout
                    anchors.fill: parent 
                    anchors.margins: 10
                    spacing: 5

                    Text {
                        text: "Name:"
                        font.pixelSize: 14
                        Layout.fillWidth: true
                    }

                    Rectangle {
                        id: nameTextBox
                        Layout.fillWidth: true
                        height: 30
                        Layout.bottomMargin: 10
                        border.color: "gray"; border.width: 1; radius: 3; color: "white"
                        property string text: automatonManager.currentModel ? automatonManager.currentModel.name : "NewAutomaton" // Initialize from model
                        
                        TextInput {
                            id: nameTextInput
                            anchors.fill: parent; anchors.margins: 5; clip: true
                            font.pixelSize: 14
                            text: nameTextBox.text
                            onEditingFinished: nameTextBox.text = text
                            enabled: !root.viewOnlyMode
                        }
                    }

                    ColumnLayout { 
                        id: simulationControls
                        Layout.fillWidth: true
                        visible: root.viewOnlyMode 
                        Layout.topMargin: visible ? 10 : 0
                        spacing: 5
                            
                        Text {
                            text: "Input value:"
                            font.pixelSize: 14
                        }

                        Rectangle {
                            id: inputTextBox
                            Layout.fillWidth: true
                            height: 30
                            border.color: "gray"
                            border.width: 1
                            radius: 3
                            color: "white"
                            property string text: ""

                            TextInput {
                                id: inputTextInput
                                anchors.fill: parent
                                anchors.margins: 5
                                clip: true
                                font.pixelSize: 14
                                onTextChanged: inputTextBox.text = text
                                enabled: root.viewOnlyMode
                            }
                        }

                        Text {
                            text: "Select input:"
                            font.pixelSize: 14
                            Layout.fillWidth: true
                            Layout.topMargin: 5
                        }

                        Item {
                            id: comboBoxContainer
                            Layout.fillWidth: true
                            height: 30

                            Rectangle {
                                id: stateComboBox
                                width: parent.width
                                height: 30
                                border.color: "gray"
                                border.width: 1
                                radius: 3
                                color: "white"
                                property string currentText: ""
                                property bool expanded: false

                                Text {
                                    id: comboBoxText
                                    text: stateComboBox.currentText || ""
                                    anchors.left: parent.left
                                    anchors.right: comboBoxArrow.left
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.leftMargin: 5
                                    clip: true
                                    font.pixelSize: 14
                                }

                                Text {
                                    id: comboBoxArrow
                                    text: "▼"
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.rightMargin: 5
                                    font.pixelSize: 12
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    enabled: inputListModel.count > 0
                                    onClicked: {
                                        stateComboBox.expanded = !stateComboBox.expanded
                                        isInputComboboxExpanded = !isInputComboboxExpanded
                                    }
                                }
                            }

                            Rectangle {
                                id: dropdownList
                                width: stateComboBox.width
                                height: stateComboBox.expanded ? Math.min(150, inputListModel.count * 30) : 0
                                clip: true
                                color: "white"
                                border.color: "gray"
                                border.width: stateComboBox.expanded ? 1 : 0
                                anchors.top: stateComboBox.bottom
                                anchors.left: stateComboBox.left
                                visible: stateComboBox.expanded
                                z: 100

                                ListView {
                                    id: inputList
                                    anchors.fill: parent
                                    model: inputListModel
                                    delegate: Rectangle {
                                        width: dropdownList.width
                                        height: 30
                                        color: mouseArea.containsMouse ? "#e0e0e0" : "white"

                                        Text {
                                            text: stateLabel
                                            anchors.verticalCenter: parent.verticalCenter
                                            anchors.left: parent.left
                                            anchors.leftMargin: 5
                                        }

                                        MouseArea {
                                            id: mouseArea
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            onClicked: {
                                                stateComboBox.currentText = stateLabel
                                                stateComboBox.expanded = false
                                                isInputComboboxExpanded = false
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
            
                    ColumnLayout { 
                        id: definitionControls
                        Layout.fillWidth: true
                        visible: !root.viewOnlyMode
                        Layout.topMargin: 0
                        spacing: 5

                        Text { 
                            text: "Define Inputs:" 
                            font.bold: true 
                            font.pixelSize: 14 
                            Layout.fillWidth: true 
                        }
                        
                        RowLayout { 
                            id: newAutomatonInputNameRow
                            Layout.fillWidth: true
                            spacing: 5
                            
                            TextField { 
                                id: newAutomatonInputName
                                Layout.fillWidth: true 
                                placeholderText: "New input name"
                                font.pixelSize: 14
                                background: Rectangle {color:"white"; border.color:"gray"} 
                            }
                            
                            Button { 
                                id: plusButtonForInput
                                text: "+" 
                                Layout.preferredWidth: 30
                                onClicked: { 
                                    if(newAutomatonInputName.text.trim() !== "") {
                                        inputControlsSubPanel.addInput(newAutomatonInputName.text.trim())
                                        newAutomatonInputName.text = ""
                                    }
                                } 
                            }
                        }
                        
                        ListView {
                            id: definedInputsListView
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(inputListModel.count * 22, 66)
                            clip: true
                            model: inputListModel
                            visible: model.count > 0
                            highlight: Rectangle { color: "lightblue"; radius: 2 }
                            focus: true
                            delegate: Rectangle {
                                width: definedInputsListView.width
                                height: 22
                                color: "transparent"
                                
                                Text { 
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 5
                                    text: "- " + model.stateLabel
                                    font.pixelSize: 12
                                }
                                
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        definedInputsListView.currentIndex = index
                                        definedOutputsListView.currentIndex = -1
                                    }
                                }
                            }
                        }
                        
                        Text { 
                            text: "Define Outputs:"
                            font.bold: true
                            font.pixelSize: 14
                            Layout.fillWidth: true
                            Layout.topMargin: 10 
                        }
                        
                        RowLayout { 
                            id: newAutomatonOutputNameRow
                            Layout.fillWidth: true
                            spacing: 5
                            
                            TextField { 
                                id: newAutomatonOutputName
                                Layout.fillWidth: true
                                placeholderText: "New output name"
                                font.pixelSize: 14
                                background: Rectangle {color:"white"; border.color:"gray"} 
                            }
                            
                            Button { 
                                id: plusButtonForOutput
                                text: "+"
                                Layout.preferredWidth: 30
                                onClicked: { 
                                    if(newAutomatonOutputName.text.trim() !== "") {
                                        inputControlsSubPanel.addOutput(newAutomatonOutputName.text.trim())
                                        newAutomatonOutputName.text = ""
                                    }
                                } 
                            }
                        }
                        
                        ListView {
                            id: definedOutputsListView
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.min(outputListModel.count * 22, 66)
                            clip: true
                            model: outputListModel
                            visible: model.count > 0
                            highlight: Rectangle { color: "lightblue"; radius: 2 }
                            focus: true
                            delegate: Rectangle {
                                width: definedOutputsListView.width
                                height: 22
                                color: "transparent"
                                
                                Text { 
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 5
                                    text: "- " + model.outputNameLabel
                                    font.pixelSize: 12
                                }
                                
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        definedOutputsListView.currentIndex = index
                                        definedInputsListView.currentIndex = -1
                                    }
                                }
                            }
                        }
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 10
                    }

                    Loader {
                        id: processButton
                        Layout.fillWidth: true
                        Layout.preferredHeight: 30
                        sourceComponent: customButtonComponent
                        visible: true
                        
                        onLoaded: {
                            item.text = Qt.binding(function() {
                                return root.viewOnlyMode ? "Inject" : "Remove"
                            })
                            
                            item.clicked.connect(function() {
                                if(root.viewOnlyMode) {
                                    var valueToInject = inputTextBox.text.trim()
                                    var inputTargetName = stateComboBox.currentText.trim()
                                    
                                    if (inputTargetName === "") {
                                        if (inputListModel.count > 0) {
                                            console.warn("No input selected in ComboBox. Please select an input to target.")
                                        } else {
                                            console.warn("No inputs available in ComboBox. Cannot inject.")
                                        }
                                        return
                                    }
                                    
                                    console.log("Targeting input port (from ComboBox): " + inputTargetName)
                                    
                                    if (valueToInject !== "" && inputTargetName !== "") {
                                        var messageToSend = "\"" + inputTargetName + "\":\"" + valueToInject + "\";"
                                        console.log("Injecting formatted message from QML: " + messageToSend)
                                        if (networkController.sendMessage(messageToSend)) {
                                            console.log("Message sent successfully via networkController.")
                                        } else {
                                            console.log("Failed to send message via networkController.")
                                        }
                                    } else {
                                        console.log("Injection value or target input name is empty. Value: '" + valueToInject + "', Target: '" + inputTargetName + "'")
                                    }
                                } else {
                                    if (inputListModel.count > 0 && definedInputsListView.currentIndex >= 0) {
                                        inputListModel.remove(definedInputsListView.currentIndex)
                                        console.log("Removed input at index: " + definedInputsListView.currentIndex)
                                    } else if (outputListModel.count > 0 && definedOutputsListView.currentIndex >= 0) {
                                        outputListModel.remove(definedOutputsListView.currentIndex)
                                        console.log("Removed output at index: " + definedOutputsListView.currentIndex)
                                    } else {
                                        console.log("No item selected to remove")
                                    }
                                }
                            })
                        }
                    }

                    Loader { 
                        id: variablesButtonLoader
                        Layout.fillWidth: true
                        Layout.preferredHeight: 30
                        sourceComponent: customButtonComponent
                        visible: true
                        onLoaded: {
                            item.text = "Variables"
                            item.clicked.connect(function() { 
                                variableDialog.visible = true 
                            })
                        }
                    }
                }
            }

            Rectangle {
                id: liveDataSubPanel
                Layout.preferredWidth: liveDataPanelWidth 
                Layout.fillHeight: true
                color: "#e8e8e8" 
                border.color: "#cccccc"
                border.width: 1

                ColumnLayout {
                    id: liveDataColumnLayout
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 5

                    Text {
                        id: simulationTimeText
                        text: "Sim Time: " + root.currentSimulationTime
                        font.pixelSize: 12
                        Layout.fillWidth: true
                    }

                    Text { 
                        text: "Live Inputs"
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter 
                    }
                    
                    ListView {
                        id: liveInputsView
                        Layout.fillWidth: true
                        Layout.preferredHeight: liveDataColumnLayout.height * 0.3
                        model: liveInputValuesModel
                        clip: true
                        delegate: Rectangle { 
                            width: liveInputsView.width
                            height: 20
                            color: index % 2 === 0 ? "#f9f9f9" : "#ffffff"
                            Text { 
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 5
                                text: model.name + ": " + model.value 
                            } 
                        }
                    }

                    Text { 
                        text: "Live Outputs"
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter 
                    }
                    
                    ListView {
                        id: liveOutputsView
                        Layout.fillWidth: true
                        Layout.preferredHeight: liveDataColumnLayout.height * 0.3
                        model: liveOutputValuesModel
                        clip: true
                        delegate: Rectangle { 
                            width: liveOutputsView.width
                            height: 20
                            color: index % 2 === 0 ? "#f9f9f9" : "#ffffff"
                            Text { 
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 5
                                text: model.name + ": " + model.value 
                            } 
                        }
                    }

                    Text { 
                        text: "Live Variables"
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter 
                    }
                    
                    ListView {
                        id: liveVariablesView
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: liveVariableValuesModel
                        clip: true
                        delegate: Rectangle { 
                            width: liveVariablesView.width
                            height: 20
                            color: index % 2 === 0 ? "#f9f9f9" : "#ffffff"
                            Text { 
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 5
                                text: model.name + ": " + model.value 
                            } 
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        id: transitionDialog
        width: 300
        height: 150
        color: "#f0f0f0"
        border.color: "black"
        border.width: 1
        anchors.centerIn: parent
        visible: false
        z: 100

        property var startState
        property var endState
        property int arrowIndex: -1

        Rectangle {
            id: dialogTitle
            width: parent.width
            height: 30
            color: "#d0d0d0"

            Text {
                text: "Transition Properties"
                anchors.centerIn: parent
                font.bold: true
            }
        }


        Column {
            anchors.top: dialogTitle.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 10
            spacing: 10

            Text {
                text: "Input Symbol:"
            }

            Rectangle {
                id: transitionInput
                width: parent.width
                height: 30
                border.color: "gray"
                border.width: 1
                color: "white"

                property string text: ""
                property string placeholderText: "Enter input condition"

                TextInput {
                    id: textInput
                    anchors.fill: parent
                    anchors.margins: 5
                    text: transitionInput.text
                    clip: true
                    onTextChanged: transitionInput.text = text
                    enabled: !root.viewOnlyMode
                }

                Text {
                    anchors.fill: textInput
                    anchors.margins: 5
                    text: transitionInput.placeholderText
                    color: "#aaa"
                    visible: textInput.text === ""
                }
            }

            Row {
                spacing: 10
                anchors.right: parent.right

                Loader {
                    sourceComponent: customButtonComponent
                    onLoaded: {
                        item.text = "Cancel"
                        item.clicked.connect(function() {
                            transitionDialog.visible = false
                        })
                    }
                }

                Loader {
                    sourceComponent: customButtonComponent
                    onLoaded: {
                        item.text = "OK"
                        item.clicked.connect(function() {
                            var transitionLabelText = transitionInput.text.trim();
                            console.log("TransitionDialog OK clicked: StartState QML Item Label: '" +
                                        (transitionDialog.startState ? transitionDialog.startState.stateLabel : "NULL_START_STATE_ITEM") +
                                        "', EndState QML Item Label: '" +
                                        (transitionDialog.endState ? transitionDialog.endState.stateLabel : "NULL_END_STATE_ITEM") +
                                        "', Label from input: '" + transitionLabelText + "', Editing arrowIndex: " + transitionDialog.arrowIndex);

                            if (!transitionDialog.startState || !transitionDialog.endState) {
                                console.error("TransitionDialog OK: Critical error - startState or endState QML item is null/undefined!");
                                transitionDialog.visible = false;
                                return;
                            }

                            if (typeof transitionDialog.startState.stateId === 'undefined' || transitionDialog.startState.stateId < 0 ||
                                typeof transitionDialog.endState.stateId === 'undefined' || transitionDialog.endState.stateId < 0) {
                                console.error("TransitionDialog OK: Critical error - startState or endState QML item has invalid stateId! StartID: " +
                                            transitionDialog.startState.stateId + ", EndID: " + transitionDialog.endState.stateId);
                                transitionDialog.visible = false;
                                return;
                            }


                            if (transitionDialog.arrowIndex >= 0 && transitionDialog.arrowIndex < arrows.length) {
                                arrows[transitionDialog.arrowIndex].label = transitionLabelText;
                                console.log("TransitionDialog OK: Successfully edited label of existing arrow (index " + transitionDialog.arrowIndex + ") to '" + transitionLabelText + "'");
                            } else {
                                var reverseIdx = getReverseTransitionIndex(
                                    transitionDialog.startState,
                                    transitionDialog.endState
                                );
                                var newCurvature = 0;
                                if (reverseIdx !== -1) { // reverseIdx může být 0
                                    newCurvature = 0.2;
                                    if (Math.abs(arrows[reverseIdx].curvature || 0) < 0.001) {
                                        arrows[reverseIdx].curvature = -0.2;
                                    }
                                    console.log("TransitionDialog OK: Reverse transition found at index " + reverseIdx + ", applying curvature.");
                                }
                                createArrow(
                                    transitionDialog.startState,
                                    transitionDialog.endState,
                                    transitionLabelText,
                                    newCurvature
                                );
                            }
                            automatonCanvas.requestPaint();
                            transitionDialog.visible = false;
                        })
                    }
                }
            }
        }
    }

    Rectangle {
        id: stateDialog
        width: 300
        height: 200
        color: "#f0f0f0"
        border.color: "black"
        border.width: 1
        anchors.centerIn: parent
        visible: false
        z: 100

        property int stateX: 0
        property int stateY: 0

        Rectangle {
            id: stateDialogTitle
            width: parent.width
            height: 30
            color: "#d0d0d0"

            Text {
                text: "State Properties"
                anchors.centerIn: parent
                font.bold: true
            }
        }

        Column {
            anchors.top: stateDialogTitle.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 10
            spacing: 10

            Text {
                text: "State Name:"
            }

            Rectangle {
                id: stateNameInput
                width: parent.width
                height: 30
                border.color: "gray"
                border.width: 1
                color: "white"

                property string text: ""
                property string placeholderText: "Enter state name"

                TextInput {
                    id: stateNameTextInput
                    anchors.fill: parent
                    anchors.margins: 5
                    text: stateNameInput.text
                    clip: true
                    onTextChanged: stateNameInput.text = text
                    enabled: !root.viewOnlyMode
                }

                Text {
                    anchors.fill: stateNameTextInput
                    anchors.margins: 5
                    text: stateNameInput.placeholderText
                    color: "#aaa"
                    visible: stateNameTextInput.text === ""
                }
            }

            Text {
                text: "Output Value:"
            }

            Rectangle {
                id: stateOutputInput
                width: parent.width
                height: 30
                border.color: "gray"
                border.width: 1
                color: "white"

                property string text: ""
                property string placeholderText: "Enter output value"

                TextInput {
                    id: stateOutputTextInput
                    anchors.fill: parent
                    anchors.margins: 5
                    text: stateOutputInput.text
                    clip: true
                    onTextChanged: stateOutputInput.text = text
                    enabled: !root.viewOnlyMode
                }

                Text {
                    anchors.fill: stateOutputTextInput
                    anchors.margins: 5
                    text: stateOutputInput.placeholderText
                    color: "#aaa"
                    visible: stateOutputTextInput.text === ""
                }
            }

            Row {
                spacing: 10
                anchors.right: parent.right

                Loader {
                    sourceComponent: customButtonComponent
                    onLoaded: {
                        item.text = "Cancel"
                        item.clicked.connect(function() {
                            stateDialog.visible = false
                        })
                    }
                }

                Loader {
                    sourceComponent: customButtonComponent
                    onLoaded: {
                        item.text = "OK"
                        item.clicked.connect(function() {
                            var stateName = stateNameInput.text.trim() || "S" + root.nextStateIdCounter;
                            var outputValue = stateOutputInput.text.trim();

                            addState(stateDialog.stateX, stateDialog.stateY, stateName, outputValue, root.nextStateIdCounter);
                            root.nextStateIdCounter++;

                            stateNameInput.text = "";
                            stateOutputInput.text = "";
                            stateDialog.visible = false;
                        })
                    }
                }
            }
        }
    }

    Rectangle {
        id: variableDialog
        width: 600
        height: 400
        color: "#f0f0f0"
        border.color: "black"
        border.width: 1
        anchors.centerIn: parent
        visible: false
        z: 100
        ListModel {
            id: variableListModel
        }

        Rectangle {
            id: variableDialogTitle
            width: parent.width
            height: 30
            color: "#d0d0d0"
            Text {
                text: "Variables"
                anchors.centerIn: parent
                font.bold: true
            }
        }

        Column {
            id: variableListColumn
            anchors.top: variableDialogTitle.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: buttonRow.top
            anchors.margins: 10
            spacing: 10

            ListView {
                id: variableList
                anchors.fill: parent
                model: variableListModel
                spacing: 5
                clip: true

                delegate: Rectangle {
                    width: variableList.width
                    height: 30
                    color: "transparent"

                    Row {
                        width: parent.width
                        height: parent.height
                        spacing: 10

                        Rectangle {
                            width: parent.width / 2 - 5
                            height: parent.height
                            border.color: "#c0c0c0"
                            border.width: 1
                            color: "#ffffff"

                            TextInput {
                                id: variableName
                                text: Name
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 5
                                anchors.right: parent.right
                                anchors.rightMargin: 5
                                clip: true
                                onEditingFinished: {
                                    model.Name = text
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width / 2 - 5
                            height: parent.height
                            border.color: "#c0c0c0"
                            border.width: 1
                            color: "#ffffff"

                            TextInput {
                                id: variableValue
                                text: Value
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.left: parent.left
                                anchors.leftMargin: 5
                                anchors.right: parent.right
                                anchors.rightMargin: 5
                                clip: true
                                onEditingFinished: {
                                    model.Value = text
                                }
                            }
                        }
                    }
                }
            }
        }

        Row {
            id: buttonRow
            spacing: 10
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 10

            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    item.text = "Add Variable"
                    item.clicked.connect(function() {
                        variableListModel.append({
                            "Name": "",
                            "Value": ""
                        })

                        variableList.positionViewAtEnd()
                    })
                }
            }
            Loader {
                sourceComponent: customButtonComponent
                onLoaded: {
                    item.text = "Close"
                    item.clicked.connect(function() {
                        variableDialog.visible = false
                    })
                }
            }
        }
    }
    Rectangle {
        id: modalBackground
        anchors.fill: parent
        color: "black"
        opacity: 0.3
        visible: transitionDialog.visible || variableDialog.visible || stateDialog.visible
        z: 50

        MouseArea {
            anchors.fill: parent
            onClicked: {}
        }
    }

    Component {
        id: stateItemComponent
        Rectangle {
            id: stateItem
            width: 80
            height: 80
            radius: 40
            border.color: "black"
            border.width: 2

            property string stateLabel: "S0"
            property string outputLabel: "0"
            property int stateId: -1

            Connections {
                target: root
                function onCurrentStateNameChanged() {
                    var isNowCurrent = (stateItem.stateLabel === root.currentStateName);
                    var newColor = isNowCurrent ? "red" : "blue";
                    console.log("StateItem (Label: " + stateItem.stateLabel + ", ID: " + stateItem.stateId + "): root.currentStateName is '" + root.currentStateName + "'. Setting color imperatively to: " + newColor);
                    if (stateItem.color !== newColor) {
                        stateItem.color = newColor; 
                    } else {
                        console.log("StateItem (Label: " + stateItem.stateLabel + "): Color is already " + newColor + ", no change.");
                    }
                    stateItem.update(); 
                }
            }

            color: {
                var isCurrent = (stateItem.stateLabel === root.currentStateName);
                console.log("StateItem (Label: " + stateItem.stateLabel + ", ID: " + stateItem.stateId + ") - EVALUATING color: stateLabel ('" + stateItem.stateLabel + "') vs root.currentStateName ('" + root.currentStateName + "'). Is current? " + isCurrent);
                return isCurrent ? "red" : "blue";
            }

            onColorChanged: {
                 console.log("StateItem (Label: " + stateItem.stateLabel + ", ID: " + stateItem.stateId + "): Visual color property (imperatively set) DID CHANGE to " + color);
            }

            Text {
                anchors.centerIn: parent
                text: stateItem.stateLabel + "\n(" + (stateItem.stateLabel == root.currentStateName ? "CURRENT" : "not current") + ")"
                color: "white"
                horizontalAlignment: Text.AlignHCenter
            }

            MouseArea {
                id: dragArea
                anchors.fill: parent
                drag.target: stateItem 
                onPositionChanged: {
                    if (drag.active) {
                        automatonCanvas.requestPaint()
                        if (selectedArrow !== null) {
                            arrowControlHandle.updatePosition()
                        }
                    }
                }

                onReleased: {
                    if (!root.viewOnlyMode) {
                        automatonCanvas.requestPaint()
                        if (selectedArrow !== null) {
                            arrowControlHandle.updatePosition()
                        }
                    }
                }
                                onClicked: {
                    var localStateItem = stateItem; 
                    if (root.viewOnlyMode) {
                        console.log("StateItem (Label: " + localStateItem.stateLabel + ", ID: " + localStateItem.stateId + ") clicked in viewOnlyMode. No action.");
                        return;
                    }

                    console.log("StateItem (Label: " + localStateItem.stateLabel + ", ID: " + localStateItem.stateId + ") clicked. Current mode: '" + root.currentMode +
                                "', root.addingArrow: " + root.addingArrow +
                                ", root.arrowStartState: " + (root.arrowStartState ? root.arrowStartState.stateLabel + " (ID: " + root.arrowStartState.stateId + ")" : "null"));

                    if (root.currentMode === "delete") {
                        deleteState(localStateItem);
                    } else if (root.currentMode === "select") {
                        setCurrentState(stateItem.stateLabel)
                        console.log("StateItem (Label: " + localStateItem.stateLabel + ") clicked in 'select' mode.");
                    } else if (root.currentMode === "addArrow") {
                        if (!root.addingArrow) {
                            console.warn("StateItem onClicked: In 'addArrow' mode, but root.addingArrow is false! This is inconsistent.");
                            root.addingArrow = true; 
                        }

                        if (root.arrowStartState === null) {
                            root.arrowStartState = localStateItem; 
                            console.log("Add Transition: Start state QML Item set to: Label='" + localStateItem.stateLabel + "', ID=" + localStateItem.stateId);

                        } else {

                            console.log("Add Transition: End state QML Item selected: Label='" + localStateItem.stateLabel + "', ID=" + localStateItem.stateId +
                                        ". Current arrowStartState: Label='" + root.arrowStartState.stateLabel + "', ID=" + root.arrowStartState.stateId);

                            if (root.arrowStartState === localStateItem) {
                                console.log("Add Transition: Clicked on the same state for start and end. Creating self-loop.");
                            }

                            transitionDialog.startState = root.arrowStartState; 
                            transitionDialog.endState = localStateItem;
                            
                            transitionDialog.arrowIndex = getExistingTransitionIndex(root.arrowStartState, localStateItem);
                            if(transitionDialog.arrowIndex === -1) {
                                transitionInput.text = "";
                                console.log("Add Transition: Dialog opening for NEW transition from '" + root.arrowStartState.stateLabel + "' to '" + localStateItem.stateLabel + "'.");
                            } else {
                                transitionInput.text = arrows[transitionDialog.arrowIndex].label;
                                console.log("Add Transition: Dialog opening for EDITING existing transition (index " + transitionDialog.arrowIndex + ") from '" + root.arrowStartState.stateLabel + "' to '" + localStateItem.stateLabel + "'. Label: '" + arrows[transitionDialog.arrowIndex].label + "'");
                            }
                            
                            transitionDialog.visible = true;
                                               
                            root.arrowStartState = null;
                        }
                    }
                }
            }
        }
    }

    function processMessage(message) {
        root.processingMessage = true;
        console.log("<<<< QML: processMessage FUNCTION CALLED with: >>>>\n" + message + "\n<<<< END QML processMessage input >>>>");

        var lines = message.split('\n');
        var stateUpdatedThisMessage = false;
        
        liveInputValuesModel.clear();
        liveOutputValuesModel.clear();
        liveVariableValuesModel.clear();

        if (lines.length > 0) {
            var stateLine = lines[0];
            if (stateLine.startsWith("STAV:")) {
                var newStateName = stateLine.substring("STAV:".length).trim();
                console.log("QML processMessage: Extracted newStateName: '" + newStateName + "'");
                if (newStateName && newStateName !== "") { 
                    if (newStateName !== root.currentStateName) {
                        console.log("QML: Updating current state from '" + root.currentStateName + "' to: '" + newStateName + "'");
                        setCurrentState(newStateName);
                    } else {
                        console.log("QML processMessage: newStateName '" + newStateName + "' is same as root.currentStateName ('" + root.currentStateName + "'). Forcing setCurrentState for refresh.");
                        setCurrentState(newStateName);
                    }
                } else {
                    console.warn("QML processMessage: Extracted empty newStateName from STAV line.");
                }
            } else {
                console.warn("QML processMessage: Message line 0 does not start with STAV:: '" + stateLine + "'");
            }
        } else {
            console.warn("QML processMessage: Received empty message or message without newline.");
        }

        if (lines.length > 1 && lines[1].trim() !== "") {
            var outputPairs = lines[1].split(';');
            for (var i = 0; i < outputPairs.length; i++) {
                var pair = outputPairs[i].split(':');
                if (pair.length === 2) {
                    var name = pair[0].trim();
                    var value = pair[1].trim();
                    if (name !== "") {
                        liveOutputValuesModel.append({ "name": name, "value": value });
                        console.log("QML processMessage: Added to liveOutputValuesModel - Name: " + name + ", Value: " + value);
                    }
                }
            }
        } else if (lines.length > 1) {
            console.log("QML processMessage: Output line (line 1) is present but empty or only whitespace.");
        }

        if (lines.length > 2 && lines[2].trim() !== "") {
            var variablePairs = lines[2].split(';');
            for (var j = 0; j < variablePairs.length; j++) {
                var varPair = variablePairs[j].split(':');
                if (varPair.length === 2) {
                    var varName = varPair[0].trim();
                    var varValue = varPair[1].trim();

                    if (varName !== "") {
                        var isInput = false;
                        for (var k_in = 0; k_in < root.inputListModel.count; k_in++) {
                            if (root.inputListModel.get(k_in).stateLabel === varName) { 
                                isInput = true;
                                break;
                            }
                        }

                        var isAlreadyDisplayedAsOutput = false;
                        for (var k_out = 0; k_out < liveOutputValuesModel.count; k_out++) {
                            if (liveOutputValuesModel.get(k_out).name === varName) {
                                isAlreadyDisplayedAsOutput = true;
                                break;
                            }
                        }

                        if (isInput) {
                            var alreadyInInputsModel = false;
                            for(var l_in=0; l_in < liveInputValuesModel.count; ++l_in) {
                                if(liveInputValuesModel.get(l_in).name === varName) {
                                    alreadyInInputsModel = true;
                                    liveInputValuesModel.setProperty(l_in, "value", varValue);
                                    break;
                                }
                            }
                            if (!alreadyInInputsModel) {
                                liveInputValuesModel.append({ "name": varName, "value": varValue });
                            }
                            console.log("QML processMessage: Updated/Added to liveInputValuesModel - Name: " + varName + ", Value: " + varValue);
                        } else if (!isAlreadyDisplayedAsOutput) {
                            liveVariableValuesModel.append({ "name": varName, "value": varValue });
                            console.log("QML processMessage: Added to liveVariableValuesModel - Name: " + varName + ", Value: " + varValue);
                        }
                    }
                }
            }
        } else if (lines.length > 2) {
             console.log("QML processMessage: Variables line (line 2) is present but empty or only whitespace.");
        }

        if (lines.length > 3 && lines[3].startsWith("SIMTIME:")) {
            var timeStr = lines[3].substring("SIMTIME:".length).trim();
            root.currentSimulationTime = timeStr + " ms";
            console.log("QML processMessage: Simulation time: " + root.currentSimulationTime);
        } else if (lines.length > 3) {
            if (lines.length > 2 && lines[2].startsWith("SIMTIME:")) {
                var timeStr = lines[2].substring("SIMTIME:".length).trim();
                root.currentSimulationTime = timeStr + " ms";
            } else if (lines.length > 1 && lines[1].startsWith("SIMTIME:")) {
                 var timeStr = lines[1].substring("SIMTIME:".length).trim();
                root.currentSimulationTime = timeStr + " ms";
            }
        }

        console.log("QML processMessage: Counts - Inputs: " + liveInputValuesModel.count +
                                        ", Outputs: " + liveOutputValuesModel.count +
                                        ", Variables: " + liveVariableValuesModel.count);

        var timer = Qt.createQmlObject('import QtQuick 2.12; Timer {interval: 50; repeat: false; running: true;}', root);
        timer.triggered.connect(function() {
            root.processingMessage = false;
            timer.destroy();
        });
    }

    function setCurrentState(stateName) {
        console.log("<<<< QML: setCurrentState CALLED with: '" + stateName + "'. Old root.currentStateName: '" + root.currentStateName + "' >>>>");
        var oldName = root.currentStateName; 

        if (oldName !== stateName) {
            root.currentStateName = stateName;
            console.log("<<<< QML: root.currentStateName UPDATED to: '" + root.currentStateName + "' >>>>");
        } else {
            console.log("<<<< QML: root.currentStateName is ALREADY '" + stateName + "'. Forcing refresh for bindings. >>>>");
            root.currentStateName = ""; 
            root.currentStateName = stateName; 
        }
        console.log("<<<< QML: setCurrentState FINISHED. Requesting canvas paint AND individual state updates. >>>>");
        automatonCanvas.requestPaint(); 
    }

    function dehighlightButtons()
    {
        for(var i =0; i< buttons.length; i++)
        {
            buttons[i].color = "#d0d0d0"
        }
    }

    function selectArrow(arrow) {
        selectedArrow = arrow
        arrowControlHandle.arrowRef = arrow
        arrowControlHandle.updatePosition()
        automatonCanvas.requestPaint()
    }

    function deselectArrow() {
        selectedArrow = null
        automatonCanvas.requestPaint()
    }

    function isPointOnLabel(x, y, arrow) {
        var startState = findStateById(arrow.startState)
        var endState = findStateById(arrow.endState)

        if (startState && endState) {
            var startX = startState.x + startState.width/2
            var startY = startState.y + startState.height/2
            var endX = endState.x + endState.width/2
            var endY = endState.y + endState.height/2
            var radius = 40

            var dx = endX - startX
            var dy = endY - startY
            var length = Math.sqrt(dx * dx + dy * dy)
            var normalizedDx = dx / length
            var normalizedDy = dy / length
            var adjustedStartX = startX + normalizedDx * radius
            var adjustedStartY = startY + normalizedDy * radius
            var adjustedEndX = endX - normalizedDx * radius
            var adjustedEndY = endY - normalizedDy * radius

            var perpX = -dy / length
            var perpY = dx / length

            var midX = (adjustedStartX + adjustedEndX) / 2
            var midY = (adjustedStartY + adjustedEndY) / 2
            var curvature = arrow.curvature || 0
            var controlX = midX + perpX * curvature * 100
            var controlY = midY + perpY * curvature * 100

            var t = 0.5
            var labelX = (1-t)*(1-t)*adjustedStartX + 2*(1-t)*t*controlX + t*t*adjustedEndX
            var labelY = (1-t)*(1-t)*adjustedStartY + 2*(1-t)*t*controlY + t*t*adjustedEndY - 10

            var labelClickRadius = 20
            var distToLabel = Math.sqrt(Math.pow(x - labelX, 2) + Math.pow(y - labelY, 2))

            return distToLabel < labelClickRadius
        }

        return false
    }

    function getArrowAtPosition(x, y) {
        for (var i = 0; i < arrows.length; i++) {
            if (isPointOnLabel(x, y, arrows[i])) {
                return arrows[i]
            }
        }
        var threshold = 10
        for (var i = 0; i < arrows.length; i++) {
            var arrow = arrows[i]
            var startState = findStateById(arrow.startState)
            var endState = findStateById(arrow.endState)

            if (startState && endState) {
                var startX = startState.x + startState.width/2
                var startY = startState.y + startState.height/2
                var endX = endState.x + endState.width/2
                var endY = endState.y + endState.height/2

                var midX = (startX + endX) / 2
                var midY = (startY + endY) / 2

                var dx = endX - startX
                var dy = endY - startY
                var length = Math.sqrt(dx * dx + dy * dy)
                var perpX = -dy / length
                var perpY = dx / length

                var curvature = arrow.curvature || 0
                var controlX = midX + perpX * curvature * 100
                var controlY = midY + perpY * curvature * 100

                var distToControl = Math.sqrt(Math.pow(x - controlX, 2) + Math.pow(y - controlY, 2))
                if (distToControl < threshold * 2) {
                    return arrow
                }

                var distToSegment1 = distanceToLineSegment(startX, startY, controlX, controlY, x, y)
                var distToSegment2 = distanceToLineSegment(controlX, controlY, endX, endY, x, y)

                if (Math.min(distToSegment1, distToSegment2) < threshold) {
                    return arrow
                }
            }
        }

        return null
    }

    function distanceToLineSegment(x1, y1, x2, y2, px, py) {
        var A = px - x1
        var B = py - y1
        var C = x2 - x1
        var D = y2 - y1

        var dot = A * C + B * D
        var lenSq = C * C + D * D
        var param = -1

        if (lenSq !== 0) {
            param = dot / lenSq
        }

        var xx, yy

        if (param < 0) {
            xx = x1
            yy = y1
        } else if (param > 1) {
            xx = x2
            yy = y2
        } else {
            xx = x1 + param * C
            yy = y1 + param * D
        }

        var dx = px - xx
        var dy = py - yy

        return Math.sqrt(dx * dx + dy * dy)
    }

    function getExistingTransitionIndex(startState, endState) {
        for(var i = 0; i < arrows.length; i++) {
            if(arrows[i].startState === startState.stateId && arrows[i].endState === endState.stateId) {
                return i
            }
        }
        return -1
    }

    function getReverseTransitionIndex(startState, endState) {
        for(var i = 0; i < arrows.length; i++) {
            if(arrows[i].startState === endState.stateId && arrows[i].endState === startState.stateId) {
                return i
            }
        }
        return -1
    }

    function addState(x, y, label, output, idFromModel) {
        console.log("QML addState: Creating StateItem - Label: '" + label + "', Output: '" + output + "', ID from Model: " + idFromModel);
        if (typeof idFromModel === 'undefined' || idFromModel < 0) {
            console.error("QML addState: Invalid idFromModel received: " + idFromModel + ". Cannot create state.");
            return null;
        }
        var newState = stateItemComponent.createObject(automatonCanvas, {
            x: x - 40, 
            y: y - 40,
            stateLabel: label,   
            outputLabel: output, 
            stateId: idFromModel 
        });
        states.push(newState);
        return newState;
    }

    function findStateById(idToFind) { 
        if (typeof idToFind === 'undefined' || idToFind < 0) {
            return null;
        }
        for (var i = 0; i < states.length; i++) {
            if (states[i].stateId === idToFind) {
                return states[i];
            }
        }
        console.warn("findStateById: State with ID " + idToFind + " NOT FOUND in QML 'states' array (length " + states.length + ").");
        return null;
    }

    function createArrow(fromStateQMLItem, toStateQMLItem, label, curvature) {
        if (!fromStateQMLItem || typeof fromStateQMLItem.stateId === 'undefined' || fromStateQMLItem.stateId < 0 ||
            !toStateQMLItem || typeof toStateQMLItem.stateId === 'undefined' || toStateQMLItem.stateId < 0) {
            console.error("createArrow: Cannot create arrow. Invalid fromStateQMLItem or toStateQMLItem provided, or their stateId is invalid. FromID: " +
                          (fromStateQMLItem ? fromStateQMLItem.stateId : "null") + ", ToID: " + (toStateQMLItem ? toStateQMLItem.stateId : "null"));
            return null;
        }
        console.log("createArrow: Creating arrow from QML StateItem (ID: " + fromStateQMLItem.stateId + ", Label: " + fromStateQMLItem.stateLabel +
                    ") to QML StateItem (ID: " + toStateQMLItem.stateId + ", Label: " + toStateQMLItem.stateLabel + ") with label: '" + label + "'");
        var arrow = {
            startState: fromStateQMLItem.stateId,
            endState: toStateQMLItem.stateId,
            label: label,
            curvature: curvature || 0
        };
        arrows.push(arrow);
        console.log("createArrow: Arrow pushed to 'arrows' array. Current 'arrows' length: " + arrows.length);
        automatonCanvas.requestPaint();
        return arrow;
    }

    function deleteState(state) {
        if (root.viewOnlyMode) return

        deselectArrow()

        for (var i = arrows.length - 1; i >= 0; i--) {
            if (arrows[i].startState === state.stateId ||
                arrows[i].endState === state.stateId) {
                arrows.splice(i, 1)
            }
        }

        for (var j = 0; j < states.length; j++) {
            if (states[j] === state) {
                states.splice(j, 1)
                break
            }
        }

        state.destroy()
        automatonCanvas.requestPaint()
    }

    function generateGridPositions(numStates) {
        var rows = Math.ceil(Math.sqrt(numStates))
        var columns = Math.ceil(numStates / rows)
        var xSpacing = 150
        var ySpacing = 100
        var xOffset = 50
        var yOffset = 50

        var positions = []
        var stateId = 0
        for (var row = 0; row < rows; row++) {
            for (var col = 0; col < columns; col++) {
                if (stateId < numStates) {
                    positions.push({ x: xOffset + col * xSpacing, y: yOffset + row * ySpacing, id: stateId + 1 })
                    stateId++
                }
            }
        }
        return positions
    }
    function loadAutomaton() {
        viewOnlyMode = automatonManager.isRunning;
        if(automatonManager.path === "N/A" && !automatonManager.isRunning) {
            console.log("QML loadAutomaton: No automaton path, starting fresh.");
            nameTextBox.text = "NewAutomaton";
            while(states.length > 0) {
                var stateToDestroy = states.pop();
                if (stateToDestroy && typeof stateToDestroy.destroy === 'function') {
                    stateToDestroy.destroy();
                }
            }
            states = [];
            arrows = [];
            inputListModel.clear();
            outputListModel.clear();
            variableListModel.clear();
            root.currentStateName = "";
            automatonCanvas.requestPaint();
            return;
        }

        console.log("QML loadAutomaton: Path: " + automatonManager.path + ", IsRunning: " + automatonManager.isRunning);
        automatonManager.getModelFromFile();
        
        console.log("QML loadAutomaton: C++ model loaded. Number of states from C++: " + automatonManager.currentModel.states.length);
        
        while(states.length > 0) {
            var stateToDestroyPop = states.pop();
            if (stateToDestroyPop && typeof stateToDestroyPop.destroy === 'function') {
                stateToDestroyPop.destroy();
            }
        }
        states = []; 
        arrows = [];
        inputListModel.clear();
        variableListModel.clear();
        root.currentStateName = "";

        var positions = generateGridPositions(automatonManager.currentModel.states.length);
        var initialNameFromModelLoaded = ""; 

        root.nextStateIdCounter = 0; 
        var maxLoadedId = -1;

        for (var i = 0; i < automatonManager.currentModel.states.length; i++) {
            var currentCppStateModel = automatonManager.currentModel.states[i];
            console.log("QML loadAutomaton: Processing C++ StateModel for QML - ID: " + currentCppStateModel.id + ", Name: " + currentCppStateModel.name + ", Output: '" + currentCppStateModel.output + "', IsInitial: " + currentCppStateModel.isInitial);
            
            var pos = positions[i] || { x: 50 + (i * 100), y: 50 };
            addState(pos.x, pos.y, currentCppStateModel.name, currentCppStateModel.output, currentCppStateModel.id); 
            if (currentCppStateModel.id > maxLoadedId) {
                maxLoadedId = currentCppStateModel.id;
            }

            if(currentCppStateModel.isInitial) {
                initialNameFromModelLoaded = currentCppStateModel.name;
                console.log("QML loadAutomaton: Found initial state in model: " + currentCppStateModel.name);
            }
        }
        root.nextStateIdCounter = maxLoadedId + 1;
        console.log("QML loadAutomaton: nextStateIdCounter set to: " + root.nextStateIdCounter + " after loading from C++ model.");

        if (initialNameFromModelLoaded !== "") {
            setCurrentState(initialNameFromModelLoaded);
            console.log("QML loadAutomaton: Initial state from model set to: '" + initialNameFromModelLoaded + "' using setCurrentState.");
        } else if (states.length > 0) {
            console.warn("QML loadAutomaton: No explicit initial state found in the C++ model. UI will not highlight an initial state until first message from interpreter.");
        } else {
            console.warn("QML loadAutomaton: No states loaded from model and no explicit initial state.");
        }

        for (var j = 0; j < automatonManager.currentModel.transitions.length; j++) {
            var transitionData = automatonManager.currentModel.transitions[j];
            var fromStateItem = findStateById(transitionData.fromState);
            var toStateItem = findStateById(transitionData.toState);

            if (fromStateItem && toStateItem) {
                var hasBidirectional = false;
                var initialCurvature = 0;

                for (var k_arrows = 0; k_arrows < arrows.length; k_arrows++) { 
                    if (arrows[k_arrows].startState === transitionData.toState &&
                        arrows[k_arrows].endState === transitionData.fromState) {
                        arrows[k_arrows].curvature = -0.2;
                        initialCurvature = 0.2;
                        break;
                    }
                }
                
                var arrowLabel = "";
                var eventPart = transitionData.input; 
                var conditionPart = transitionData.condition;
                var delayPart = transitionData.delay;

                if (eventPart && eventPart !== "") arrowLabel += eventPart;
                if (conditionPart && conditionPart !== "") arrowLabel += (arrowLabel === "" ? "" : " ") + "[" + conditionPart + "]";
                if (delayPart > 0) arrowLabel += (arrowLabel === "" ? "" : " ") + "@" + delayPart;

                console.log("QML loadAutomaton: Reconstructed arrow label: '" + arrowLabel + "' (Event: '" + eventPart + "', Cond: '" + conditionPart + "', Delay: " + delayPart + ")");
                createArrow(fromStateItem, toStateItem, arrowLabel, initialCurvature);
            } else {
                console.warn("QML loadAutomaton: Could not find from/to state for transition from C++ model: fromID=" + transitionData.fromState + ", toID=" + transitionData.toState);
            }
        }

        for(var k_inputs = 0; k_inputs < automatonManager.currentModel.inputs.length; k_inputs++) {
            inputListModel.append({"stateLabel": automatonManager.currentModel.inputs[k_inputs]});
        }

        for(var k_outputs = 0; k_outputs < automatonManager.currentModel.outputs.length; k_outputs++) {
            inputControlsSubPanel.addOutput(automatonManager.currentModel.outputs[k_outputs]);
        }
        
        for(var l_vars = 0; l_vars < automatonManager.currentModel.variables.length; l_vars++) {
            var variableDataCpp = automatonManager.currentModel.variables[l_vars];
            variableListModel.append({ "Name": variableDataCpp.name, "Value": variableDataCpp.value });
        }

        nameTextBox.text = automatonManager.currentModel.name;
        console.log("QML loadAutomaton: Automaton name set to: " + nameTextBox.text);
        automatonCanvas.requestPaint();
        console.log("QML loadAutomaton: Finished loading. Final root.currentStateName: '" + root.currentStateName + "'");
    }

    function updateArrowCurvature() {
        if (!arrowControlHandle.arrowRef) return

        var startState = findStateById(arrowControlHandle.arrowRef.startState)
        var endState = findStateById(arrowControlHandle.arrowRef.endState)

        if (startState && endState) {
            var startX = startState.x + startState.width/2
            var startY = startState.y + startState.height/2
            var endX = endState.x + endState.width/2
            var endY = endState.y + endState.height/2

            var dx = endX - startX
            var dy = endY - startY
            var length = Math.sqrt(dx * dx + dy * dy)

            var midX = (startX + endX) / 2 + automatonCanvas.x
            var midY = (startY + endY) / 2

            var perpX = -dy / length
            var perpY = dx / length

            var handleCenterX = arrowControlHandle.x + arrowControlHandle.width/2
            var handleCenterY = arrowControlHandle.y + arrowControlHandle.height/2
            var distX = handleCenterX - midX
            var distY = handleCenterY - midY

            var projection = (distX * perpX + distY * perpY)

            arrowControlHandle.arrowRef.curvature = projection / 100
        }
    }

    function onPageActive() {
        console.log("QML AutomatEditor: onPageActive. root.visible:", root.visible, 
                    "viewOnlyMode:", root.viewOnlyMode, 
                    "automatonManager.port:", (automatonManager ? automatonManager.port : "N/A"));

        if (!root.visible) {
            console.log("QML AutomatEditor: onPageActive - Page not visible, exiting.");
            return;
        }

        if (root.isListening) {
            if (!root.viewOnlyMode || (automatonManager && networkController.automatonCommunicationManager.server_port_for_send_compare() !== automatonManager.port) ) {
                console.log("QML onPageActive: Condition changed. Stopping previous listening.");
                if (networkController) networkController.stopListening();
                root.isListening = false;
            }
        }

        if (root.viewOnlyMode && automatonManager && automatonManager.port > 0) {
            console.log("QML onPageActive: viewOnlyMode is true. Attempting to connect to port: " + automatonManager.port);
            
            if (networkController.connectToAutomaton(automatonManager.port)) { 
                console.log("QML onPageActive: Successfully called connectToAutomaton for port " + automatonManager.port);
                networkController.startListening(); 
                root.isListening = true;

                var readyMessage = "\"cmd\":\"gui_ready\";";
                console.log("QML onPageActive: Sending GUI ready message: " + readyMessage);
                if (networkController.sendMessage(readyMessage)) {
                    console.log("QML onPageActive: GUI ready message sent successfully.");
                } else {
                    console.error("QML onPageActive: Failed to send GUI ready message.");
                }
            } else {
                console.error("QML onPageActive: connectToAutomaton FAILED for port " + automatonManager.port);
                root.viewOnlyMode = false; 
            }
        } else {
            console.log("QML onPageActive: Not in viewOnlyMode or port is invalid. Ensuring listening is stopped.");
            if (root.isListening) { 
                if (networkController) {
                    networkController.stopListening();
                }
                root.isListening = false;
            }
        }
    }

    function onPageInactive() {
        if (root.isListening) {
            automatonController.stopListening();
            root.isListening = false;
        }
    }
 
    Component.onDestruction: {
        console.log("QML AutomatEditor: Component.onDestruction for automaton " + 
                    (automatonManager ? automatonManager.path : "N/A") + 
                    " (port " + (automatonManager ? automatonManager.port : "N/A") + 
                    "). root.isListening: " + root.isListening); 

        if (networkController) {
            try {
                networkController.messageReceived.disconnect(handleNetworkMessage);
                console.log("QML AutomatEditor: Disconnected messageReceived from handleNetworkMessage");
            } catch (e) { console.warn("QML AutomatEditor: Error disconnecting messageReceived: " + e); }
            try {
                networkController.errorOccurred.disconnect(handleNetworkError);
                console.log("QML AutomatEditor: Disconnected errorOccurred from handleNetworkError");
            } catch (e) { console.warn("QML AutomatEditor: Error disconnecting errorOccurred: " + e); }
        }

        if (root.isListening) { 
            console.log("QML AutomatEditor: onDestruction - Instance was listening. Stopping listening via networkController.");
            if (networkController) {
                networkController.stopListening(); 
            }
            root.isListening = false;
        } else {
            console.log("QML AutomatEditor: onDestruction - Instance was NOT actively listening.");
        }
    }

    function syncModelWithUI() {
        console.log("SAVING")
        var statesData = [];
        var transitionsData = [];
        var inputsData = [];
        var outputsData = [];
        var variableData = [];
        for (var i = 0; i < states.length; i++) {
            var state = states[i];
            statesData.push({
                id: state.stateId,
                label: state.stateLabel,
                output: state.outputLabel,
                x: state.x,
                y: state.y
            });
        }

        for (var j = 0; j < arrows.length; j++) {
            var arrow = arrows[j];
            transitionsData.push({
                fromState: arrow.startState,
                toState: arrow.endState,
                input: arrow.label,
                curvature: arrow.curvature || 0
            });
        }

        for (var k = 0; k < inputListModel.count; k++) {
            console.log("INPUT SYNCING")
            inputsData.push(inputListModel.get(k).stateLabel);
        }

        for (var m = 0; m < outputListModel.count; m++) {
            console.log("OUTPUT SYNCING")
            outputsData.push(outputListModel.get(m).outputNameLabel);
        }

        for (var v = 0; v < variableListModel.count; v++) {
            console.log("VAR SYNCING")
            variableData.push(
                        {
                        "Name" : variableListModel.get(v).Name,
                        "Value" : variableListModel.get(v).Value
                        });
        }
        if(automatonManager.currentModel == null)
        {
            automatonManager.InitCurrentModelEmpty()
        }
        automatonManager.currentModel.setName(nameTextBox.text)
        console.log(currentStateName + "CURRENT STATE NAME")

        automatonManager.currentModel.updateFromQml(
            statesData, 
            transitionsData, 
            inputsData, 
            outputsData,         
            variableData, 
            currentStateName   
        );
    }

    function highlightStateByLabel(targetLabel) {
        var components = [];
        for (var i = 0; i < automatonCanvas.children.length; i++) {
            console.log(automatonCanvas.children[i].id + " NAME")
            if (automatonCanvas.children[i].objectName === "stateItemComponent") {
                components.push(children[i]);
            }
        }
        console.log("HIRHIRHIRHIR")
        for (var j = 0; j < components.length; j++) {
            var component = components[j];

            var rectangle = component.stateItem;

            console.log(rectangle.stateLabel )
            if (rectangle && rectangle.stateLabel === targetLabel) {
                rectangle.color = "orange";
                return true;
            }
        }
    }
}
