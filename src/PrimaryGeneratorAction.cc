#include "PrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4SystemOfUnits.hh"
#include "Randomize.hh"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <random>

// ======= HARD-CODED MODE SWITCHES =======
constexpr bool USE_MATRIX_GENERATION = false;      // Set to true for matrix mode
constexpr bool USE_ENERGY_SEQUENCE   = true;       // Set to true for energy sequence mode

// ======= THREAD-LOCAL RNG FOR BOTH MODES =======
namespace {
    thread_local std::mt19937 rng(std::random_device{}());
    thread_local std::gamma_distribution<> gamma_dist(2.0, 5.21);

    // Sample from TNSA: E in [1, 40] MeV, PDF ∝ E^1 * exp(-E/5.21)
    double SampleTNSA() {
        double E;
        do {
            E = gamma_dist(rng);
        } while (E < 1.0 || E > 40.0);
        return E;
    }
    // Uniform random in [a, b]
    double Uniform(double a, double b) {
        std::uniform_real_distribution<> dist(a, b);
        return dist(rng);
    }
}

// ======= CONSTRUCTOR =======
PrimaryGeneratorAction::PrimaryGeneratorAction(const std::string& matrixFile)
    : fParticleGun(nullptr), fNEnergyBins(0), fNThetaBins(0), fMatrixLoaded(false),
      fEnergySequenceIndex(0), fEnergySequenceMin(10.0), fEnergySequenceMax(12.0), fEnergySequenceBinWidth(1.0)
{
    fParticleGun = new G4ParticleGun(1);

    G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
    G4ParticleDefinition* particle = particleTable->FindParticle("proton");
    fParticleGun->SetParticleDefinition(particle);

    if (USE_MATRIX_GENERATION) {
        // Load the matrix and build the CDF using the provided file path
        fMatrixLoaded = LoadEnergyThetaMatrix(matrixFile);
        if (!fMatrixLoaded) {
            std::ostringstream errorMsg;
            errorMsg << "Failed to load matrix file: " << matrixFile;
            G4Exception("PrimaryGeneratorAction", "MatrixLoadError", FatalException, errorMsg.str().c_str());
        }
    } else if (USE_ENERGY_SEQUENCE) {
        // Energy sequence mode: set default direction and position
        fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));
        fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., 0.));
        fEnergySequenceIndex = 0; // Start at first bin
    } else {
        // Simple mode: set default direction and position
        fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));
        fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., 0.));
    }
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
    delete fParticleGun;
}

// ======= ENERGY SEQUENCE MODE: HELPER =======
double PrimaryGeneratorAction::GetNextEnergyInSequence()
{
    // Number of bins
    int nBins = static_cast<int>((fEnergySequenceMax - fEnergySequenceMin) / fEnergySequenceBinWidth) + 1;
    // Calculate energy for current index
    double energy = fEnergySequenceMin + fEnergySequenceIndex * fEnergySequenceBinWidth;
    // Increment and wrap index
    fEnergySequenceIndex = (fEnergySequenceIndex + 1) % nBins;
    return energy;
}

// ======= MATRIX MODE: FILE LOADING AND SAMPLING =======
bool PrimaryGeneratorAction::LoadEnergyThetaMatrix(const std::string& filename)
{
    std::ifstream infile(filename, std::ios::binary);
    if (!infile) {
        G4cerr << "Error: Cannot open file " << filename << G4endl;
        return false;
    }

    infile.seekg(0, std::ios::end);
    std::streamsize filesize = infile.tellg();
    infile.seekg(0, std::ios::beg);

    const size_t nRows = 200;
    const size_t nCols = 180;
    const size_t nElements = nRows * nCols;
    const size_t expectedSize = nElements * sizeof(unsigned long);

    if (static_cast<size_t>(filesize) != expectedSize) {
        G4cerr << "Error: File size mismatch for matrix file " << filename
               << ". Expected " << expectedSize << " bytes, found " << filesize << " bytes." << G4endl;
        return false;
    }

    std::vector<unsigned long> matrix(nElements);
    infile.read(reinterpret_cast<char*>(matrix.data()), expectedSize);
    if (!infile) {
        G4cerr << "Error: Failed to read matrix data from file " << filename << G4endl;
        return false;
    }
    infile.close();

    fNEnergyBins = nRows;
    fNThetaBins = nCols;
    fFlattenedProbabilities = matrix;

    fEnergyBins.resize(fNEnergyBins);
    fThetaBins.resize(fNThetaBins);

    for (size_t i = 0; i < fNEnergyBins; ++i) {
        fEnergyBins[i] = (i + 1) / 2.0;
    }
    for (size_t j = 0; j < fNThetaBins; ++j) {
        fThetaBins[j] = j;
    }

    BuildCumulativeDistribution();
    return true;
}

