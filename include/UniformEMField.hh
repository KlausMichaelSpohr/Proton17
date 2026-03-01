#ifndef UniformEMField_h
#define UniformEMField_h 1

#include "G4ElectroMagneticField.hh"
#include "G4ThreeVector.hh"

class UniformEMField : public G4ElectroMagneticField {
public:
    UniformEMField(const G4ThreeVector& eField, const G4ThreeVector& bField)
        : fEField(eField), fBField(bField) {}

    void GetFieldValue(const G4double[4], G4double* field) const override {
        // E-field (V/m)
        field[0] = fEField.x();
        field[1] = fEField.y();
        field[2] = fEField.z();
        // B-field (tesla)
        field[3] = fBField.x();
        field[4] = fBField.y();
        field[5] = fBField.z();
    }

    // Required by G4ElectroMagneticField (pure virtual)
    G4bool DoesFieldChangeEnergy() const override { return false; }

private:
    G4ThreeVector fEField;
    G4ThreeVector fBField;
};

#endif
