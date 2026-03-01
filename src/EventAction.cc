#include "EventAction.hh"
#include "G4Event.hh"
#include "G4AnalysisManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4ios.hh"

EventAction::EventAction() : G4UserEventAction() {}

EventAction::~EventAction() {}

void EventAction::BeginOfEventAction(const G4Event*)
{
    fHitPositions.clear();
    fHitEnergies.clear();
    fHitTimes.clear();
}

void EventAction::AddHit(const G4ThreeVector& position, G4double energy, G4double time)
{
    fHitPositions.push_back(position);
    fHitEnergies.push_back(energy);
    fHitTimes.push_back(time);
}

void EventAction::EndOfEventAction(const G4Event*)
{
    auto* analysisManager = G4AnalysisManager::Instance();
    for (size_t i = 0; i < fHitPositions.size(); ++i) {
        analysisManager->FillNtupleDColumn(0, fHitPositions[i].x() / mm);
        analysisManager->FillNtupleDColumn(1, fHitPositions[i].y() / mm);
        analysisManager->FillNtupleDColumn(2, fHitPositions[i].z() / mm);
        analysisManager->FillNtupleDColumn(3, fHitEnergies[i] / MeV);
        analysisManager->FillNtupleDColumn(4, fHitTimes[i] / ns);
        analysisManager->AddNtupleRow();
    }
}

