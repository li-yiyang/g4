# Magnetic Field Transportation — Looper Killing & Fine Control

Source: <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Appendix/magneticTransportation.html>

---

## Overview

Low-energy charged particles in strong magnetic fields + low-density volumes (vacuum, air) can "loop" — spiraling in tight circles, consuming thousands of integration steps with negligible progress. Since Geant4 7.0, `G4Transportation` has mechanisms to kill such tracks and deposit energy locally.

Three thresholds control this behavior:

| Parameter | Default (high) | Default (low) | Meaning |
|-----------|:---:|:---:|---------|
| **Warning Energy** | 100 MeV | 1 keV | Tracks below this are killed silently. Above → `G4Exception` warning. |
| **Important Energy** | 250 MeV | 1 MeV | Tracks above this survive multiple steps before killing. |
| **Number of Trials** | 10 | 10 | How many extra tracking steps an "important" track gets before being killed. |

---

## Preset Thresholds (Geant4 10.5+)

Simplest approach — use `G4PhysicsListHelper` *before* physics list instantiation:

```cpp
#include "G4PhysicsListHelper.hh"

int main(int, char**)
{
    auto pl_helper = G4PhysicsListHelper::GetPhysicsListHelper();

    // Low thresholds — suitable for low-energy / medical physics
    pl_helper->UseLowLooperThresholds();
    // Warning 1 keV, Important 1 MeV, trials 10

    // Or high thresholds — suitable for energy-frontier HEP
    // pl_helper->UseHighLooperThresholds();
    // Warning 100 MeV, Important 250 MeV, trials 10

    auto phys_list = new FTFP_BERT();
    // ...
}
```

**Caveats:**
- Must be called *before* `G4PhysicsListHelper::AddTransportation()` runs (i.e. before physics list construction / `G4RunManager::Initialize()`).
- Only works with modular physics lists or `G4ModularPhysicsList`.

---

## G4TransportationParameters (Geant4 11.1+)

Set arbitrary values via a singleton — picked up by all `G4Transportation` constructor calls:

```cpp
#include <G4TransportationParameters.hh>

auto* params = G4TransportationParameters::Instance();
params->SetWarningEnergy(100. * keV);
params->SetImportantEnergy(5. * MeV);
params->SetNumberOfTrials(20);
```

**Caveats:**
- Values overwrite *all* instances (shared and per-particle).
- Must set **all** parameters if the instance exists.
- Must be set before the transportation process is created.

---

## Full Control — Per-Particle Configuration

Use `BeginOfRunAction` to configure individual particle types' transportation:

### Find the transportation object

```cpp
G4Transportation* FindTransportation(const G4ParticleDefinition* particle_def)
{
    auto* pm = particle_def->GetProcessManager();

    auto* proc = pm->GetProcess("G4Transportation");
    auto* transport = dynamic_cast<G4Transportation*>(proc);

    if (!transport) {
        // May be G4CoupledTransportation (parallel worlds)
        proc = pm->GetProcess("G4CoupledTransportation");
        transport = dynamic_cast<G4Transportation*>(proc);
    }
    return transport;
}
```

Since Geant4 11.1, `G4CoupledTransportation` and `G4TransportationWithMsc` inherit from `G4Transportation`, so the same `dynamic_cast` works for all.

### Configure thresholds

```cpp
void ConfigureLooperParameters(const G4ParticleDefinition* particle_def,
                                G4double warning_e,
                                G4double important_e,
                                G4int trials)
{
    auto* transport = FindTransportation(particle_def);
    if (transport) {
        transport->SetThresholdWarningEnergy(warning_e);
        transport->SetThresholdImportantEnergy(important_e);
        transport->SetThresholdTrials(trials);
    }
}

// In BeginOfRunAction:
ConfigureLooperParameters(G4Electron::Definition(), 1.0 * keV, 1.0 * MeV, 10);
ConfigureLooperParameters(G4Positron::Definition(), 1.0 * keV, 0.1 * MeV, 5);
```

### Using a helper object (RunAction pattern)

