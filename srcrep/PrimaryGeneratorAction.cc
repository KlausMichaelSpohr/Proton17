#include "PrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4Proton.hh"
#include "G4SystemOfUnits.hh"
#include "G4RandomTools.hh" // For G4UniformRand()
#include <cmath>

PrimaryGeneratorAction::PrimaryGeneratorAction()
 : G4VUserPrimaryGeneratorAction(),
   fParticleGun(nullptr)
{
    G4int n_particle = 1;
    fParticleGun = new G4ParticleGun(n_particle);

    // Set particle type to proton
    G4ParticleDefinition* particle = G4ParticleTable::GetParticleTable()->FindParticle("proton");
    fParticleGun->SetParticleDefinition(particle);

    // Set fixed kinetic energy to 40 MeV
    fParticleGun->SetParticleEnergy(4*MeV);

    // Set initial position (example: origin)
    fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., 0.));

    // Initial direction will be set in GeneratePrimaries
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
    delete fParticleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent)
{
    // Randomly choose theta between -15 and +15 degrees
    G4double theta_min = -15.0 * CLHEP::deg;
    G4double theta_max =  15.0 * CLHEP::deg;
    G4double theta = theta_min + (theta_max - theta_min) * G4UniformRand();

    // Randomly choose phi between 0 and 2*pi
    G4double phi = 2.0 * CLHEP::pi * G4UniformRand();

    // Convert spherical to Cartesian coordinates
    G4double x = std::sin(theta) * std::cos(phi);
    G4double y = std::sin(theta) * std::sin(phi);
    G4double z = std::cos(theta);

    fParticleGun->SetParticleMomentumDirection(G4ThreeVector(x, y, z));

    // Generate the primary vertex
    fParticleGun->GeneratePrimaryVertex(anEvent);
}



