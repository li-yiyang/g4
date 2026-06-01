# Output Format Reference

Four output formats with tradeoffs, setup code, and reader templates.

---

## Format 1: G4AnalysisManager (ROOT Ntuple)

**Recommended when:** Using ROOT for analysis, histograms needed in-simulation,
or the end user works in the ROOT ecosystem.

**File:** `output.root` (also supports `.csv`, `.hdf5`, `.xml` by changing extension)

**Pros:** Thread-safe, built into Geant4, no external deps, auto-merges
worker histograms/ntuples in MT mode.
**Cons:** Requires ROOT to read (C++ or PyROOT). Not human-readable for the
`.root` format.

### Setup in RunAction

```cpp
#include <G4AnalysisManager.hh>

// Constructor: define histograms and ntuples
RunAction::RunAction() {
    auto* am = G4AnalysisManager::Instance();
    am->SetDefaultFileType("root");

    am->CreateH1("edep", "Energy Deposit", 100, 0., 10., "MeV");

    am->CreateNtuple("data", "Simulation data");
    am->CreateNtupleIColumn("event_id");
    am->CreateNtupleDColumn("edep_MeV");
    am->CreateNtupleDColumn("time_ns");
    am->CreateNtupleSColumn("particle");
    am->CreateNtupleSColumn("detector");
    am->FinishNtuple();
}

void RunAction::BeginOfRunAction(const G4Run*) {
    G4AnalysisManager::Instance()->OpenFile("output.root");
}

void RunAction::EndOfRunAction(const G4Run*) {
    auto* am = G4AnalysisManager::Instance();
    am->Write();
    am->CloseFile();
}
```

### Filling in EventAction

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    auto* am = G4AnalysisManager::Instance();
    am->FillH1(0, fEdep / MeV);
    am->FillNtupleIColumn(0, event->GetEventID());
    am->FillNtupleDColumn(1, fEdep / MeV);
    am->FillNtupleDColumn(2, fTime / ns);
    am->FillNtupleSColumn(3, fParticleName);
    am->FillNtupleSColumn(4, fDetectorName);
    am->AddNtupleRow();
}
```

### Multi-threading

```cpp
// Enable ntuple merging across threads (ROOT only)
am->SetNtupleMerging(true);
// For CSV output, disable merging:
am->SetNtupleMerging(false);
```

### Python Reader (via uproot)

```python
import uproot
f = uproot.open("output.root")
data = f["data"].arrays()  # or .arrays(library="pd") for pandas
print(data["event_id"], data["edep_MeV"])
```

---

## Format 2: CSV via std::ofstream

**Recommended when:** Small test runs (<10k events), quick inspection,
zero dependencies, or pipeline consumption (Python/R scripts).

**File:** `output.csv`

**Pros:** No dependencies. Human-readable. Universally readable.
**Cons:** Slow for large datasets. No compression. MT requires per-thread files
or locking.

### Setup

```cpp
#include <fstream>

// In RunAction
std::ofstream fCsvFile;

void RunAction::BeginOfRunAction(const G4Run*) {
    fCsvFile.open("output.csv");
    fCsvFile << "event_id,detector_id,time_ns,edep_MeV,particle\n";
}

void RunAction::EndOfRunAction(const G4Run*) {
    fCsvFile.close();
}
```

### Per-Event Writing

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    auto* primary = event->GetPrimaryVertex()->GetPrimary();
    fRunAction->fCsvFile
        << event->GetEventID() << ","
        << fDetectorID << ","
        << fTime / ns << ","
        << fEdep / MeV << ","
        << primary->GetParticleDefinition()->GetParticleName() << "\n";
}
```

### Multi-Threaded Variant

```cpp
// Per-thread files to avoid locking
#include <G4Threading.hh>
G4String filename = "output_t" +
    std::to_string(G4Threading::G4GetThreadId()) + ".csv";
fCsvFile.open(filename);
```

### Python Reader

```python
import pandas as pd
df = pd.read_csv("output.csv")
print(df.groupby("particle")["edep_MeV"].mean())
```

---