Hold desired values in `RunAction`, forward to `Transportation` in `BeginOfRunAction`:

```cpp
class MyRunAction : public G4UserRunAction {
public:
    void SetWarningEnergy(G4double e)   { f_warning_e = e; }
    void SetImportantEnergy(G4double e) { f_important_e = e; }
    void SetNumberOfTrials(G4int n)     { f_trials = n; }

    void BeginOfRunAction(const G4Run*) override {
        ChangeLooperParameters(G4Electron::Definition());
    }

private:
    G4double f_warning_e = 10.0 * keV;
    G4double f_important_e = 1.0 * MeV;
    G4int f_trials = 10;

    void ChangeLooperParameters(const G4ParticleDefinition* def) {
        auto* t = FindTransportation(def);
        if (t) {
            t->SetThresholdWarningEnergy(f_warning_e);
            t->SetThresholdImportantEnergy(f_important_e);
            t->SetThresholdTrials(f_trials);
        }
    }
};
```

---

## Replacing Transportation for a Single Particle Type

For independent per-particle parameters, register a separate `G4Transportation` instance:

```cpp
void ReplaceElectronTransportation(G4double warning_e,
                                    G4double important_e,
                                    G4int trials)
{
    auto* pm = G4Electron::Definition()->GetProcessManager();

    pm->RemoveProcess(0);  // Remove current Transport (always first)

    auto* transport = new G4Transportation(/*verbose=*/0);
    transport->SetThresholdWarningEnergy(warning_e);
    transport->SetThresholdImportantEnergy(important_e);
    transport->SetThresholdTrials(trials);

    pm->AddProcess(transport, -1, 0, 0);  // Add back as first process
}
```

**Recommendation:** Use lower thresholds for positrons (they annihilate into 511 keV gammas).

---

## Avoiding Loopers — Reducing Incidence

### Limit maximum physics step size

```cpp
G4PropagatorInField::SetMaximumStepSize(1.0 * m);
```

### Adjust max integration substeps

```cpp
auto* transport_mgr = G4TransportationManager::GetTransportationManager();
auto* prop_fld = transport_mgr->GetPropagatorInField();

G4cout << "Max substeps: " << prop_fld->GetMaxLoopCount() << G4endl; // default 1000
prop_fld->SetMaxLoopCount(2500);
```

### Use helical steppers for magnetic fields

For volumes with air/vacuum + strong B field, helical steppers handle multi-turn helix tracks efficiently:

| Stepper | Description |
|---------|-------------|
| `G4HelixImplicitEuler` | Baseline helical (order 1) |
| `G4HelixExplicitEuler` | Explicit helical (order 1) |
| `G4HelixSimpleRunge` | Helical Runge (order 2) |
| `G4HelixHeum` | Heun-helix (order 3), used in `G4BFieldIntegrationDriver` |

### G4BFieldIntegrationDriver (Geant4 10.6+, default)

Automatically switches between:
- **Short steps** → `G4DormandPrince745` (interpolation driver)
- **Long steps** (> 2π curvature) → `G4HelixHeum` (helical driver)

This is the **default driver** for magnetic fields since 10.6, created by `G4FieldManager::CreateChordFinder()`. No extra configuration needed.

### Delta chord relaxation (Geant4 10.6+)

For tracks below "Important Energy":

1. After 100 integration substeps → *delta chord* relaxed by factor 2
2. Every subsequent 100 steps → relaxed by another factor 2
3. Original value restored at end of the Geant4 step

This allows tight-spiral tracks to make progress without being killed prematurely.

---

## Summary: When to Use What

| Scenario | Method |
|----------|--------|
| Quick setup, modular physics list | `UseLowLooperThresholds()` / `UseHighLooperThresholds()` |
| Custom thresholds, one value for all particles | `G4TransportationParameters` singleton |
| Different thresholds per particle type | `BeginOfRunAction` + per-particle `SetThreshold*` |
| Completely separate thresholds per particle | `ReplaceParticleTransportation` |
| Reduce looper incidence | Limit step size, increase loop count, helical steppers |
