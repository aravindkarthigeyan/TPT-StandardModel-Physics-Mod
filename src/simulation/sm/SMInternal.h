#pragma once

#include "simulation/sm/SMApi.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace sm
{
	// ---------------------------------------------------------------------
	// Flavour enums (valence). Anti-particles are represented by element type.
	// ---------------------------------------------------------------------
	enum Flavor : int
	{
		FLAV_U = 0,
		FLAV_D = 1,
		FLAV_S = 2,
		FLAV_C = 3,
		FLAV_B = 4,
		FLAV_T = 5,
		FLAV_INVALID = 7
	};

	inline int QuarkCharge3(Flavor f)
	{
		switch (f)
		{
		case FLAV_U:
		case FLAV_C:
		case FLAV_T:
			return +2;
		case FLAV_D:
		case FLAV_S:
		case FLAV_B:
			return -1;
		default:
			return 0;
		}
	}

	inline Flavor QuarkFlavorFromType(int t)
	{
		switch (t)
		{
		case PT_UQRK:
		case PT_AUQR:
			return FLAV_U;
		case PT_DQRK:
		case PT_ADQR:
			return FLAV_D;
		case PT_SQRK:
		case PT_ASQR:
			return FLAV_S;
		case PT_CQRK:
		case PT_ACQR:
			return FLAV_C;
		case PT_BQRK:
		case PT_ABQR:
			return FLAV_B;
		case PT_TQRK:
		case PT_ATQR:
			return FLAV_T;
		default:
			return FLAV_INVALID;
		}
	}

	inline int TypeFromFlavor(Flavor f, bool anti)
	{
		if (!anti)
		{
			switch (f)
			{
			case FLAV_U: return PT_UQRK;
			case FLAV_D: return PT_DQRK;
			case FLAV_S: return PT_SQRK;
			case FLAV_C: return PT_CQRK;
			case FLAV_B: return PT_BQRK;
			case FLAV_T: return PT_TQRK;
			default: return 0;
			}
		}
		else
		{
			switch (f)
			{
			case FLAV_U: return PT_AUQR;
			case FLAV_D: return PT_ADQR;
			case FLAV_S: return PT_ASQR;
			case FLAV_C: return PT_ACQR;
			case FLAV_B: return PT_ABQR;
			case FLAV_T: return PT_ATQR;
			default: return 0;
			}
		}
	}

	inline bool IsLightAnyQuark(int t)
	{
		return t == PT_UQRK || t == PT_DQRK || t == PT_SQRK ||
		       t == PT_AUQR || t == PT_ADQR || t == PT_ASQR;
	}

	// ---------------------------------------------------------------------
	// Deterministic RNG helpers (optional). The mod can be built with
	// -DSM_DETERMINISTIC to make SM reactions reproducible.
	// ---------------------------------------------------------------------
	inline uint32_t Hash32(uint32_t x)
	{
		// A small reversible integer hash (mix) for deterministic pseudo-randomness.
		x ^= x >> 16;
		x *= 0x7feb352dU;
		x ^= x >> 15;
		x *= 0x846ca68bU;
		x ^= x >> 16;
		return x;
	}

	inline uint32_t RandU32(Simulation *sim, int i, uint32_t salt)
	{
	#ifdef SM_DETERMINISTIC
		uint32_t tick = static_cast<uint32_t>(sim ? sim->currentTick : 0);
		uint32_t pid = static_cast<uint32_t>(i);
		return Hash32(tick ^ (pid * 0x9e3779b9U) ^ salt);
	#else
		(void)sim;
		(void)i;
		(void)salt;
		return RNG::Ref().gen();
	#endif
	}

	inline int Between(Simulation *sim, int i, uint32_t salt, int lo, int hi)
	{
		if (hi <= lo)
			return lo;
		uint32_t r = RandU32(sim, i, salt);
		uint32_t span = static_cast<uint32_t>(hi - lo + 1);
		return lo + static_cast<int>(r % span);
	}

	inline bool Chance(Simulation *sim, int i, uint32_t salt, int nom, int denom)
	{
		if (denom <= 0)
			return false;
		if (nom <= 0)
			return false;
		uint32_t r = RandU32(sim, i, salt);
		return static_cast<int>(r % static_cast<uint32_t>(denom)) < nom;
	}

	inline float Uniform01(Simulation *sim, int i, uint32_t salt)
	{
		uint32_t r = RandU32(sim, i, salt);
		return (r & 0xFFFFFF) / float(0x1000000);
	}

	// ---------------------------------------------------------------------
	// Tick budgets (to keep FPS stable under particle showers)
	// ---------------------------------------------------------------------
	enum class BudgetKind : uint8_t
	{
		Decay,
		Interaction,
		Hadronize
	};

	bool TakeBudget(Simulation *sim, BudgetKind kind, int cost);

	// ---------------------------------------------------------------------
	// Quantum numbers (extended)
	// ---------------------------------------------------------------------
	struct SMQN
	{
		int q3 = 0;   // electric charge * 3
		int b3 = 0;   // baryon number * 3
		int le = 0;   // electron-family lepton number
		int lmu = 0;  // muon-family lepton number
		int ltau = 0; // tau-family lepton number
		int s = 0;    // strangeness
		int c = 0;    // charm
		int b = 0;    // beauty (bottomness)
		int t = 0;    // topness
	};

	inline SMQN operator+(const SMQN &a, const SMQN &b)
	{
		SMQN r;
		r.q3 = a.q3 + b.q3;
		r.b3 = a.b3 + b.b3;
		r.le = a.le + b.le;
		r.lmu = a.lmu + b.lmu;
		r.ltau = a.ltau + b.ltau;
		r.s = a.s + b.s;
		r.c = a.c + b.c;
		r.b = a.b + b.b;
		r.t = a.t + b.t;
		return r;
	}

	inline SMQN operator-(const SMQN &a, const SMQN &b)
	{
		SMQN r;
		r.q3 = a.q3 - b.q3;
		r.b3 = a.b3 - b.b3;
		r.le = a.le - b.le;
		r.lmu = a.lmu - b.lmu;
		r.ltau = a.ltau - b.ltau;
		r.s = a.s - b.s;
		r.c = a.c - b.c;
		r.b = a.b - b.b;
		r.t = a.t - b.t;
		return r;
	}

	SMQN GetQN(const Particle &p);
	SMQN GetQNType(int type, int tmp, int tmp2);

	enum ConserveFlags : uint32_t
	{
		CONSERVE_STRONG = 0,           // strict: conserve Q,B, lepton families, and all flavours
		CONSERVE_WEAK   = 1u << 0,      // allow flavour (s,c,b,t) to change (weak interactions)
		CONSERVE_OSC    = 1u << 1,      // allow lepton-family changes (oscillations)
	};

	bool CheckConservation(const Particle &parent, const Particle *daughters, int nd, uint32_t flags);

	// ---------------------------------------------------------------------
	// Shared neighbor iteration (checks pmap + photons safely)
	// ---------------------------------------------------------------------
	struct Neighbor
	{
		int id = -1;
		int type = 0;
		int x = 0;
		int y = 0;
	};

	// Calls callback for every neighboring particle (radius in pixels).
	template <typename Fn>
	inline void ForEachNeighbor(Simulation *sim, const Particle *parts, int cx, int cy, int radius, bool includeCenter, Fn &&fn)
	{
		const int x0 = std::max(0, cx - radius);
		const int x1 = std::min(XRES - 1, cx + radius);
		const int y0 = std::max(0, cy - radius);
		const int y1 = std::min(YRES - 1, cy + radius);

		for (int y = y0; y <= y1; y++)
		for (int x = x0; x <= x1; x++)
		{
			if (!includeCenter && x == cx && y == cy)
				continue;

			int rid, rt;
			int r = sim->photons[y][x];
			if (DecodePMAP(parts, r, rid, rt))
			{
				Neighbor nb{rid, rt, x, y};
				fn(nb);
			}
			r = sim->pmap[y][x];
			if (DecodePMAP(parts, r, rid, rt))
			{
				Neighbor nb{rid, rt, x, y};
				fn(nb);
			}
		}
	}
}