## Format 3: DuckDB

**Recommended when:** SQL-based analysis, large datasets, embedded database
with no server, or the user prefers SQL over ROOT/Python loops.

**File:** `output.duckdb` (single-file embedded DB)

**Pros:** SQL querying, zero-config, fast analytical queries, columnar storage,
supports Parquet export. Python/R/CLI interfaces.
**Cons:** Adds external dependency (`libduckdb`). Schema must be planned upfront.

### Workflow

1. **Plan schema** — ask user to confirm table structure, column types,
   primary keys, and any indexes.
2. **Add dependency** — link `duckdb` to CMake. User confirms.
3. **Implement** — open DB in `RunAction::BeginOfRunAction`, INSERT rows
   in `EventAction::EndOfEventAction`, close in `RunAction::EndOfRunAction`.

### Schema Example (Counter Detector)

```sql
CREATE TABLE hits (
    event_id INTEGER NOT NULL,
    detector_id VARCHAR,
    time_ns DOUBLE,
    edep_MeV DOUBLE,
    particle VARCHAR NOT NULL
);
CREATE INDEX idx_event ON hits(event_id);
```

### Schema Example (Verbose Logger)

```sql
CREATE TABLE steps (
    event_id INTEGER NOT NULL,
    track_id INTEGER NOT NULL,
    step_number INTEGER NOT NULL,
    pdg INTEGER,
    parent_pdg INTEGER,
    particle_name VARCHAR,
    charge DOUBLE,
    kinetic_energy_MeV DOUBLE,
    px_MeVc DOUBLE, py_MeVc DOUBLE, pz_MeVc DOUBLE,
    x_mm DOUBLE, y_mm DOUBLE, z_mm DOUBLE,
    time_ns DOUBLE,
    step_length_mm DOUBLE,
    track_length_mm DOUBLE,
    energy_deposited_MeV DOUBLE,
    proc_name VARCHAR,
    volume_name VARCHAR,
    volume_copy INTEGER,
    PRIMARY KEY (event_id, track_id, step_number)
);
```

### CMakeLists.txt

```cmake
find_package(DuckDB REQUIRED)
target_link_libraries(g4 ${Geant4_LIBRARIES} duckdb)
```

### C++ Implementation Skeleton

```cpp
#include <duckdb.hpp>

duckdb::DuckDB fDB;
duckdb::Connection fConn;

void RunAction::BeginOfRunAction(const G4Run*) {
    fDB = duckdb::DuckDB("output.duckdb");
    fConn = duckdb::Connection(fDB);
    fConn.Query("CREATE TABLE IF NOT EXISTS hits ("
        "event_id INTEGER, edep_MeV DOUBLE, particle VARCHAR)");
}

void EventAction::EndOfEventAction(const G4Event* event) {
    fConn.Query("INSERT INTO hits VALUES (" +
        std::to_string(event->GetEventID()) + ", " +
        std::to_string(fEdep / MeV) + ", '" +
        fParticleName + "')");
}
// NOTE: Use prepared statements in production for performance & safety
```

### Python Reader

```python
import duckdb
conn = duckdb.connect("output.duckdb")
df = conn.execute("""
    SELECT particle, AVG(edep_MeV) AS avg_edep, COUNT(*) AS n
    FROM hits GROUP BY particle
""").fetchdf()
print(df)
```

### CLI Reader

```bash
duckdb output.duckdb -c "SELECT * FROM hits LIMIT 10"
duckdb output.duckdb -c "COPY hits TO 'output.parquet' (FORMAT PARQUET)"
```

---

## Format 4: Custom Binary

**Recommended when:** Minimum I/O overhead, very large event counts,
custom analysis pipeline, or embedded/real-time systems.

**File:** `output.bin`

**Pros:** Fastest I/O. Smallest file size. Full control over layout.
**Cons:** Not portable (endianness, padding). Must write reader scripts. No
self-describing schema.

### Workflow

1. **Plan format** — define header structure (magic bytes, version, metadata)
   and body row structure (fixed-size struct or length-prefixed rows).
   Present to user for confirmation.
