// SMPhysics.h (public API)
//
// This header is intentionally small: the Standard Model mod implementation
// lives in src/simulation/sm/*.cpp and is accessed through the declarations
// in simulation/sm/SMApi.h.
//
// Keeping this header light avoids massive rebuild times when adding new
// particles / decays.

#pragma once

#include "simulation/sm/SMApi.h"
