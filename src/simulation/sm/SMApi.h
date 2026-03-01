#pragma once

#include "simulation/ElementCommon.h"

namespace sm
{
	// --- QCD colour (stored in Particle::tmp for quarks/antiquarks) ---
	constexpr int COLOR_RED   = 0;
	constexpr int COLOR_GREEN = 1;
	constexpr int COLOR_BLUE  = 2;
	constexpr int COLOR_COUNT = 3;

	int RandomColor();
	void RandomizeGluonColourPair(Particle &p);

	// --- Basic kinematics helpers ---
	void SetRandomVelocity(Particle &p, float speed);
	void ClampSpeed(Particle &p, float minSpeed, float maxSpeed);

	// --- Safe pmap decode (works for both pmap and photons cells) ---
	bool DecodePMAP(const Particle *parts, int r, int &id, int &type);

	// --- Type predicates (SM particles) ---
	bool IsQuark(int t);
	bool IsAntiQuark(int t);
	bool IsAnyQuark(int t);
	bool IsAnti(int t);

	// --- PDG-ish helpers ---
	float MassMeV(int type, int tmp = 0, int tmp2 = 0);
	int DefaultLifeTicks(int type, int tmp = 0, int tmp2 = 0);

	// --- Central decay engine (table-driven) ---
	bool TryDecay(Simulation *sim, int i, int x, int y, Particle *parts);

	// --- Quark / neutrino update helpers used by many elements ---
	int UpdateQuarkCommon(UPDATE_FUNC_ARGS);
	int UpdateNeutrinoCommon(UPDATE_FUNC_ARGS);

	// --- Gravity helpers ---
	void ApplyRelativisticBending(Simulation *sim, Particle &p, int x, int y, float strength);

	// --- Graphics helpers ---
	int GraphicsQuarkColour(GRAPHICS_FUNC_ARGS);

	// --- Per-tick bookkeeping for SM systems (budgets, validation, etc.) ---
	void BeginSimTick(Simulation *sim);
}