2. **Implement writer** — write header in `RunAction::BeginOfRunAction`,
   write body rows in `EventAction/SteppingAction`, finalize in
   `RunAction::EndOfRunAction`.
3. **Provide reader template** — C or Python, based on user's preference.

### Binary Layout Example

```
[Header: 64 bytes]
  Magic:    4 bytes  ("G4DB")
  Version:  2 bytes  (uint16, e.g. 1)
  N_events: 4 bytes  (uint32)
  Seed:     4 bytes  (uint32)
  Reserved: 50 bytes (padding for future use)

[Body: N rows, each 24 bytes]
  event_id:   4 bytes (uint32)
  edep_MeV:   8 bytes (double)
  time_ns:    8 bytes (double)
  particle:   4 bytes (uint32, PDG encoding)
```

### C++ Writer

```cpp
#include <fstream>
#include <cstdint>

struct Header {
    char magic[4] = {'G', '4', 'D', 'B'};
    uint16_t version = 1;
    uint32_t n_events = 0;
    uint32_t seed = 0;
    char reserved[50] = {};
};

struct Row {
    uint32_t event_id;
    double edep_MeV;
    double time_ns;
    uint32_t particle_pdg;
};

std::ofstream fBin;
Header fHeader;

void RunAction::BeginOfRunAction(const G4Run*) {
    fBin.open("output.bin", std::ios::binary);
    fHeader.seed = fSeed;
    fBin.write(reinterpret_cast<const char*>(&fHeader), sizeof(Header));
}

void EventAction::EndOfEventAction(const G4Event* event) {
    Row row;
    row.event_id = (uint32_t)event->GetEventID();
    row.edep_MeV = fEdep / MeV;
    row.time_ns = fTime / ns;
    row.particle_pdg = fPDG;
    fBin.write(reinterpret_cast<const char*>(&row), sizeof(Row));
}

void RunAction::EndOfRunAction(const G4Run* run) {
    fHeader.n_events = run->GetNumberOfEventToBeProcessed();
    fBin.seekp(0);
    fBin.write(reinterpret_cast<const char*>(&fHeader), sizeof(Header));
    fBin.close();
}
```

### C Reader

```c
#include <stdio.h>
#include <stdint.h>

typedef struct { char magic[4]; uint16_t version; uint32_t n_events;
                 uint32_t seed; char reserved[50]; } Header;
typedef struct { uint32_t event_id; double edep_MeV; double time_ns;
                 uint32_t particle_pdg; } Row;

int main() {
    FILE* f = fopen("output.bin", "rb");
    Header h; fread(&h, 1, sizeof(Header), f);
    Row r;
    while (fread(&r, 1, sizeof(Row), f) == sizeof(Row))
        printf("%d,%f,%f,%d\n", r.event_id, r.edep_MeV, r.time_ns, r.particle_pdg);
    fclose(f);
}
```

### Python Reader (using struct)

```python
import struct

with open("output.bin", "rb") as f:
    magic, ver, n_evts, seed = struct.unpack("<4sHII", f.read(14))
    f.seek(64)  # skip to body (14 + 50 reserved)
    fmt = "<IddI"
    sz = struct.calcsize(fmt)
    while (data := f.read(sz)):
        eid, edep, t, pdg = struct.unpack(fmt, data)
        print(f"{eid},{edep:.3f},{t:.3f},{pdg}")
```

---

## Format Comparison

| | G4AnalysisManager | CSV | DuckDB | Custom Binary |
|---|---|---|---|---|
| File size | Medium (gzip) | Large | Small (col-enc) | Smallest |
| Speed | Fast (buffered) | Slow | Fast (col-scan) | Fastest |
| Dependencies | ROOT (for reading) | None | libduckdb | None |
| Human-readable | No (`.root`) | Yes | SQL CLI | No |
| Thread-safe | Yes (built-in) | Manual | Connection per thread | Manual |
| Queryable | ROOT macros | grep/awk | Full SQL | Custom |
| Schema evol. | Easy | N/A | ALTER TABLE | Hard |
