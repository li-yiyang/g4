# Data Specification Report Template

Generate this report after the user has confirmed their schema, output
format, and pre-dump analysis choices. Fill `{{PLACEHOLDER}}` markers
from the Q&A results. Include the complete report in the response so
the user has a self-contained specification document.

---

# Data Specification: `{{project_name}}`

**Generated:** `{{date}}`
**Geant4 Version:** `{{geant4_version}}`

---

## 1. Simulation Header Metadata

| Field | Value |
|-------|-------|
| `run_date` | `{{run_date}}` (ISO-8601, utc) |
| `random_seed` | `{{random_seed}}` (int64) |
| `physics_list` | `{{physics_list}}` (e.g. `G4EmStandardPhysics_option4`) |
| `detector_name` | `{{detector_name}}` |
| `primary_particle` | `{{primary_particle}}` (e.g. `gamma`, `e-`) |
| `primary_energy` | `{{primary_energy}} {{primary_energy_unit}}` |
| `primary_direction` | `{{primary_direction}}` |
| `primary_position` | `{{primary_position}}` |
| `n_events` | `{{n_events}}` |
| `world_material` | `{{world_material}}` (e.g. `G4_AIR`) |
| `n_threads` | `{{n_threads}}` (1 = single-threaded) |

---

## 2. Data Body — Slot Definitions

### Record Layout: `{{record_type}}` (e.g. per-event, per-step, per-hit)

| # | Slot Name | Type | Unit | Description | Source | Req |
|---|-----------|------|------|-------------|--------|-----|
| 0 | `{{slot_name_0}}` | `{{dtype_0}}` | `{{unit_0}}` | `{{desc_0}}` | `{{source_0}}` | {{req_0}} |
| 1 | `{{slot_name_1}}` | `{{dtype_1}}` | `{{unit_1}}` | `{{desc_1}}` | `{{source_1}}` | {{req_1}} |
| ... | ... | ... | ... | ... | ... | ... |
| N | `{{slot_name_N}}` | `{{dtype_N}}` | `{{unit_N}}` | `{{desc_N}}` | `{{source_N}}` | {{req_N}} |

**Type key:** `i32` (int32), `i64` (int64), `f64` (double), `str` (string)
**Req key:** Y (required), N (optional)
**Source:** The Geant4 API call that provides the value (e.g. `G4Step::GetTotalEnergyDeposit()`,
`G4Track::GetTrackID()`, `G4Event::GetPrimaryVertex()->GetPrimary()`)

### Derived Fields (Pre-Dump Analysis)

These fields are computed in-simulation before writing:

