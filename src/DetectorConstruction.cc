#include "DetectorConstruction.hh"
#include "SplineMagneticField.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4SubtractionSolid.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4SystemOfUnits.hh"
#include "G4UniformMagField.hh"
#include "G4UniformElectricField.hh"
#include "G4FieldManager.hh"
#include "G4EqMagElectricField.hh"
#include "G4ClassicalRK4.hh"
#include "G4MagIntegratorDriver.hh"
#include "G4ChordFinder.hh"
#include "G4AutoDelete.hh"
#include "G4RotationMatrix.hh"
#include <cmath>
#include <iostream>

// --- Class member variables for field regions ---
DetectorConstruction::DetectorConstruction()
: G4VUserDetectorConstruction(),
  fLogicBField(nullptr),
  fLogicEField(nullptr),
  fDetectorPlaneZ(0.)
{}

// Klaus Spohr has edited it on the 1/3/2026

DetectorConstruction::~DetectorConstruction() {}

G4VPhysicalVolume* DetectorConstruction::Construct() {
    // 1. World volume
    G4double world_size = 5000*mm;
    G4Material* vacuum = G4NistManager::Instance()->FindOrBuildMaterial("G4_Galactic");
    G4Box* solidWorld = new G4Box("World", world_size/2, world_size/2, world_size/2);
    G4LogicalVolume* logicWorld = new G4LogicalVolume(solidWorld, vacuum, "World");
    G4VPhysicalVolume* physWorld = new G4PVPlacement(0, G4ThreeVector(), logicWorld, "World", 0, false, 0);

    // 2. Parent volume for the Thomson Parabola (centered at origin)
    G4double parent_halfX = 200*mm;
    G4double parent_halfY = 200*mm;
    G4double parent_halfZ = 800*mm;
    G4Box* solidParent = new G4Box("Parent", parent_halfX, parent_halfY, parent_halfZ);
    G4LogicalVolume* logicParent = new G4LogicalVolume(solidParent, vacuum, "Parent");

    // --- Positioning from World 0,0,0 ---
    G4double target_distance = 300*mm;
    G4double Phi = 0.0 * deg;
    G4RotationMatrix* rotMatrix = new G4RotationMatrix();
    rotMatrix->rotateY(Phi);

    // y-shift for bore alignment (if needed, e.g., -34.5*mm)
    G4double y_shift = -34.5*mm;
    new G4PVPlacement(rotMatrix, G4ThreeVector(0, y_shift, 0), logicParent, "ThomsonParabola", logicWorld, false, 0);

    // --- All positions below are relative to the parent volume center! ---

    // 3. Aluminium entrance plate with bore
    G4Material* aluminium = G4NistManager::Instance()->FindOrBuildMaterial("G4_Al");
    G4double plate_halfX = 60*mm, plate_halfY = 60*mm, plate_halfZ = 5*mm;
    G4double bore_radius = 0.1*mm;
    G4double bore_halfZ = plate_halfZ + 1*mm;
    G4Box* solidAlPlate = new G4Box("AlPlate", plate_halfX, plate_halfY, plate_halfZ);
    G4Tubs* solidBore = new G4Tubs("Bore", 0, bore_radius, bore_halfZ, 0, 2*M_PI);
    G4SubtractionSolid* solidAlPlateWithHole = new G4SubtractionSolid(
        "AlPlateWithHole", solidAlPlate, solidBore, 0, G4ThreeVector(0, plate_halfY - 25.5*mm, 0)
    );
    G4LogicalVolume* logicAlPlateWithHole = new G4LogicalVolume(solidAlPlateWithHole, aluminium, "AlPlateWithHole");
    new G4PVPlacement(0, G4ThreeVector(0, 0, target_distance), logicAlPlateWithHole, "AlPlate", logicParent, false, 0);

    // 4. Magnetic yokes (two, blue)
    G4Material* iron = G4NistManager::Instance()->FindOrBuildMaterial("G4_Fe");
    G4double yoke_zlen = 85*mm, yoke_xthick = 12*mm, yoke_ylen = 50*mm, yoke_gap = 5*mm;
    G4Box* solidYoke = new G4Box("Yoke", yoke_xthick/2, yoke_ylen/2, yoke_zlen/2);
    G4LogicalVolume* logicYoke = new G4LogicalVolume(solidYoke, iron, "Yoke");

    // Magnetic yoke position
    G4double aluminum_plate_highest_z = target_distance + plate_halfZ;
    G4double yoke_lowest_z = aluminum_plate_highest_z + 40*mm;
    G4double yoke_center_z = yoke_lowest_z + yoke_zlen / 2;

    new G4PVPlacement(0, G4ThreeVector(-8.5*mm, 20.0*mm, yoke_center_z), logicYoke, "Yoke1", logicParent, false, 0);
    new G4PVPlacement(0, G4ThreeVector( 8.5*mm, 20.0*mm, yoke_center_z), logicYoke, "Yoke2", logicParent, false, 1);

    // 5. Magnetic field region (between yokes)
    G4Box* solidBField = new G4Box("BFieldRegion", yoke_gap/2, yoke_ylen/2, yoke_zlen/2);
    fLogicBField = new G4LogicalVolume(solidBField, vacuum, "BFieldRegion");
    // Place the magnetic field region at the center between the yokes
    new G4PVPlacement(0, G4ThreeVector(0, 20.0*mm, yoke_center_z), fLogicBField, "BFieldRegion", logicParent, false, 0);

    // 6. Electrodes (red, PCB, 3 mm thick, 13 mm gap)
    G4Material* pcb = G4NistManager::Instance()->FindOrBuildMaterial("G4_POLYETHYLENE");
    G4double electrode_thickness = 3*mm, electrode_gap = 13*mm, electrode_ylen = 100*mm, electrode_zlen = 120*mm;
    G4Box* solidElectrode = new G4Box("Electrode", electrode_thickness/2, electrode_ylen/2, electrode_zlen/2);
    G4LogicalVolume* logicElectrodeUp = new G4LogicalVolume(solidElectrode, pcb, "ElectrodeUp");
    G4LogicalVolume* logicElectrodeDown = new G4LogicalVolume(solidElectrode, pcb, "ElectrodeDown");

    G4double yoke_highest_z = yoke_lowest_z + yoke_zlen;
    G4double electrode_lowest_z = yoke_highest_z + 15*mm;
    G4double electrode_center_z = electrode_lowest_z + electrode_zlen / 2;

    // --- UPDATED ELECTRODE POSITIONS ---
    new G4PVPlacement(0, G4ThreeVector(10.0*mm, -5.0*mm, electrode_center_z), logicElectrodeUp, "ElectrodeUp", logicParent, false, 0);
    new G4PVPlacement(0, G4ThreeVector(-3.0*mm, -5.0*mm, electrode_center_z), logicElectrodeDown, "ElectrodeDown", logicParent, false, 1);

    // 7. Electric field region (logical volume)
    G4Box* solidEField = new G4Box("EFieldRegion", electrode_gap/2, electrode_ylen/2, electrode_zlen/2);
    fLogicEField = new G4LogicalVolume(solidEField, vacuum, "EFieldRegion");
    // --- UPDATED FIELD REGION POSITION ---
    new G4PVPlacement(0, G4ThreeVector( 3.5*mm, -5.0*mm, electrode_center_z), fLogicEField, "EFieldRegion", logicParent, false, 0);

    // 8. IP screen (yellow, 120x120x1mm)
    G4Material* ipmat = G4NistManager::Instance()->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");
    G4Box* solidIP = new G4Box("IP", 100*mm, 100*mm, 0.5*mm);
    G4LogicalVolume* logicIP = new G4LogicalVolume(solidIP, ipmat, "IP");

    G4double electrode_highest_z = electrode_lowest_z + electrode_zlen;
    G4double ip_lowest_z = electrode_highest_z + 188*mm;
    G4double ip_center_z = ip_lowest_z + 0.5*mm;

    new G4PVPlacement(0, G4ThreeVector(0, 0, ip_center_z), logicIP, "IP", logicParent, false, 0);

    // --- Store the world Z-position of the IP detector for SteppingAction ---
    fDetectorPlaneZ = ip_center_z;

    // 9. Visualization attributes
    auto* yokeVisAttr = new G4VisAttributes(G4Colour(0.0, 0.0, 1.0));
    yokeVisAttr->SetForceSolid(true);
    logicYoke->SetVisAttributes(yokeVisAttr);

    auto* electrodeVisAttr = new G4VisAttributes(G4Colour(1.0, 0.0, 0.0));
    electrodeVisAttr->SetForceSolid(true);
    logicElectrodeUp->SetVisAttributes(electrodeVisAttr);
    logicElectrodeDown->SetVisAttributes(electrodeVisAttr);

    auto* ipVisAttr = new G4VisAttributes(G4Colour(1.0, 1.0, 0.0));
    ipVisAttr->SetForceSolid(true);
    logicIP->SetVisAttributes(ipVisAttr);

    auto* plateVisAttr = new G4VisAttributes(G4Colour(0.0, 1.0, 0.0, 0.4));
    plateVisAttr->SetForceSolid(true);
    logicAlPlateWithHole->SetVisAttributes(plateVisAttr);

    return physWorld;
}

