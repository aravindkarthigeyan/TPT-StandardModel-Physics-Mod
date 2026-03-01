// SMPhysics.h
// Simplified "Standard Model"-flavoured helpers for particle-physics elements.
//
// Design goals:
// - Fast (local neighborhood only, no global bookkeeping)
// - Robust (never assumes pmap/photons entries exist)
// - Deterministic enough to debug (uses RNG::Ref like the rest of TPT)
//
// This is NOT a full Standard Model / QCD simulator.
// It is a *gameplay-oriented approximation* that preserves:
// - particle identities
// - basic confinement/hadronization rules
// - key decays (pi, mu, neutron beta decay)

#pragma once

#include "simulation/ElementCommon.h"

namespace sm
{
	// "Color" in the QCD sense (not pixel colour). We encode it in Particle::tmp.
	constexpr int COLOR_RED   = 0;
	constexpr int COLOR_GREEN = 1;
	constexpr int COLOR_BLUE  = 2;
	constexpr int COLOR_COUNT = 3;

	// Convenience helpers ----------------------------------------------------
	inline int RandomColor()
	{
		return RNG::Ref().between(0, COLOR_COUNT - 1);
	}

	inline void SetRandomVelocity(Particle &p, float speed)
	{
		float a = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
		p.vx = speed * cosf(a);
		p.vy = speed * sinf(a);
	}

	inline void ClampSpeed(Particle &p, float minSpeed, float maxSpeed)
	{
		float s2 = p.vx * p.vx + p.vy * p.vy;
		if (s2 <= 1e-12f)
		{
			// If it's stationary, kick it.
			SetRandomVelocity(p, minSpeed);
			return;
		}
		float s = sqrtf(s2);
		if (s < minSpeed)
		{
			float k = minSpeed / s;
			p.vx *= k;
			p.vy *= k;
		}
		else if (s > maxSpeed)
		{
			float k = maxSpeed / s;
			p.vx *= k;
			p.vy *= k;
		}
	}

	// Type predicates --------------------------------------------------------
	inline bool IsQuark(int t)
	{
		return t == PT_UQRK || t == PT_DQRK;
	}

	inline bool IsAntiQuark(int t)
	{
		return t == PT_AUQR || t == PT_ADQR;
	}

	inline bool IsAnyQuark(int t)
	{
		return IsQuark(t) || IsAntiQuark(t);
	}

	inline bool IsGluon(int t)
	{
		return t == PT_GLUO;
	}

	// Flavor: 0 = up, 1 = down. Only for u/d sector.
	inline int QuarkFlavor(int t)
	{
		return (t == PT_UQRK || t == PT_AUQR) ? 0 : 1;
	}

	inline bool IsAnti(int t)
	{
		return t == PT_AUQR || t == PT_ADQR;
	}

	// Encodes pion charge based on a u/d quark and u/d anti-quark.
	// Returns: -1, 0, +1
	inline int PionChargeFromPair(int qType, int aqType)
	{
		// quark types: UQRK or DQRK
		// antiquark types: AUQR or ADQR
		if (qType == PT_UQRK && aqType == PT_ADQR) return +1; // u d̄ => π+
		if (qType == PT_DQRK && aqType == PT_AUQR) return -1; // d ū => π-
		// uū or dd̄ => π0-like
		return 0;
	}
}
