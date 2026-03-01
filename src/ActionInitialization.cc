#include "ActionInitialization.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"
#include "EventAction.hh"
#include "SteppingAction.hh"
#include "DetectorConstruction.hh"
#include "G4RunManager.hh"

ActionInitialization::ActionInitialization(const std::string& matrixFile)
    : G4VUserActionInitialization(),
      fMatrixFile(matrixFile) // Store the matrix file path
{}

ActionInitialization::~ActionInitialization() {}

void ActionInitialization::BuildForMaster() const
{
    // Retrieve DetectorConstruction pointer
    const DetectorConstruction* detConstruction =
        static_cast<const DetectorConstruction*>(G4RunManager::GetRunManager()->GetUserDetectorConstruction());
    G4double detectorPlaneZ = detConstruction->GetDetectorPlaneZ();

    // Set up RunAction for the master thread with detectorPlaneZ
    SetUserAction(new RunAction(detectorPlaneZ));
}

void ActionInitialization::Build() const
{
    // Ensure geometry is initialized before retrieving fDetectorPlaneZ
    G4RunManager::GetRunManager()->GeometryHasBeenModified();
    G4RunManager::GetRunManager()->InitializeGeometry();

    // Retrieve DetectorConstruction pointer
    const DetectorConstruction* detConstruction =
        static_cast<const DetectorConstruction*>(G4RunManager::GetRunManager()->GetUserDetectorConstruction());
    G4double detectorPlaneZ = detConstruction->GetDetectorPlaneZ();

    // Debugging: Print the detectorPlaneZ value
    G4cout << "In ActionInitialization: Retrieved detectorPlaneZ = " << detectorPlaneZ << " mm" << G4endl;

    // Pass the matrix file to PrimaryGeneratorAction
    SetUserAction(new PrimaryGeneratorAction(fMatrixFile));

    // Create RunAction with detectorPlaneZ
    SetUserAction(new RunAction(detectorPlaneZ));

    // Set the event action
    auto* eventAction = new EventAction();
    SetUserAction(eventAction);

    // Pass the event action and detector plane Z to SteppingAction
    SetUserAction(new SteppingAction(eventAction, detectorPlaneZ));
    G4cout << "Passing detector plane Z position to SteppingAction: " << detectorPlaneZ << " mm" << G4endl;
}

