#ifndef RUNACTION_HH
#define RUNACTION_HH

#include "G4UserRunAction.hh"
#include <string>

class G4Run;

class RunAction : public G4UserRunAction
{
public:
    // Constructor with Z-position
    RunAction(G4double detectorPlaneZ);
    virtual ~RunAction();

    // Overridden methods for run actions
    virtual void BeginOfRunAction(const G4Run* run) override;
    virtual void EndOfRunAction(const G4Run* run) override;

private:
    std::string fOutputFileName; // Output file name
    G4double fDetectorPlaneZ;    // Z-position of the detector plane
};

#endif

