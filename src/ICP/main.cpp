/**
 * @file main.cpp
 * @brief Main entry point for the Moore Automaton Qt/QML application.
 *
 * This file sets up the Qt application, registers C++ types for QML usage,
 * initializes core application components (models, managers, controllers),
 * exposes them to the QML context, and loads the main QML user interface.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#include <QApplication>
#include <QtQml/QQmlApplicationEngine>
#include <QQmlContext>          // For QQmlContext
#include "AutomatModel.h"       // For MooreAutomatonModel, StateModel, TransitionModel
#include <QtQml>                // For qmlRegisterType
#include "ExistingAutomatonsList.h" // For AutomatonListModel
#include "AutomatonManager.h"   // For AutomatonManager
#include "NetworkController.h"  // For NetworkController

/**
 * @brief The main function of the application.
 *
 * Initializes the QApplication and QQmlApplicationEngine. It registers custom C++ types
 * (`MooreAutomatonModel`, `StateModel`, `TransitionModel`) with the QML type system,
 * allowing them to be instantiated and used directly in QML files under the
 * "MooreAutomaton" module.
 *
 * It creates instances of `AutomatonListModel`, `MooreAutomatonModel`, `AutomatonManager`,
 * and `NetworkController`. These objects manage the application's data and logic.
 * The `AutomatonManager` is configured with a `NetworkController`.
 *
 * These core C++ objects are then exposed as context properties to the QML engine,
 * making them accessible globally within the QML scope (e.g., `cppAutomaton`,
 * `automatonManager`, `existingAutomatonListModel`, `networkController`).
 *
 * Finally, it loads the main QML file (`qrc:/Main.qml`) and starts the Qt event loop.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of command-line argument strings.
 * @return The exit code of the application. Returns -1 if the main QML object fails to create.
 */
int main(int argc, char *argv[])
{
    // Initialize the Qt application
    QApplication app(argc, argv);

    // Register C++ types for use in QML.
    // This allows QML to create and interact with these C++ classes.
    // Usage in QML: import MooreAutomaton 1.0; MooreAutomatonModel { ... }
    qmlRegisterType<MooreAutomatonModel>("MooreAutomaton", 1, 0, "MooreAutomatonModel");
    qmlRegisterType<StateModel>("MooreAutomaton", 1, 0, "StateModel");
    qmlRegisterType<TransitionModel>("MooreAutomaton", 1, 0, "TransitionModel");
    // Note: AutomatonListModel is typically exposed as a context property, not registered as a creatable QML type,
    // unless QML needs to instantiate it directly.

    // Create an instance of AutomatonListModel to manage a list of existing automatons.
    // It's parented to the application to manage its lifetime.
    AutomatonListModel* existingAutomatonListModel = new AutomatonListModel(&app);

    // Create the QML application engine.
    QQmlApplicationEngine engine;

    // Create a sample (empty) core MooreAutomaton object.
    MooreAutomaton sampleAutomaton;

    // Create a MooreAutomatonModel (QML model wrapper) and load data from the sample automaton.
    // This model will be exposed to QML.
    MooreAutomatonModel* model = new MooreAutomatonModel(); // Ownership managed by context or explicit deletion if needed.
    model->loadFromCppAutomaton(sampleAutomaton);

    // Create the AutomatonManager, which handles high-level operations on automatons.
    AutomatonManager* automatonManager = new AutomatonManager(); // Ownership managed by context or explicit deletion.

    // Create the NetworkController, responsible for network communications.
    // Parented to the application for lifetime management.
    NetworkController* networkController = new NetworkController(&app);

    // Configure the AutomatonManager with the NetworkController and a default path.
    automatonManager->setNetworkController(networkController);
    automatonManager->setPath("N/A"); // Set a default/placeholder path.

    // Expose C++ objects to the QML context, making them globally accessible in QML.
    engine.rootContext()->setContextProperty("cppAutomaton", model);
    engine.rootContext()->setContextProperty("automatonManager", automatonManager);
    engine.rootContext()->setContextProperty("existingAutomatonListModel", existingAutomatonListModel);
    engine.rootContext()->setContextProperty("networkController", networkController);

    // Define the URL for the main QML file (expected to be in the Qt Resource System).
    const QUrl url(QStringLiteral("qrc:/Main.qml"));

    // Connect a lambda function to the engine's objectCreated signal.
    // This is a standard boilerplate to check if the root QML object was loaded successfully.
    // If not (e.g., QML errors), the application exits.
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated,
        &app, [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl) // If root object creation failed for the main QML file
                QCoreApplication::exit(-1); // Exit the application with an error code.
        },
        Qt::QueuedConnection
        );

    // Load the main QML file.
    engine.load(url);

    // Start the Qt application event loop.
    // The application will run until app.exec() returns (e.g., when QCoreApplication::quit() is called or the main window is closed).
    return app.exec();
}