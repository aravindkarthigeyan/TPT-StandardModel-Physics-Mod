# Standard Model Physics Mod – v3.4 architecture notes

This snapshot refactors the Standard Model (SM) mod logic into data-driven, table-based modules under:

```
src/simulation/sm/
```

The goal is **maximum Standard Model flavour** while keeping the sim **playable** (bounded per-tick work, local neighborhood scans only, no global clustering).

## Major changes

### 1) Header split: SMPhysics.h is now a thin API

- `src/simulation/SMPhysics.h` now just includes `simulation/sm/SMApi.h`.
- All heavy logic moved into `.cpp` units in `src/simulation/sm/`.

This massively improves incremental compile time and keeps the SM logic modular.

### 2) Central, data-driven decay engine

File: `src/simulation/sm/SMDecay.cpp`

- Decays are specified in a **table** (`DecayChannel[]`).
- `sm::TryDecay(sim, i, x, y, parts)` samples a channel by weight and spawns daughters.
- A **conservation gate** (`sm::CheckConservation`) runs for every channel.

Currently implemented (toy-but-consistent) decays include:

- PION, MUON, TAU
- NTRN/ANTR beta decay
- LAMB/ALMB
- KAON (charged, KS/KL modes)
- W/Z/H
- Resonances: RHO/OMEG/PHI/DELT

### 3) Explicit quantum-number bookkeeping

File: `src/simulation/sm/SMConserve.cpp`

Quantum numbers tracked:

- Electric charge (Q*3)
- Baryon number (B*3)
- Lepton family numbers (Le, Lmu, Ltau)
- Strangeness/charm/bottomness/topness (S, C, B', T)

Every decay in the table is checked. Weak decays set a flag that allows flavour changes.

### 4) CKM-weighted heavy-quark weak decays (game-friendly)

File: `src/simulation/sm/SMHadronize.cpp`

Because `life` is used as a **confinement timer** for quarks, heavy quark weak decays are handled in `sm::UpdateQuarkCommon`:

- t -> W + b (dominant)
- b -> W + c/u
- c -> W + s/d

These are CKM-weighted (approx) and conservation-gated.

### 5) Local string hadronization hint (tmp3/tmp4)

When W/Z/H decay hadronically into a q-qbar pair, the decay engine assigns:

- `tmp3 = string_id` (small positive ID)
- `tmp4 = partner particle id`

Hadronization prefers pairing partners with matching string IDs in local neighborhoods, improving jet-like outcomes without any global search.

### 6) Minimal resonance layer

New elements:

- `RHO`  (vector meson resonance)
- `OMEG` (omega)
- `PHI`  (phi)
- `DELT` (delta baryon)

Hadronization may create resonances first at higher relative energies.

### 7) PMNS neutrino oscillations with safe type conversion

File: `src/simulation/sm/SMNeutrino.cpp`

- Oscillations use a cheap 3-flavour model.
- Conversion uses `sim->part_change_type(...)` (not direct mutation).

Neutrino controls:

- `tmp`  : 0=neutrino, 1=anti-neutrino
- `tmp2` : baseline counter (ticks)
- `tmp3 bit0`: 0 = fast averaged; 1 = phase-based
- `tmp3 bit1`: matter-effect bias toggle (cheap)

### 8) Gravity realism knobs

- `SMAS` now supports a wider softened inverse-square kernel:
  - `tmp`  : strength (-100..100)
  - `tmp2` : 0 = compact kernel; nonzero = inverse-square kernel

- `PHOT` applies a small lensing bend each update using the existing gravity field.

## Build integration

- `src/simulation/meson.build` adds `subdir('sm')`
- `src/simulation/sm/meson.build` adds new SM compilation units
- `src/simulation/elements/meson.build` registers new resonance elements

## Performance notes

To keep FPS stable in particle showers, the SM modules use small per-tick budgets:

- decay budget
- interaction budget
- hadronization budget

Budgets are enforced in `SMApi.cpp` and consumed in the critical hot paths.
