# Geant4 Geometry — API Reference

See also:
- <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/Geometry/geometry.html>
- <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/Geometry/geomSolids.html>
- <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/Geometry/geomLogical.html>
- <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/Geometry/geomPhysical.html>

---

## Solids

All solids are allocated with `new` and auto-registered in `G4SolidStore`.
Use **half-dimensions** unless noted otherwise.

### CSG Solids — Quick Reference

| Class | Parameters | Notes |
|-------|-----------|-------|
| `G4Box` | `name, pX, pY, pZ` | Half-lengths in X, Y, Z |
| `G4Tubs` | `name, pRMin, pRMax, pDz, pSPhi, pDPhi` | Tube section. Angles in radians |
| `G4CutTubs` | `name, pRMin, pRMax, pDz, pSPhi, pDPhi, pLowNorm, pHighNorm` | Cut tube with angled end faces |
| `G4Cons` | `name, pRmin1, pRmax1, pRmin2, pRmax2, pDz, pSPhi, pDPhi` | Cone. radii at -pDz and +pDz |
| `G4Sphere` | `name, pRmin, pRmax, pSPhi, pDPhi, pSTheta, pDTheta` | Spherical shell section |
| `G4Orb` | `name, pRmax` | Full solid sphere |
| `G4Torus` | `name, pRmin, pRmax, pRtor, pSPhi, pDPhi` | Torus section |
| `G4Para` | `name, dx, dy, dz, alpha, theta, phi` | Parallelepiped with angles |
| `G4Trd` | `name, dx1, dx2, dy1, dy2, dz` | Trapezoid |
| `G4Trap` | See constructors below | Generic trapezoid (3 variants) |
| `G4Polycone` | `name, phiStart, phiTotal, numZPlanes, zPlane[], rInner[], rOuter[]` | Polycone, Z planes increasing |
| `G4GenericPolycone` | `name, phiStart, phiTotal, numRZ, r[], z[]` | Polycone, arbitrary Z order |
| `G4Polyhedra` | `name, phiStart, phiTotal, numSide, numZPlanes, zPlane[], rInner[], rOuter[]` | Polyhedra |
| `G4EllipticalTube` | `name, xSemiAxis, ySemiAxis, Dz` | Elliptical cross-section tube |
| `G4Ellipsoid` | `name, xSemiAxis, ySemiAxis, zSemiAxis, zBottomCut, zTopCut` | Triaxial ellipsoid |
| `G4EllipticalCone` | `name, xSemiAxis, ySemiAxis, zHeight, zTopCut` | Elliptical cone |
| `G4Paraboloid` | `name, Dz, R1, R2` | Parabolic (R1 at -Dz, R2 at +Dz) |
| `G4Hype` | `name, innerRadius, outerRadius, innerStereo, outerStereo, halfLenZ` | Hyperbolic profile |
| `G4Tet` | `name, anchor, p2, p3, p4, degeneracyFlag` | Tetrahedron (4 points) |
| `G4ExtrudedSolid` | `name, polygon, zsections` or `name, polygon, halfZ, off1, scale1, off2, scale2` | Extruded polygon |
| `G4TwistedBox` | `name, twistedangle, pDx, pDy, pDz` | Box twisted along Z |
| `G4TwistedTrap` | `name, twistedangle, ...` | Trapezoid twisted along Z |
| `G4TwistedTrd` | `name, pDx1, pDx2, pDy1, pDy2, pDz, twistedangle` | Trd twisted along Z |
| `G4TwistedTubs` | `name, twistedangle, endinnerrad, endouterrad, halfzlen, dphi` | Tube twisted along Z |
| `G4GenericTrap` | `name, pDz, vertices` | Arbitrary trap (up to 8 vertices) |

### Common Patterns

```cpp
// Box
auto* solid_world = new G4Box("World", 1.0 * m, 1.0 * m, 1.0 * m);

// Full cylinder
auto* solid_target = new G4Tubs("Target", 0. * cm, 5. * cm, 10. * cm,
                                0. * deg, 360. * deg);

// Tube section
auto* solid_pipe = new G4Tubs("Pipe", 2. * cm, 3. * cm, 50. * cm,
                              0. * deg, 180. * deg);

// Full sphere
auto* solid_ball = new G4Orb("Ball", 10. * cm);

// Spherical shell section
auto* solid_shell = new G4Sphere("Shell", 8. * cm, 10. * cm,
                                 0. * deg, 360. * deg, 0. * deg, 90. * deg);
```

### G4Trap Constructors

```cpp
// Right Angular Wedge
G4Trap(name, pZ, pY, pX, pLTX);

// General trapezoid
G4Trap(name, pDz, pTheta, pPhi,
       pDy1, pDx1, pDx2, pAlp1,
       pDy2, pDx3, pDx4, pAlp2);

// From 8 points
G4Trap(name, pt[8]);
```

### Boolean Solids

**Performance**: tracking cost scales with the number of constituent solids.
Use sparingly in performance-critical areas.

```cpp
// Union
G4UnionSolid(name, solidA, solidB);
G4UnionSolid(name, solidA, solidB, rotation, translation);
G4UnionSolid(name, solidA, solidB, G4Transform3D);

// Subtraction (A - B)
G4SubtractionSolid(name, solidA, solidB);
G4SubtractionSolid(name, solidA, solidB, rotation, translation);

// Intersection
G4IntersectionSolid(name, solidA, solidB);
G4IntersectionSolid(name, solidA, solidB, rotation, translation);
```

