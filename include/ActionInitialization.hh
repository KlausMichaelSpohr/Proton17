#ifndef ACTIONINITIALIZATION_HH
#define ACTIONINITIALIZATION_HH

#include "G4VUserActionInitialization.hh"
#include <string> // Required for std::string

class ActionInitialization : public G4VUserActionInitialization
{
public:
    // Constructor accepting a std::string (e.g., data file name)
    ActionInitialization(const std::string& dataFile);

    // Destructor
    virtual ~ActionInitialization();

    // Build actions for the master thread
    virtual void BuildForMaster() const override;

    // Build actions for worker threads
    virtual void Build() const override;

private:
    std::string fDataFile; // Store the data file name
    std::string fMatrixFile; // Input matrix file name
};

#endif

