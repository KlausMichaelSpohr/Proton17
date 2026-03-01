#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"
#include "DetectorConstruction.hh"
#include "PhysicsList.hh"
#include "ActionInitialization.hh"

#include <iostream>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <climits>
#include <stdexcept>

// Utility: Check if a file exists and is not a directory
bool validateFile(const std::string& filename, const std::string& description) {
    if (filename.empty()) {
        std::cerr << "Error: " << description << " path is empty." << std::endl;
        return false;
    }
    if (filename.length() > PATH_MAX) {
        std::cerr << "Error: " << description << " path is too long (>" << PATH_MAX << " characters)." << std::endl;
        return false;
    }
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open " << description << " file: " << filename << std::endl;
        std::cerr << "Please check that the file exists and is readable." << std::endl;
        return false;
    }
    file.close();
    struct stat path_stat;
    if (stat(filename.c_str(), &path_stat) == 0 && S_ISDIR(path_stat.st_mode)) {
        std::cerr << "Error: " << filename << " is a directory, not a file." << std::endl;
        return false;
    }
    return true;
}

// Utility: Print usage instructions
void printUsage(const char* programName) {
    std::cerr << "Thomson Parabola Geant4 Simulation" << std::endl;
    std::cerr << "Usage: " << programName << " <matrix_file_path> [macro_file_path]" << std::endl;
    std::cerr << std::endl;
    std::cerr << "Arguments:" << std::endl;
    std::cerr << "  matrix_file_path  : Path to the matrix data file (required)" << std::endl;
    std::cerr << "  macro_file_path   : Path to Geant4 macro file (optional, enables batch mode)" << std::endl;
    std::cerr << std::endl;
    std::cerr << "Examples:" << std::endl;
    std::cerr << "  " << programName << " data/matrix.txt                    # Interactive mode with visualization" << std::endl;
    std::cerr << "  " << programName << " data/matrix.txt run.mac            # Batch mode execution" << std::endl;
    std::cerr << "  " << programName << " /path/to/matrix.txt vis.mac        # Batch mode with visualization commands" << std::endl;
    std::cerr << std::endl;
}

int main(int argc, char** argv) {
    // --- Argument validation ---
    if (argc < 2) {
        std::cerr << "Error: Matrix file path is required." << std::endl << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    std::string dataFile = argv[1];
    if (!validateFile(dataFile, "matrix data")) {
        return 1;
    }

    std::string macroFile;
    bool batchMode = (argc > 2);
    if (batchMode) {
        macroFile = argv[2];
        if (!validateFile(macroFile, "macro")) {
            return 1;
        }
    }

    std::cout << "Starting Thomson Parabola Simulation..." << std::endl;
    std::cout << "Matrix file: " << dataFile << std::endl;
    if (batchMode) {
        std::cout << "Mode: Batch (using macro: " << macroFile << ")" << std::endl;
    } else {
        std::cout << "Mode: Interactive" << std::endl;
    }

    // --- Geant4 initialization with exception safety ---
    G4RunManager* runManager = nullptr;
    G4VisManager* visManager = nullptr;
    G4UIExecutive* ui = nullptr;

    try {
        // Construct the default run manager
        runManager = new G4RunManager;

        // Set mandatory initialization classes
        runManager->SetUserInitialization(new DetectorConstruction());
        runManager->SetUserInitialization(new PhysicsList());
        runManager->SetUserInitialization(new ActionInitialization(dataFile)); // Pass the matrix file to ActionInitialization

        std::cout << "Initializing Geant4 run manager..." << std::endl;
        runManager->Initialize();

        // Visualization manager
        std::cout << "Initializing visualization manager..." << std::endl;
        visManager = new G4VisExecutive;
        visManager->Initialize();

        // Get the pointer to the UI manager
        G4UImanager* UImanager = G4UImanager::GetUIpointer();

        if (batchMode) {
            // Batch mode: execute macro file
            std::cout << "Executing macro file: " << macroFile << std::endl;
            G4String command = "/control/execute ";
            UImanager->ApplyCommand(command + macroFile);
        } else {
            // Interactive mode: create UI and execute init.mac if present
            ui = new G4UIExecutive(argc, argv);

            if (validateFile("init.mac", "initialization macro")) {
                std::cout << "Executing initialization macro: init.mac" << std::endl;
                UImanager->ApplyCommand("/control/execute init.mac");
            } else {
                std::cout << "Warning: init.mac not found. Starting with default settings." << std::endl;
            }

            std::cout << "Starting interactive session..." << std::endl;
            ui->SessionStart();
        }

    } catch (const std::exception& e) {
        std::cerr << "Error during execution: " << e.what() << std::endl;
        if (ui) delete ui;
        if (visManager) delete visManager;
        if (runManager) delete runManager;
        return 2;
    }

    // --- Cleanup ---
    std::cout << "Simulation completed. Cleaning up..." << std::endl;
    if (ui) delete ui;
    delete visManager;
    delete runManager;

    std::cout << "Thomson Parabola Simulation finished successfully." << std::endl;
    return 0;
}





