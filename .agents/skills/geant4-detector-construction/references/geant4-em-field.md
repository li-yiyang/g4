# Geant4 Electromagnetic Field — API Reference

See also: <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/electroMagneticField.html>

---

## Overview

Supports magnetic, electric, combined electromagnetic, and gravity fields —
uniform or non-uniform. Tracks are propagated via Runge-Kutta integration,
with linear chord segments approximating the curved path.

---

## G4FieldBuilder (Recommended, Geant4 11.3+)

### Global Uniform Magnetic Field

```cpp
#include <G4FieldBuilder.hh>
#include <G4UniformMagField.hh>

auto* mag_field = new G4UniformMagField(G4ThreeVector(0., 0., 3.0 * tesla));

auto* field_builder = G4FieldBuilder::Instance();
field_builder->SetGlobalField(mag_field);
field_builder->ConstructFieldSetup();
```

### Global Uniform Electric Field

```cpp
#include <G4UniformElectricField.hh>

auto* el_field = new G4UniformElectricField(
    G4ThreeVector(0., 100. * kilovolt / cm, 0.));

auto* field_builder = G4FieldBuilder::Instance();
field_builder->SetGlobalField(el_field);
field_builder->SetFieldType(kElectroMagnetic);
field_builder->ConstructFieldSetup();
```

### Local Field on a Logical Volume

```cpp
auto* local_field = new G4UniformMagField(G4ThreeVector(0., 1.5 * tesla, 0.));

auto* field_builder = G4FieldBuilder::Instance();
field_builder->CreateFieldParameters("MyVolumeName");
field_builder->SetLocalField(local_field, logic_volume);
field_builder->ConstructFieldSetup();
```

### UI Commands

```
/field/verboseLevel level
/field/printParameters
/field/update
/field/setDeltaChord value unit
/field/setDeltaOneStep value unit
/field/setDeltaIntersection value unit
/field/setMinimumEpsilonStep val
/field/setMaximumEpsilonStep val
/field/setMinimumStep value unit
/field/stepperType type
/field/equationType type
```

---

## Legacy API (Geant4 11.2 and earlier)

### Global Uniform Magnetic Field

```cpp
#include <G4FieldManager.hh>
#include <G4TransportationManager.hh>
#include <G4UniformMagField.hh>

auto* mag_field = new G4UniformMagField(G4ThreeVector(0., 0., 3.0 * tesla));

auto* field_mgr = G4TransportationManager::GetTransportationManager()
                   ->GetFieldManager();
field_mgr->SetDetectorField(mag_field);
field_mgr->CreateChordFinder(mag_field);
```

### Global Electric/Electromagnetic Field

```cpp
#include <G4EqMagElectricField.hh>
#include <G4UniformElectricField.hh>
#include <G4DormandPrince745.hh>
#include <G4IntegrationDriver.hh>
#include <G4ChordFinder.hh>

auto* em_field = new G4UniformElectricField(
    G4ThreeVector(0., 100. * kilovolt / cm, 0.));

auto* equation  = new G4EqMagElectricField(em_field);
auto* stepper   = new G4DormandPrince745(equation, 8);
auto* driver    = new G4IntegrationDriver<G4DormandPrince745>(
    0.01 * mm, stepper, 8);

auto* field_mgr = G4TransportationManager::GetTransportationManager()
                   ->GetFieldManager();
field_mgr->SetDetectorField(em_field);
field_mgr->SetChordFinder(new G4ChordFinder(driver));
```

### Local Field (on Logical Volume)

```cpp
auto* local_field_mgr = new G4FieldManager(local_mag_field);
local_field_mgr->CreateChordFinder(local_mag_field);
logic_volume->SetFieldManager(local_field_mgr, true);
```

---

## Accuracy Parameters

```cpp
field_mgr->SetDeltaOneStep(0.25 * mm);        // integration step accuracy
field_mgr->SetDeltaIntersection(0.001 * mm);  // boundary crossing accuracy
field_mgr->SetDeltaChord(0.25 * mm);           // chord approximation accuracy
field_mgr->SetMinimumEpsilonStep(1.0e-5);      // min relative error
field_mgr->SetMaximumEpsilonStep(1.0e-4);      // max relative error
```

| Parameter | Default | Description |
|-----------|---------|-------------|
| `DeltaOneStep` | 0.25 mm | Position error per integration step |
| `DeltaIntersection` | 0.001 mm | Boundary intersection precision |
| `DeltaChord` | 0.25 mm | Max sagitta for chord approx |
| `MinimumEpsilonStep` | 1e-5 | Min relative error (large steps) |
| `MaximumEpsilonStep` | 1e-4 | Max relative error (small steps) |

`DeltaIntersection` should be ≤ `DeltaOneStep`; they should not differ by
more than an order of magnitude.

