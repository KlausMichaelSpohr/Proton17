#ifndef PrimaryGeneratorAction_h
#define PrimaryGeneratorAction_h 1

#include "G4VUserPrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include <string>
#include <vector>

class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
  public:
    PrimaryGeneratorAction(const std::string& matrixFile);    
    virtual ~PrimaryGeneratorAction();
    virtual void GeneratePrimaries(G4Event*);

  private:
    G4ParticleGun* fParticleGun;
    // Matrix mode members
    std::vector<double> fEnergyBins;
    std::vector<double> fThetaBins;
    std::vector<unsigned long> fFlattenedProbabilities;
    std::vector<double> fCumulativeDistribution;
    size_t fNEnergyBins;
    size_t fNThetaBins;
    bool fMatrixLoaded;

    // Energy sequence mode members
    int fEnergySequenceIndex;
    double fEnergySequenceMin;
    double fEnergySequenceMax;
    double fEnergySequenceBinWidth;

    // Matrix mode helpers
    bool LoadEnergyThetaMatrix(const std::string& filename);
    void BuildCumulativeDistribution();
    size_t SampleIndex() const;
    void IndexToEnergyTheta(size_t idx, double& energy, double& theta) const;
    double SamplePhi() const;

    // Energy sequence helper
    double GetNextEnergyInSequence();
};

#endif
