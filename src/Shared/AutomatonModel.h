/**
 * @file AutomatonModel.h
 * @brief Defines a simple data structure `AutomatonModel` for representing basic
 *        automaton information and a facade `AutomatonListFacade` for managing
 *        a list of these automaton models, typically representing running instances.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#ifndef AUTOMATONMODELH_H
#define AUTOMATONMODELH_H

#include <string>
#include <vector>

/**
 * @class AutomatonModel
 * @brief A simple data structure to hold basic information about an automaton instance.
 *
 * This class is used primarily to represent key details of an automaton,
 * such as its name, the network port it's associated with, and its full file path.
 * It's designed for easy storage and retrieval of this information, often in lists
 * of running or available automatons.
 */
class AutomatonModel
{
public:
    std::string name;         ///< The name of the automaton.
    int port;                 ///< The network port number associated with this automaton instance.
    std::string completePath; ///< The full file system path to the automaton's definition file.
};

/**
 * @class AutomatonListFacade
 * @brief Provides a facade for managing a collection of `AutomatonModel` instances.
 *
 * This class offers high-level operations to retrieve a list of all currently
 * considered "running" automatons, save information about a new automaton instance,
 * and remove an automaton instance from the managed list (typically identified by its port).
 * The actual persistence mechanism (e.g., file, database) is abstracted by this facade.
 */
class AutomatonListFacade
{
public:
    /**
     * @brief Retrieves a list of all automaton instances currently considered to be running.
     *
     * The source of this information (e.g., a configuration file, a runtime registry)
     * is an implementation detail of this facade.
     *
     * @return A `std::vector` containing `AutomatonModel` objects, where each object
     *         represents a running automaton instance.
     */
    std::vector<AutomatonModel> GetAllRunnignAutomatons();

    /**
     * @brief Saves information about a given automaton model, typically representing a newly
     *        started or registered instance.
     *
     * This method would persist the details from the `model` (name, port, path)
     * to the underlying storage mechanism.
     *
     * @param model The `AutomatonModel` object containing the details of the automaton
     *              instance to be saved.
     * @return The port number associated with the saved automaton. This might be the
     *         same port from the input `model` or a port assigned during the save process.
     *         Returns a sentinel value (e.g., -1) if saving fails.
     */
    int SaveAutomaton(AutomatonModel model);

    /**
     * @brief Removes information about an automaton instance, identified by its port number,
     *        from the managed list.
     *
     * This operation would delete the record of the automaton associated with `portToRemove`
     * from the underlying storage.
     *
     * @param portToRemove The network port number of the automaton instance to be removed.
     * @return True if the automaton instance was successfully found and removed,
     *         false otherwise (e.g., if no automaton with the given port was found).
     */
    bool RemoveAutomaton(int portToRemove);
};

#endif // AUTOMATONMODELH_H