#include "PhysicsList.hh"
#include "G4EmStandardPhysics_option4.hh" // Use option4 for higher accuracy
#include "G4EmExtraPhysics.hh"
#include "G4DecayPhysics.hh"
#include "G4HadronElasticPhysics.hh"
#include "G4HadronPhysicsQGSP_BERT_HP.hh"
#include "G4IonPhysics.hh"
#include "G4StoppingPhysics.hh"
#include "G4StepLimiterPhysics.hh"
#include "G4SystemOfUnits.hh" // Needed for units like um

PhysicsList::PhysicsList() : G4VModularPhysicsList() {
    // Register high-accuracy electromagnetic physics
    RegisterPhysics(new G4EmStandardPhysics_option4());

    // Register extra electromagnetic physics (e.g., synchrotron radiation)
    RegisterPhysics(new G4EmExtraPhysics());

    // Register decay physics
    RegisterPhysics(new G4DecayPhysics());

    // Register hadronic physics
    RegisterPhysics(new G4HadronElasticPhysics());
    RegisterPhysics(new G4HadronPhysicsQGSP_BERT_HP());

    // Register ion physics
    RegisterPhysics(new G4IonPhysics());

    // Register stopping physics
    RegisterPhysics(new G4StoppingPhysics());

    // Register step limiter physics
    RegisterPhysics(new G4StepLimiterPhysics());
}

PhysicsList::~PhysicsList() {}

void PhysicsList::SetCuts() {
    // Set finer range cuts for better low-energy accuracy
    SetCutValue(0.1*um, "proton");
    SetCutValue(0.1*um, "e-");
    SetCutValue(0.1*um, "e+");
}