void PrimaryGeneratorAction::BuildCumulativeDistribution()
{
    fCumulativeDistribution.resize(fFlattenedProbabilities.size());
    double total = 0.0;
    for (size_t i = 0; i < fFlattenedProbabilities.size(); ++i) {
        total += static_cast<double>(fFlattenedProbabilities[i]);
        fCumulativeDistribution[i] = total;
    }
    if (total == 0.0) {
        G4Exception("PrimaryGeneratorAction", "ZeroTotalProbability", FatalException,
                    "Total probability in matrix is zero.");
    }
    for (auto& v : fCumulativeDistribution) v /= total;
}

size_t PrimaryGeneratorAction::SampleIndex() const
{
    double u = Uniform(0.0, 1.0);
    auto it = std::lower_bound(fCumulativeDistribution.begin(), fCumulativeDistribution.end(), u);
    size_t idx = std::distance(fCumulativeDistribution.begin(), it);
    if (idx >= fCumulativeDistribution.size()) idx = fCumulativeDistribution.size() - 1;
    return idx;
}

void PrimaryGeneratorAction::IndexToEnergyTheta(size_t idx, double& energy, double& theta) const
{
    size_t eIdx = idx / fNThetaBins;
    size_t tIdx = idx % fNThetaBins;
    energy = fEnergyBins[eIdx];
    theta = fThetaBins[tIdx];
}

double PrimaryGeneratorAction::SamplePhi() const
{
    return Uniform(0.0, 2.0 * M_PI); // radians, 0 to 2π
}

// ======= MAIN EVENT GENERATION =======
void PrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent)
{
    if (USE_MATRIX_GENERATION) {
        // --- Matrix-based correlated (energy, theta) sampling ---
        size_t idx = SampleIndex();
        double energy_MeV, theta_deg;
        IndexToEnergyTheta(idx, energy_MeV, theta_deg);

        double phi_rad = SamplePhi();
        double theta_rad = theta_deg * M_PI / 180.0;
        double x = std::sin(theta_rad) * std::cos(phi_rad);
        double y = std::sin(theta_rad) * std::sin(phi_rad);
        double z = std::cos(theta_rad);

        fParticleGun->SetParticleEnergy(energy_MeV * MeV);
        fParticleGun->SetParticleMomentumDirection(G4ThreeVector(x, y, z));
        fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., 0.));
    } else if (USE_ENERGY_SEQUENCE) {
        // --- Energy sequence mode: fixed direction, sequential energy ---
        double energy_MeV = GetNextEnergyInSequence();
        fParticleGun->SetParticleEnergy(energy_MeV * MeV);
        fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));
        fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., 0.));
        // Optional: Debug output
        G4cout << "Generated particle (Energy Sequence): "
               << "Energy = " << energy_MeV << " MeV, "
               << "Direction = (0,0,1)" << G4endl;
    } else {
        // --- Simple TNSA mode: energy from gamma, direction fixed (z) ---
        double energy_MeV = SampleTNSA();
        double x = Uniform(-50.0 * micrometer, 50.0 * micrometer);
        double y = Uniform(-50.0 * micrometer, 50.0 * micrometer);
        fParticleGun->SetParticlePosition(G4ThreeVector(x, y, 0.));
        fParticleGun->SetParticleEnergy(energy_MeV * MeV);

        double theta_max = std::atan(100.0 * micrometer / (30.0 * cm)); // radians
        double theta = Uniform(0.0, theta_max);
        double phi = Uniform(-theta_max, theta_max);

        double mom_x = std::sin(theta) * std::cos(phi);
        double mom_y = std::sin(theta) * std::sin(phi);
        double mom_z = std::cos(theta);

        fParticleGun->SetParticleMomentumDirection(G4ThreeVector(mom_x, mom_y, mom_z));

        G4cout << "Generated particle: "
               << "Energy = " << energy_MeV << " MeV, "
               << "Theta = " << theta * 180.0 / M_PI << " deg, "
               << "Phi = " << phi * 180.0 / M_PI << " deg" << G4endl;
    }

    fParticleGun->GeneratePrimaryVertex(anEvent);
}