// --- Getter for the IP detector Z-position (for SteppingAction, etc.) ---
G4double DetectorConstruction::GetDetectorPlaneZ() const {
    return fDetectorPlaneZ;
}

void DetectorConstruction::ConstructSDandField() {
    // --- Magnetic Field Setup ---
    if (fLogicBField) {
        // --- COMMENTED OUT: Original spline-based magnetic field implementation ---
        // std::vector<double> z_mm = {0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 75, 80, 85}; // mm
        // std::vector<double> Bx_tesla = {-0.040, -0.0153, -0.0692, -0.2325, -0.3903, -0.4384, -0.4442, -0.4422, -0.4392, -0.4420, -0.4430, -0.4210, -0.3615, -0.2057, -0.0730, -0.0154, -0.040, -0.001}; // Tesla
        // std::vector<double> Bx_tesla = {-0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286, -0.286}; // Tesla
        // auto* magField = new SplineMagneticField(z_mm, Bx_tesla);
        // G4AutoDelete::Register(magField);
        // auto* fieldMgr = new G4FieldManager(magField);
        // G4AutoDelete::Register(fieldMgr);
        // fLogicBField->SetFieldManager(fieldMgr, true);
        // --- NEW: Uniform magnetic field implementation ---
        // Create uniform magnetic field of -0.286 Tesla in x-direction
        G4ThreeVector bFieldVec(-0.286 * tesla, 0., 0.); // Uniform field in -x direction
        auto* magField = new G4UniformMagField(bFieldVec);
        G4AutoDelete::Register(magField);

        auto* fieldMgr = new G4FieldManager(magField);
        G4AutoDelete::Register(fieldMgr);

        fLogicBField->SetFieldManager(fieldMgr, true);
 
    }

    // --- Electric Field Setup ---
    if (fLogicEField) {
        G4ThreeVector eFieldVec(923077.0 * volt / meter, 0., 0.); // Electric field along +x-axis
        auto* elecField = new G4UniformElectricField(eFieldVec);
        G4AutoDelete::Register(elecField);

        auto* equation = new G4EqMagElectricField(elecField);
        G4AutoDelete::Register(equation);

        auto* stepper = new G4ClassicalRK4(equation, 8);
        G4AutoDelete::Register(stepper);

        G4double minStep = 0.05*mm;
        auto* driver = new G4MagInt_Driver(minStep, stepper, stepper->GetNumberOfVariables());
        G4AutoDelete::Register(driver);

        auto* chordFinder = new G4ChordFinder(driver); 
        G4AutoDelete::Register(chordFinder);

        auto* fieldMgr = new G4FieldManager(elecField, chordFinder);
        G4AutoDelete::Register(fieldMgr);

        fLogicEField->SetFieldManager(fieldMgr, true);
    }
}




