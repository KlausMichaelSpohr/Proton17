#include "SteppingAction.hh"
#include "EventAction.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "G4AnalysisManager.hh"

SteppingAction::SteppingAction(EventAction* eventAction, G4double detectorPlaneZ)
 : G4UserSteppingAction(),
   fEventAction(eventAction),
   fDetectorPlaneZ(detectorPlaneZ)
{
    std::cout << "Detector in z lies at " << fDetectorPlaneZ << " mm" << std::endl; // Print the detector Z position
}

SteppingAction::~SteppingAction() {}

void SteppingAction::UserSteppingAction(const G4Step* step)
{
    // Only interested in primary protons
    const G4Track* track = step->GetTrack();
    if (track->GetDefinition() != G4ParticleTable::GetParticleTable()->FindParticle("proton"))
        return;

    G4ThreeVector prePos = step->GetPreStepPoint()->GetPosition();
    G4ThreeVector postPos = step->GetPostStepPoint()->GetPosition();
    G4double preTime = step->GetPreStepPoint()->GetGlobalTime();
    G4double postTime = step->GetPostStepPoint()->GetGlobalTime();

     //fDetectorPlaneZ=780.00;

    //G4cout << "DETECTOR Z Positin at mm" << fDetectorPlaneZ;

    // Check if the proton crosses the detector plane in this step
    if (prePos.z() < fDetectorPlaneZ && postPos.z() >= fDetectorPlaneZ) 
    {
        G4double dz = postPos.z() - prePos.z();
        if (dz == 0) return; // Avoid division by zero

        G4double fraction = (fDetectorPlaneZ - prePos.z()) / dz;
        G4double x_at_plane = prePos.x() + fraction * (postPos.x() - prePos.x());
        G4double y_at_plane = prePos.y() + fraction * (postPos.y() - prePos.y());
        G4double time_at_plane = preTime + fraction * (postTime - preTime);

        G4double preEnergy = step->GetPreStepPoint()->GetKineticEnergy();
        G4double postEnergy = step->GetPostStepPoint()->GetKineticEnergy();
        G4double energy_at_plane = preEnergy + fraction * (postEnergy - preEnergy);

        G4double x_mm = x_at_plane / mm;
        G4double y_mm = y_at_plane / mm;
        G4double z_mm = fDetectorPlaneZ / mm; // Z position is constant at the detector plane
        G4double energy_MeV = energy_at_plane / MeV;

        // Print the hit position and energy
        G4cout << "Hit detected at: "
               << "X = " << x_mm << " mm, "
               << "Y = " << y_mm << " mm, "
               << "Z = " << z_mm << " mm, "
               << "Energy = " << energy_MeV << " MeV, "
               << "Time = " << time_at_plane / ns << " ns" << G4endl;

        // Fill G4AnalysisManager histograms
        auto* analysisManager = G4AnalysisManager::Instance();
        analysisManager->FillH2(0, x_mm, y_mm);         // CountMap
        analysisManager->FillH1(1, energy_MeV);         // EnergySpectrum

        // Pass hit to EventAction for ntuple recording
        if (fEventAction) {
            G4ThreeVector hitPos(x_at_plane, y_at_plane, fDetectorPlaneZ);
            fEventAction->AddHit(hitPos, energy_at_plane, time_at_plane);
        } else {
            G4cerr << "Warning: fEventAction is null!" << G4endl;
        }
    }
}

