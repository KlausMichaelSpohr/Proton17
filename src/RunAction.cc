#include "RunAction.hh"
#include "G4Run.hh"
#include "G4SystemOfUnits.hh"
#include "G4AnalysisManager.hh"
#include <cmath>
#include <iostream>

// Constructor
RunAction::RunAction(G4double detectorPlaneZ)
    : G4UserRunAction(),
      fOutputFileName("proton.root"), // Hardcoded output file name
      fDetectorPlaneZ(detectorPlaneZ) // Store the Z-position
{
    std::cout << "[RunAction] Initialized with detector plane Z = "
              << fDetectorPlaneZ / mm << " mm" << std::endl;

    // Initialize the analysis manager
    auto* analysisManager = G4AnalysisManager::Instance();
    analysisManager->SetVerboseLevel(1); // Enable verbose output for debugging
    analysisManager->SetNtupleMerging(true); // Enable ntuple merging (if supported)

    // Create ntuple for proton hits
    analysisManager->CreateNtuple("ProtonPositions", "Proton positions at detection plane");
    analysisManager->CreateNtupleDColumn("PosX");
    analysisManager->CreateNtupleDColumn("PosY");
    analysisManager->CreateNtupleDColumn("PosZ");
    analysisManager->CreateNtupleDColumn("Energy");
    analysisManager->CreateNtupleDColumn("Time");
    analysisManager->FinishNtuple();

    // Create 2D count map (expanded to ±100 mm for typical IP detector)
    analysisManager->CreateH2("CountMap", "Proton Count Map on IP;x [mm];y [mm];Counts",
                              400, -100.0, 100.0, 400, -100.0, 100.0);

    // Create 1D energy spectrum (0-50 MeV, 1000 bins)
    analysisManager->CreateH1("EnergySpectrum", "Proton Energy Spectrum;Kinetic Energy [MeV];Counts",
                              1000, 0.0, 50.0);

    // Create reference spectrum
    const G4int nBins = 200;
    const G4double eMin = 0.0;
    const G4double eMax = 20.0;
    analysisManager->CreateH1("ReferenceSpectrum", "Reference TNSA-like spectrum", nBins, eMin, eMax);

    // Fill reference spectrum with exponential distribution
    const G4double E0 = 2.0;
    for (int i = 0; i < nBins; ++i) {
        G4double e = eMin + (eMax - eMin) * (i + 0.5) / nBins;
        G4double value = std::exp(-e / E0);
        analysisManager->FillH1(2, e, value); // 2 is the index of ReferenceSpectrum
    }
}

// Destructor
RunAction::~RunAction()
{
    // No manual deletion needed for G4AnalysisManager
}

// Begin of Run Action
void RunAction::BeginOfRunAction(const G4Run* run)
{
    G4cout << "=== Starting Run: " << run->GetRunID() << " ===" << G4endl;

    // Open the output file using the hardcoded file name
    auto* analysisManager = G4AnalysisManager::Instance();
    G4cout << "Opening ROOT file: " << fOutputFileName << G4endl;

    // Check if the file opens successfully
    if (!analysisManager->OpenFile(fOutputFileName)) {
        G4cerr << "Error: Failed to open ROOT file: " << fOutputFileName << G4endl;
        G4Exception("RunAction::BeginOfRunAction", "RunAction002", FatalException, "Failed to open ROOT file.");
    }
}

// End of Run Action
void RunAction::EndOfRunAction(const G4Run* run)
{
    G4cout << "=== Ending Run: " << run->GetRunID() << " ===" << G4endl;

    // Write and close the output file
    auto* analysisManager = G4AnalysisManager::Instance();
    G4cout << "Writing data to ROOT file: " << fOutputFileName << G4endl;

    analysisManager->Write();
    analysisManager->CloseFile();

    G4cout << "ROOT file closed successfully." << G4endl;
}


