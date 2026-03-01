#include "simulation/sm/SMInternal.h"

// This translation unit is reserved for higher-level weak-interaction utilities
// (CKM/PMNS helpers, optional matter effect models, etc.).
//
// In v3.4 the core weak behaviour lives in:
// - SMDecay.cpp (data-driven decays for W/Z/H and several hadrons)
// - SMNeutrino.cpp (PMNS oscillations)
// - SMHadronize.cpp (heavy quark weak decays as a gameplay-friendly approximation)
//
// Keeping a dedicated file ensures future expansions don't balloon other units.

namespace sm
{
	// Intentionally empty for now.
}