| # | Slot Name | Type | Unit | Computation |
|---|-----------|------|------|-------------|
| {{#each derived}}
| {{index}} | `{{name}}` | `{{dtype}}` | `{{unit}}` | {{formula}} |
| {{/each}}

---

## 3. Pre-Dump Analysis

The following analysis is performed in-simulation and histogram output is
embedded alongside the data or printed to terminal:

| Analysis | Type | Parameters | Output |
|----------|------|------------|--------|
| {{#each analysis}}
| `{{name}}` | `{{kind}}` | `{{params}}` | `{{output}}` |
| {{/each}}

- **Counter accumulation** — `edep` summed per detector volume per event into per-event scalars
- **Waveform histogram** — `edep` binned into `{{n_bins}}` time bins of `{{bin_width}}` ns per event, forming a time-domain profile
- **Energy spectrum** — `{{h1_edep_name}}` histogram: `{{n_bins}}` bins from `{{edep_min}}` to `{{edep_max}}` {{edep_unit}}
- **Timing histogram** — `{{h1_time_name}}` histogram: first-hit time, `{{time_bins}}` bins from `{{time_min}}` to `{{time_max}}` ns
- **Per-run statistics** — total `edep`, `edep²` (for RMS), event count, efficiency

---

## 4. Output Format

| Property | Value |
|----------|-------|
| **Format** | `{{output_format}}` (ROOT / CSV / DuckDB / Custom Binary) |
| **Filename** | `{{output_filename}}` |
| **File extension** | `{{output_extension}}` |
| **Encoding** | `{{encoding}}` (UTF-8 for CSV, binary for ROOT/BIN, columnar for DuckDB) |
| **Compression** | `{{compression}}` (none / gzip / zstd) |

{{#if custom_binary}}
### Binary Layout

```
{{binary_layout_diagram}}
```
{{/if}}

{{#if duckdb}}
### Database Schema

```sql
{{duckdb_ddl}}
```
{{/if}}

---

## 5. How to Load / Read / Analyze

### Loading the Data

{{#if format_rooot}}

**ROOT (C++):**
```cpp
#include <TFile.h>
#include <TTreeReader.h>
TFile f("{{output_filename}}");
TTreeReader reader("{{ntuple_name}}", &f);
TTreeReaderValue<Int_t> event_id(reader, "event_id");
TTreeReaderValue<Double_t> edep(reader, "edep_MeV");
while (reader.Next()) {
    // process *event_id, *edep
}
```

**Python (uproot):**
```python
import uproot
import numpy as np
f = uproot.open("{{output_filename}}")
arr = f["{{ntuple_name}}"].arrays(library="np")
edep = arr["edep_MeV"]
particle = arr["particle"]
print(f"events: {len(edep)}, mean edep: {edep.mean():.3f} MeV")
```

{{/if}}

{{#if format_csv}}

**Python (pandas):**
```python
import pandas as pd
df = pd.read_csv("{{output_filename}}")
print(df.describe())
print(df.groupby("particle")["edep_MeV"].agg(["mean", "std", "count"]))
```

**Shell (quick inspection):**
```bash
head -20 {{output_filename}}
awk -F',' 'NR>1 {sum[$5]+=$4; n[$5]++} END {for (p in sum) print p, sum[p]/n[p]}' {{output_filename}}
```

{{/if}}

{{#if format_duckdb}}

**Python (duckdb):**
```python
import duckdb
conn = duckdb.connect("{{output_filename}}")
df = conn.execute("""
    SELECT {{primary_group}}, AVG({{primary_value}}) AS avg_val, COUNT(*) AS n
    FROM {{table_name}}
    GROUP BY {{primary_group}}
    ORDER BY avg_val DESC
""").fetchdf()
print(df)
```

**CLI:**
```bash
duckdb {{output_filename}} -c "SELECT * FROM {{table_name}} LIMIT 10"
duckdb {{output_filename}} -c "COPY {{table_name}} TO 'output.parquet' (FORMAT PARQUET)"
```

{{/if}}

{{#if format_binary}}

**Python (struct):**
```python
import struct
HEADER_FMT = "{{header_fmt}}"
ROW_FMT = "{{row_fmt}}"
with open("{{output_filename}}", "rb") as f:
    header = struct.unpack(HEADER_FMT, f.read(struct.calcsize(HEADER_FMT)))
    f.seek({{header_size}})
    row_sz = struct.calcsize(ROW_FMT)
    while (data := f.read(row_sz)):
        {{unpack_vars}} = struct.unpack(ROW_FMT, data)
        print({{print_expr}})
```

**C (stdio):**
```c
#include <stdio.h>
#include <stdint.h>

typedef struct { {{c_header_fields}} } Header;
typedef struct { {{c_row_fields}} } Row;

int main() {
    FILE* f = fopen("{{output_filename}}", "rb");
    Header h; fread(&h, sizeof(Header), 1, f);
    printf("n_events: %u\n", h.n_events);
    Row r;
    while (fread(&r, sizeof(Row), 1, f) == 1) {
        printf({{c_print_fmt}});
    }
    fclose(f);
    return 0;
}
```

{{/if}}

### Suggested Analysis Queries

1. **Energy spectrum:** `{{analysis_query_1}}`
2. **Detector efficiency:** `{{analysis_query_2}}`
3. **Timing resolution:** `{{analysis_query_3}}`

---

## 6. Known Limitations

- `{{limitation_1}}`
- `{{limitation_2}}`
- `{{limitation_3}}`

---

*Report generated by `geant4-data-dump` skill. Update this document when
schema changes.*
