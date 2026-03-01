#ifndef EventAction_h
#define EventAction_h 1

#include "G4UserEventAction.hh"
#include "G4ThreeVector.hh"
#include <vector>

class EventAction : public G4UserEventAction
{
public:
    EventAction();
    ~EventAction();

    void BeginOfEventAction(const G4Event*) override;
    void EndOfEventAction(const G4Event*) override;

    // Called by SteppingAction
    void AddHit(const G4ThreeVector& position, G4double energy, G4double time);

private:
    std::vector<G4ThreeVector> fHitPositions;
    std::vector<G4double> fHitEnergies;
    std::vector<G4double> fHitTimes;
};

#endif