The `G4RotationMatrix*` passed to Boolean constructors is NOT copied — do not
modify it afterwards. Prefer `G4Transform3D` (passed by value).

### Multi-Union

```cpp
auto* solid_union = new G4MultiUnion("Union");
solid_union->AddNode(*solid1, transform1);
solid_union->AddNode(*solid2, transform2);
solid_union->Voxelize();  // REQUIRED
```

### Tessellated Solids (CAD import)

```cpp
auto* solid_tess = new G4TessellatedSolid("Tess");

solid_tess->AddFacet(new G4TriangularFacet(v1, v2, v3, ABSOLUTE));
solid_tess->AddFacet(new G4QuadrangularFacet(v1, v2, v3, v4, ABSOLUTE));

solid_tess->SetSolidClosed(true);  // REQUIRED
```

### Solid Utilities

```cpp
solid->GetCubicVolume();
solid->GetSurfaceArea();
solid->GetPointOnSurface();

// Scale
auto* solid_scaled = new G4ScaledSolid("Scaled", original, G4Scale3D(sx, sy, sz));
```

---

## Logical Volumes

See also: <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/Geometry/geomLogical.html>

```cpp
G4LogicalVolume(G4VSolid*             pSolid,
                G4Material*           pMaterial,
                const G4String&       name,
                G4FieldManager*       pFieldMgr = nullptr,
                G4VSensitiveDetector* pSDetector = nullptr,
                G4UserLimits*         pULimits = nullptr,
                G4bool                optimise = true);
```

```cpp
auto* logic_world  = new G4LogicalVolume(solid_world,  mat_vacuum, "World");
auto* logic_target = new G4LogicalVolume(solid_target, mat_lead,   "Target");

logic_world->SetVisAttributes(G4VisAttributes(G4Colour::White()));
logic_target->SetVisAttributes(G4VisAttributes(G4Colour::Red()));
```

### Optional Logical Volume Properties

```cpp
logic_target->SetSensitiveDetector(sd);
logic_target->SetUserLimits(new G4UserLimits(max_step));
logic_target->SetFieldManager(field_mgr, true);  // force to daughters

// Regions
auto* region_calo = new G4Region("Calorimeter");
logic_calo->SetRegion(region_calo);
region_calo->AddRootLogicalVolume(logic_calo);
region_calo->SetProductionCuts(cuts);
```

---

## Physical Volumes

See also: <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/Geometry/geomPhysical.html>

### G4PVPlacement (Single Copy)

```cpp
// With nullptr rotation + translation
new G4PVPlacement(nullptr, G4ThreeVector(0., 0., 10. * cm),
                  logic_child, "Child", logic_mother, false, 0, true);

// With rotation
auto* rot = new G4RotationMatrix();
rot->rotateY(30. * deg);
new G4PVPlacement(rot, G4ThreeVector(0., 0., 10. * cm),
                  logic_child, "Child", logic_mother, false, 0, true);
```

The `G4RotationMatrix*` is NOT copied — do not modify after use.

### G4PVReplica (Identical Repeated Volumes)

```cpp
new G4PVReplica("Array", logic_child, logic_mother,
                kXAxis, 5, 10. * mm);
new G4PVReplica("Slices", logic_child, logic_mother,
                kPhi, 4, 0.5 * M_PI * rad, 0.);
```

Rules:
- Must completely fill the mother volume.
- Must be the mother's **only** daughter.
- Cannot nest other volumes inside `kRho` replicas.
- World volume cannot be a replica.

### G4PVDivision

```cpp
// By count
new G4PVDivision("Div", logic_child, logic_mother,
                 kZAxis, 10, 0.);

// By width
new G4PVDivision("Div", logic_child, logic_mother,
                 kZAxis, 5. * cm, 10. * cm);

// By count + width (copies don't fill mother)
new G4PVDivision("Div", logic_child, logic_mother,
                 kZAxis, 3, 10. * cm, 5. * cm);
```

Supported division axes:

| Solid | Axes |
|-------|------|
| `G4Box` | `kXAxis`, `kYAxis`, `kZAxis` |
| `G4Tubs` | `kRho`, `kPhi`, `kZAxis` |
| `G4Cons` | `kRho`, `kPhi`, `kZAxis` |
| `G4Trd` | `kXAxis`, `kYAxis`, `kZAxis` |
| `G4Para` | `kXAxis`, `kYAxis`, `kZAxis` |
| `G4Polycone` | `kRho`, `kPhi`, `kZAxis` |
| `G4Polyhedra` | `kRho`, `kPhi`, `kZAxis` |

### G4PVParameterised

```cpp
new G4PVParameterised("Param", logic_child, logic_mother,
                      kZAxis, 100, param, true);
```

Must implement `G4VPVParameterisation` with:

```cpp
void ComputeTransformation(const G4int copyNo,
                           G4VPhysicalVolume* physVol) const override;
void ComputeDimensions(G4Tubs& solid,  // type must match
                       const G4int copyNo,
                       const G4VPhysicalVolume* physVol) const override;
```

### G4ReplicatedSlice

Like `G4PVDivision` but with gaps. Extra parameter: `half_gap`.

---

## Construction Order

```
Materials → Solids → Logical Volumes → Physical Volumes
                                         (inside→outside, world last)
```
