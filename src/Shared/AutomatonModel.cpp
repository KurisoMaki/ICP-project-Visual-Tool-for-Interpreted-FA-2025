/**
 * @file AutomatonModel.cpp
 * @brief Implements the AutomatonListFacade class for managing a list of automata.
 * @authors Bedřich Petrášek (xpetra31), Sofiia Kucherenko (xkucer0v)
 */

#include "AutomatonModel.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>
#include "random"
namespace fs = std::filesystem;

std::string getStorageFilePath() {
// Store in the user's home directory
#ifdef _WIN32
    std::string homePath = std::getenv("USERPROFILE");
#else
    std::string homePath = std::getenv("HOME");
#endif

    return homePath + "/.automaton_list.txt";
}

std::vector<AutomatonModel> AutomatonListFacade::GetAllRunnignAutomatons() {
    std::vector<AutomatonModel> automatons = std::vector<AutomatonModel>();
    std::string filePath = getStorageFilePath();

    if (!fs::exists(filePath)) {
        return automatons;
    }

    std::ifstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Failed to open automaton list file for reading" << std::endl;
        return automatons;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Find first delimiter
        size_t firstDelim = line.find("\":\"");
        if (firstDelim == std::string::npos) continue;

        // Find second delimiter (after the port)
        size_t secondDelim = line.find("\":\"", firstDelim + 3);
        if (secondDelim == std::string::npos) continue;

        AutomatonModel model;

        // Extract name (without leading quote)
        model.name = line.substr(1, firstDelim - 1);

        // Extract port
        std::string portStr = line.substr(firstDelim + 3, secondDelim - (firstDelim + 3));

        // Extract path (without trailing quote)
        std::string completePath = line.substr(secondDelim + 3);
        if (!completePath.empty() && completePath.back() == '"') {
            completePath.pop_back();
        }

        try {
            model.port = std::stoi(portStr);
            model.completePath = completePath;  // Assuming you've added this field to AutomatonModel
            automatons.push_back(model);
        } catch (const std::exception& e) {
            std::cerr << "Failed to parse port number: " << portStr << std::endl;
        }
    }

    file.close();
    return automatons;
}
int getRandomPort() {
    std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));

    std::uniform_int_distribution<int> distribution(50000, 60000);

    return distribution(rng);
}

int AutomatonListFacade::SaveAutomaton(AutomatonModel model) { // model contains the new automaton's details
    std::string filePath = getStorageFilePath();
    std::vector<AutomatonModel> existingAutomatons = GetAllRunnignAutomatons();

    // Check for name collision FIRST
    for (const auto& existingAutomaton : existingAutomatons) {
        if (existingAutomaton.name == model.name) {

            std::cerr << "Error: Automaton with name '" << model.name << "' already exists in the list." << std::endl;

            if (existingAutomaton.completePath != model.completePath) {
                 std::cerr << "Error: Name '" << model.name << "' is already used by a different automaton file (" 
                           << existingAutomaton.completePath << ")." << std::endl;
                return -2; 
            } else {

            }
        }
    }

    // Port generation and collision check
    bool portCollision;
    int trials = 0;
    const int MAX_PORT_TRIALS = 20; // Prevent infinite loop
    do {
        model.port = getRandomPort();
        portCollision = false;
        for (const auto& existingAutomaton : existingAutomatons) {
            if (existingAutomaton.port == model.port) {
                portCollision = true;
                trials++;
                break;
            }
        }
        if (trials >= MAX_PORT_TRIALS) {
            std::cerr << "Error: Could not find an available port after " << MAX_PORT_TRIALS << " trials." << std::endl;
            return -3; // Indicate port allocation error
        }
    } while (portCollision);


    // Update existing or add new
    bool foundAndUpdated = false;
    for (auto& existingAutomaton : existingAutomatons) {
        // If we are re-running an automaton defined by the same file path
        if (existingAutomaton.name == model.name && existingAutomaton.completePath == model.completePath) {
            std::cout << "Updating port for existing automaton: " << model.name << " to new port " << model.port << std::endl;
            existingAutomaton.port = model.port; // Update port for re-run
            foundAndUpdated = true;
            break;
        }
    }

    if (!foundAndUpdated) {
        // If it wasn't a re-run of an identical file, add it as a new entry.
        // (The earlier name collision check for *different* files would have returned -2).
        existingAutomatons.push_back(model);
    }

    std::ofstream file(filePath);
    if (!file.is_open()) {
        std::cerr << "Failed to open automaton list file for writing" << std::endl;
        return -1; // File I/O error
    }

    for (const auto& automaton : existingAutomatons) {
        file << "\"" << automaton.name << "\":\"" << automaton.port << "\":\""  << automaton.completePath << "\"" << std::endl;
    }
    std::cout << "SAVING AUTOMATONS TO " << filePath << std::endl;
    file.close();
    return model.port;
}

bool AutomatonListFacade::RemoveAutomaton(int portToRemove) {
    std::string filePath = getStorageFilePath();
    std::vector<AutomatonModel> existingAutomatons = GetAllRunnignAutomatons();
    std::vector<AutomatonModel> updatedAutomatons;
    bool removed = false;

    for (const auto& automaton : existingAutomatons) {
        if (automaton.port != portToRemove) {
            updatedAutomatons.push_back(automaton);
        } else {
            removed = true;
        }
    }

    if (removed) {
        std::ofstream file(filePath, std::ios::trunc); // Přepsat soubor
        if (!file.is_open()) {
            std::cerr << "Failed to open automaton list file for writing (remove)" << std::endl;
            return false;
        }
        for (const auto& automaton : updatedAutomatons) {
            file << "\"" << automaton.name << "\":\"" << automaton.port << "\":\""  << automaton.completePath << "\"" << std::endl;
        }
        file.close();
        std::cout << "Removed automaton on port " << portToRemove << " from " << filePath << std::endl;
    }
    return removed;
}