---

## Custom Field Classes

### Custom Magnetic Field

```cpp
class MyMagField : public G4MagneticField {
public:
    void GetFieldValue(const G4double point[4],
                       G4double* field) const override {
        field[0] = 0.0;                            // Bx
        field[1] = 0.0;                            // By
        field[2] = point[0] * tesla / meter;       // Bz gradient
        field[3] = 0.0; field[4] = 0.0; field[5] = 0.0;
    }
};
```

### Custom Combined EM Field

```cpp
class MyEMField : public G4ElectroMagneticField {
public:
    void GetFieldValue(const G4double point[4],
                       G4double* field) const override {
        field[0] = 0.0;         // Bx
        field[1] = 0.0;         // By
        field[2] = 1.5 * tesla; // Bz
        field[3] = 0.0;         // Ex
        field[4] = 100. * kilovolt / cm; // Ey
        field[5] = 0.0;         // Ez
    }
};
```

---

## Built-In Field Classes

| Class | Description |
|-------|-------------|
| `G4UniformMagField` | Uniform magnetic field |
| `G4UniformElectricField` | Uniform electric field |
| `G4UniformGravityField` | Uniform gravity (requires enabling in transport) |
| `G4QuadrupoleMagField` | Magnetic quadrupole (gradient) |

---

## Steppers

| Stepper | Order | Notes |
|---------|:-----:|-------|
| `G4DormandPrince745` | 4/5 | **Default**. 7 stages. Smooth fields, accuracy 1e-4 to 1e-7. |
| `G4CashKarpRKF45` | 4/5 | 6 stages. Alternative embedded. |
| `G4BogackiShampine45` | 4/5 | 8 stages. Very efficient. |
| `G4TsitourasRK45` | 4/5 | 8 stages. Very efficient. |
| `G4ClassicalRK4` | 4 | Old default. Robust, bisection for error. |
| `G4BogackiShampine23` | 2/3 | Rough fields or low accuracy (~1e-3). |
| `G4SimpleHeum` | 3 | Robust for rough fields. |
| `G4SimpleRunge` | 2 | Very rough fields. |
| `G4ImplicitEuler` | 1/2 | First attempt order. |
| `G4NystromRK4` | 4 | **Pure magnetic only**. 2 field evals/step. |
| `G4HelixImplicitEuler` | 1 | Helix-based, magnetic only. |
| `G4HelixExplicitEuler` | 1 | Helix-based, magnetic only. |
| `G4HelixSimpleRunge` | 2 | Helix-based, magnetic only. |
| `G4HelixHeum` | 3 | Long steps in `G4BFieldIntegrationDriver`. |
| `G4HelixMixedStepper` | 2/3 | Switches helix↔RK. |

---

## Drivers

| Driver | Description |
|--------|-------------|
| `G4IntegrationDriver<Stepper>` | Basic driver with error control |
| `G4InterpolationDriver<Stepper>` | With interpolation (needs FSAL stepper e.g. `G4DormandPrince745`) |
| `G4FSALIntegrationDriver<Stepper>` | For FSAL-type steppers |
| `G4BFieldIntegrationDriver` | Pure magnetic; combines interpolation (short) + helix (long) |

---

## Templated Optimization (Geant4 10.7+)

Eliminates virtual calls:

```cpp
#include <G4TMagFieldEquation.hh>
#include <G4TDormandPrince45.hh>
#include <G4UniformMagField.hh>

using Field_t    = G4UniformMagField;
using Equation_t = G4TMagFieldEquation<Field_t>;

auto* mag_field  = new Field_t(G4ThreeVector(0., 0., 3.0 * tesla));
auto* equation   = new Equation_t(mag_field);

using Stepper_t  = G4TDormandPrince45<Equation_t>;
auto* stepper    = new Stepper_t(equation);

using Driver_t   = G4InterpolationDriver<Stepper_t>;
auto* driver     = new Driver_t(0.01 * mm, stepper,
                                stepper->GetNumberOfVariables());

auto* field_mgr  = G4TransportationManager::GetTransportationManager()
                    ->GetFieldManager();
field_mgr->SetDetectorField(mag_field);
field_mgr->SetChordFinder(new G4ChordFinder(driver));
```

---

## Track-Specific Accuracy

```cpp
class MyFieldManager : public G4FieldManager {
public:
    void ConfigureForTrack(const G4Track* track) override {
        if (track->GetKineticEnergy() < 2.5 * MeV) {
            SetMinimumEpsilonStep(1.0e-5);
            SetMaximumEpsilonStep(1.0e-4);
        } else {
            SetMinimumEpsilonStep(2.5e-6);
            SetMaximumEpsilonStep(1.0e-5);
        }
    }
};
```
