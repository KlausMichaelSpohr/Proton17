#ifndef DETECTORCONSTRUCTION_HH
#define DETECTORCONSTRUCTION_HH

#include "G4VUserDetectorConstruction.hh"
#include "G4LogicalVolume.hh"
#include "G4VPhysicalVolume.hh" // Required for G4VPhysicalVolume
#include "G4Types.hh"           // Required for G4double

class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
    // Constructor
    DetectorConstruction();

    // Destructor
    ~DetectorConstruction() override;

    // Define the geometry
    G4VPhysicalVolume* Construct() override;

    // Define sensitive detectors and fields
    void ConstructSDandField() override;

    // Getter method to retrieve detector plane Z position (IP detector)
    G4double GetDetectorPlaneZ() const;

private:
    // Logical volume for the magnetic field region
    G4LogicalVolume* fLogicBField;

    // Logical volume for the electric field region
    G4LogicalVolume* fLogicEField;

    // Z-position of the IP detector plane in world coordinates
    G4double fDetectorPlaneZ;
};

#endif

