# Geant4 Analysis Manager API Quick Reference

Based on Geant4 11.4 Book for Application Developers, Analysis chapter.

---

## G4AnalysisManager Basics

```cpp
#include "G4AnalysisManager.hh"

// Get singleton instance (auto type = G4GenericAnalysisManager since 11.0)
auto* am = G4AnalysisManager::Instance();
```

## Output Types

| Manager Type | Include | Output Formats |
|-------------|---------|---------------|
| Generic (default) | `G4AnalysisManager.hh` | Mixed: ROOT, CSV, HDF5, XML |
| ROOT-only | `G4RootAnalysisManager.hh` | `.root` |
| CSV-only | `G4CsvAnalysisManager.hh` | `.csv` |
| HDF5-only | `G4Hdf5AnalysisManager.hh` | `.hdf5` |
| XML-only | `G4XmlAnalysisManager.hh` | `.xml` |

```cpp
// Set default output type (Generic manager only)
am->SetDefaultFileType("root");  // "csv", "hdf5", "xml"
```

## File Operations

```cpp
am->SetFileName("output");       // Without extension if DefaultFileType set
am->OpenFile("output.root");     // Returns G4bool
am->Write();                     // Save all data to file
am->CloseFile();                 // Close + reset data by default
am->CloseFile(false);            // Close without resetting (for viz)
am->Reset();                     // Reset all histogram/ntuple data
am->Clear();                     // Delete all analysis objects
```

UI commands (since 11.1):
```
/analysis/openFile [fileName]
/analysis/write
/analysis/closeFile [isReset]
/analysis/reset
/analysis/setDefaultFileType fileType
```

## Histograms (H1)

```cpp
// Create
G4int id = am->CreateH1("name", "title", nbins, xmin, xmax, "MeV");
G4int id = am->CreateH1("name", "title", edges_vector);

// Fill
am->FillH1(id, value);
am->FillH1(id, value, weight);

// Access g4tools histogram object
tools::histo::h1d* h = am->GetH1(id);
double mean = h->mean();
double rms  = h->rms();
int entries = h->entries();

// Modify
am->SetH1(id, nbins, xmin, xmax);
am->SetH1Title(id, "New title");
am->SetH1XAxisTitle(id, "Energy (MeV)");
am->SetH1YAxisTitle(id, "Counts");

// Scale
am->ScaleH1(id, factor);

// Activation (for selective histogram saving)
am->SetActivation(true);
am->SetH1Activation(id, true);

// Delete (since 11.2)
am->DeleteH1(id);
```

UI commands:
```
/analysis/h1/create name title nbins min max unit
/analysis/h1/set id nbins min max [unit]
/analysis/h1/setActivation id true|false
/analysis/h1/list [onlyIfActive]
```

## Ntuples

```cpp
// Create
G4int ntid = am->CreateNtuple("ntuple_name", "Ntuple title");
am->CreateNtupleIColumn("event_id");    // G4int column
am->CreateNtupleFColumn("energy_MeV");  // G4float column
am->CreateNtupleDColumn("time_ns");     // G4double column
am->CreateNtupleSColumn("particle");    // G4String column
am->FinishNtuple();

// Vector columns (direct reference — no FillNtuple needed)
std::vector<G4double> waveform(256);
am->CreateNtupleDColumn("waveform", waveform);

// Fill
am->FillNtupleIColumn(0, event_id);
am->FillNtupleDColumn(1, energy / MeV);
am->AddNtupleRow();

// Fill with ntuple ID (multi-ntuple)
am->FillNtupleDColumn(ntid, colid, value);
am->AddNtupleRow(ntid);

// Merging in MT mode
am->SetNtupleMerging(true);
```

UI commands:
```
/analysis/ntuple/create name title
/analysis/ntuple/createIColumn name
/analysis/ntuple/createDColumn name
/analysis/ntuple/finish
```

## Profiles (P1, P2)

```cpp
G4int pid = am->CreateP1("name", "title", nbins, xmin, xmax, ymin, ymax);
am->FillP1(pid, xvalue, yvalue);
am->FillP1(pid, xvalue, yvalue, weight);
```

## Multi-Threading

```cpp
// General: G4AnalysisManager is thread-local singleton
// Histograms: auto-merged on Write() (mutex-protected)
// Ntuples: merging via SetNtupleMerging(true) (ROOT only)

#ifdef G4MULTITHREADED
    am->SetNtupleMerging(true);
#endif
```

## Plotting (Batch)

```cpp
am->SetH1Plotting(id, true);  // Enable Postscript output for histogram
```

UI commands:
```
/analysis/plot/setStyle ROOT_default
/analysis/plot/setLayout 2 3
/analysis/plot/setDimensions 800 600
```

## Accumulables (Thread-Safe Statistics)

```cpp
// In RunAction header:
G4Accumulable<G4double> fSumEdep;
G4Accumulable<G4double> fSumEdep2;
G4Accumulable<G4int>    fEventCount;

// In RunAction constructor:
G4AccumulableManager::Instance()->RegisterAccumulable(fSumEdep);
G4AccumulableManager::Instance()->RegisterAccumulable(fSumEdep2);
G4AccumulableManager::Instance()->RegisterAccumulable(fEventCount);

// In EventAction::EndOfEventAction:
fRunAction->fSumEdep += fEdepTotal;
fRunAction->fSumEdep2 += fEdepTotal * fEdepTotal;
fRunAction->fEventCount += 1;

// In RunAction::EndOfRunAction:
G4AccumulableManager::Instance()->Merge();
G4int n = fEventCount.GetValue();
G4double mean = fSumEdep.GetValue() / n / MeV;
G4double rms = sqrt((fSumEdep2.GetValue() - fSumEdep.GetValue()*fSumEdep.GetValue()/n) / (n-1)) / MeV;
```

## Configuring via Macro File

```cpp
// In main() or RunAction, enable macro commands:
// All analysis commands are available via /analysis/ prefix
// No special messenger setup needed — G4AnalysisManager auto-registers
```

## Typical Workflow (from AnaEx01, B4)

```
RunAction constructor:  Create H1s + ntuples
 RunAction::BeginOfRun: OpenFile()
 [Event loop]:
   SteppingAction::UserSteppingAction: accumulate edep per volume
   EventAction::EndOfEventAction: FillH1 + FillNtuple + AddNtupleRow
 RunAction::EndOfRun: Write() + CloseFile()
```

## Output File Structure (ROOT)

```
output.root
├── histo/           (if SetHistoDirectoryName("histo"))
│   ├── EAbs         (H1: id=0, named)
│   ├── EGap         (H1: id=1, named)
│   └── ...
└── ntuple/          (if SetNtupleDirectoryName("ntuple"))
    ├── Ntuple1      (TTuple/TNtuple/TTree, id=0)
    └── Ntuple2      (TTuple/TNtuple/TTree, id=1)
```

## Key Method References (from Geant4 11.4 docs)

| Topic | Geant4 Section |
|-------|---------------|
| Creating analysis manager | Analysis Manager Classes → Analysis Manager |
| File open/close/write | Analysis Manager Classes → Files handling |
| Multi-file handling | Analysis Manager Classes → Multiple files handling |
| Histogram creation | Analysis Manager Classes → Creating Histograms |
| Ntuple creation | Analysis Manager Classes → Creating Ntuples |
| Parallel processing | Analysis Manager Classes → Parallel Processing |
| Accumulables | Accumulables |
| Histogram properties (unit, log, activation) | Analysis Manager Classes → Histograms Properties |
