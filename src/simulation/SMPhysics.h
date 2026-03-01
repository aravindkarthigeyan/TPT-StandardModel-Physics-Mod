// SMPhysics.h
// Simplified "Standard Model"-flavoured helpers for particle-physics elements.
//
// Design goals (for The Powder Toy style cellular sim):
// - **Fast**: strictly local neighbourhood checks (no global bookkeeping / no N^2 forces)
// - **Robust**: never trusts pmap/photons indices without validating particle type
// - **Gameplay-friendly**: conservation-inspired rules, but no full QFT / lattice QCD
//
// This is NOT a precision Standard Model simulator.
// It is a *gameplay-oriented approximation* that tries to preserve:
// - particle identities (quarks/leptons/bosons) and basic quantum numbers
// - confinement-style hadronization for light quarks (u/d/s)
// - key weak decays (mu/tau, heavy quarks via W, Z/H decays)
// - Newtonian gravity compatibility (via gravmap/gravx/gravy)

#pragma once

#include "simulation/ElementCommon.h"

namespace sm
{
	// -------------------------------------------------------------------------
	// QCD colour (not pixel colour). Stored in Particle::tmp for quarks/antiquarks.
	// For gluons: tmp = colour, tmp2 = anticolour.
	// -------------------------------------------------------------------------
	constexpr int COLOR_RED   = 0;
	constexpr int COLOR_GREEN = 1;
	constexpr int COLOR_BLUE  = 2;
	constexpr int COLOR_COUNT = 3;

	inline int RandomColor()
	{
		return RNG::Ref().between(0, COLOR_COUNT - 1);
	}

	inline void RandomizeGluonColourPair(Particle &p)
	{
		p.tmp = RandomColor();
		p.tmp2 = RandomColor();
		if (p.tmp2 == p.tmp)
			p.tmp2 = (p.tmp + 1 + RNG::Ref().between(0, 1)) % COLOR_COUNT;
	}

	// -------------------------------------------------------------------------
	// Quark flavours (valence flavour). Anti-quarks use the same flavour enum,
	// with the sign encoded by element type (IsAntiQuark()).
	// -------------------------------------------------------------------------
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

	// charge in units of 1/3 e (e.g. up = +2, down = -1)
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

	// -------------------------------------------------------------------------
	// Kinematics helpers
	// -------------------------------------------------------------------------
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

	// Emit a daughter with a random direction component ("isotropic-ish"), preserving parent drift.
	inline int Emit(Simulation *sim, int x, int y, int type, float temp, float baseVx, float baseVy,
	                float speed, int tmp = 0, int tmp2 = 0, int life = 0)
	{
		int ni = sim->create_part(-3, x, y, type);
		if (ni < 0)
			return -1;

		Particle &p = sim->parts[ni];
		p.temp = temp;
		p.tmp = tmp;
		p.tmp2 = tmp2;
		if (life > 0)
			p.life = life;

		float a = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
		p.vx = baseVx + speed * cosf(a);
		p.vy = baseVy + speed * sinf(a);
		return ni;
	}

	// -------------------------------------------------------------------------
	// Safe pmap decode
	// -------------------------------------------------------------------------
	inline bool DecodePMAP(const Particle *parts, int r, int &id, int &type)
	{
		if (!r)
			return false;
		id = ID(r);
		type = TYP(r);
		if (id < 0 || id >= NPART)
			return false;
		if (parts[id].type != type)
			return false;
		return true;
	}

	// -------------------------------------------------------------------------
	// Type predicates
	// -------------------------------------------------------------------------
	inline bool IsQuark(int t)
	{
		return t == PT_UQRK || t == PT_DQRK || t == PT_SQRK || t == PT_CQRK || t == PT_BQRK || t == PT_TQRK;
	}
	inline bool IsAntiQuark(int t)
	{
		return t == PT_AUQR || t == PT_ADQR || t == PT_ASQR || t == PT_ACQR || t == PT_ABQR || t == PT_ATQR;
	}
	inline bool IsAnyQuark(int t)
	{
		return IsQuark(t) || IsAntiQuark(t);
	}
	inline bool IsLightAnyQuark(int t)
	{
		return t == PT_UQRK || t == PT_DQRK || t == PT_SQRK || t == PT_AUQR || t == PT_ADQR || t == PT_ASQR;
	}
	inline bool IsAnti(int t)
	{
		return IsAntiQuark(t);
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

	// -------------------------------------------------------------------------
	// Light hadrons (minimal spectrum):
	// - PION: u/d mesons (tmp = -1/0/+1)
	// - KAON: strange mesons (tmp = -1,0,+1,2 -> K-,K0,K+,K0bar)
	// - HPRT: proton (uud)
	// - NTRN: neutron (udd)
	// - LAMB: lambda (uds), ALMB anti-lambda (ū d̄ s̄)
	// -------------------------------------------------------------------------

	// Encodes pion charge based on a u/d quark and u/d anti-quark.
	inline int PionChargeFromPair(int qType, int aqType)
	{
		if (qType == PT_UQRK && aqType == PT_ADQR) return +1; // u d̄ => π+
		if (qType == PT_DQRK && aqType == PT_AUQR) return -1; // d ū => π-
		return 0; // uū or dd̄ => π0-like
	}

	// Determine meson (type + tmp state) from a (quark, anti-quark) pair.
	// Returns false if this pair is not supported in the minimal spectrum.
	inline bool MesonFromPair(int qType, int aqType, int &outType, int &outTmp)
	{
		Flavor fq = QuarkFlavorFromType(qType);
		Flavor fa = QuarkFlavorFromType(aqType);
		if (fq == FLAV_INVALID || fa == FLAV_INVALID)
			return false;

		// u/d sector -> pions
		bool q_ud = (fq == FLAV_U || fq == FLAV_D);
		bool a_ud = (fa == FLAV_U || fa == FLAV_D);
		if (q_ud && a_ud)
		{
			outType = PT_PION;
			outTmp = PionChargeFromPair(qType, aqType);
			return true;
		}

		// Kaons (u/d with sbar) and (s with ubar/dbar)
		if ((fq == FLAV_U || fq == FLAV_D) && fa == FLAV_S)
		{
			outType = PT_KAON;
			outTmp = (fq == FLAV_U) ? +1 : 0; // u sbar = K+, d sbar = K0
			return true;
		}
		if (fq == FLAV_S && (fa == FLAV_U || fa == FLAV_D))
		{
			outType = PT_KAON;
			outTmp = (fa == FLAV_U) ? -1 : 2; // s ubar = K-, s dbar = K0bar
			return true;
		}

		return false;
	}

	inline int BaryonFromLightTriplet(Flavor a, Flavor b, Flavor c, bool anti)
	{
		int cu = 0, cd = 0, cs = 0;
		Flavor arr[3] = {a, b, c};
		for (int k = 0; k < 3; k++)
		{
			if (arr[k] == FLAV_U) cu++;
			else if (arr[k] == FLAV_D) cd++;
			else if (arr[k] == FLAV_S) cs++;
			else return 0;
		}

		if (!anti)
		{
			if (cu == 2 && cd == 1 && cs == 0) return PT_HPRT;
			if (cu == 1 && cd == 2 && cs == 0) return PT_NTRN;
			if (cu == 1 && cd == 1 && cs == 1) return PT_LAMB;
			return 0;
		}
		else
		{
			// Anti-proton uses base element APRT.
			if (cu == 2 && cd == 1 && cs == 0) return PT_APRT;
			if (cu == 1 && cd == 2 && cs == 0) return PT_ANTR;
			if (cu == 1 && cd == 1 && cs == 1) return PT_ALMB;
			return 0;
		}
	}

	// -------------------------------------------------------------------------
	// Common quark update (u/d/s confinement + very simplified weak decays for s/c/b/t)
	// -------------------------------------------------------------------------
	inline bool TryWeakDecayQuark(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		int t = parts[i].type;
		bool anti = IsAnti(t);
		Flavor f = QuarkFlavorFromType(t);

		// Rough per-tick decay chances (gameplay tuned; NOT physical timescales):
		// t: very fast, b/c: fast-ish, s: slow-ish, u/d: effectively stable.
		int denom = 0;
		switch (f)
		{
		case FLAV_T: denom = 3; break;
		case FLAV_B: denom = 90; break;
		case FLAV_C: denom = 120; break;
		case FLAV_S: denom = 900; break;
		default: return false;
		}

		if (!RNG::Ref().chance(1, denom))
			return false;

		float temp = parts[i].temp;
		float vx = parts[i].vx;
		float vy = parts[i].vy;

		// Choose daughter quark flavour + W charge.
		int outQuarkType = 0;
		int wCharge = 0;

		if (!anti)
		{
			// quark
			if (f == FLAV_T)
			{
				outQuarkType = PT_BQRK;
				wCharge = +1; // t -> b + W+
			}
			else if (f == FLAV_B)
			{
				outQuarkType = PT_CQRK;
				wCharge = -1; // b -> c + W-
			}
			else if (f == FLAV_C)
			{
				outQuarkType = PT_SQRK;
				wCharge = +1; // c -> s + W+
			}
			else if (f == FLAV_S)
			{
				outQuarkType = PT_UQRK;
				wCharge = -1; // s -> u + W-
			}
		}
		else
		{
			// antiquark: charge-conjugate
			if (f == FLAV_T)
			{
				outQuarkType = PT_ABQR;
				wCharge = -1; // tbar -> bbar + W-
			}
			else if (f == FLAV_B)
			{
				outQuarkType = PT_ACQR;
				wCharge = +1; // bbar -> cbar + W+
			}
			else if (f == FLAV_C)
			{
				outQuarkType = PT_ASQR;
				wCharge = -1; // cbar -> sbar + W-
			}
			else if (f == FLAV_S)
			{
				outQuarkType = PT_AUQR;
				wCharge = +1; // sbar -> ubar + W+
			}
		}

		if (!outQuarkType)
			return false;

		// Spawn daughter quark and W boson. Give them correlated colours so hadronization works.
		int col = RandomColor();

		int dxw = RNG::Ref().between(-1, 1);
		int dyw = RNG::Ref().between(-1, 1);
		int xw = x + dxw;
		int yw = y + dyw;
		if (xw < 0) xw = 0;
		if (yw < 0) yw = 0;
		if (xw >= XRES) xw = XRES - 1;
		if (yw >= YRES) yw = YRES - 1;

		int q = sim->create_part(-3, x, y, outQuarkType);
		int w = sim->create_part(-3, xw, yw, PT_WBOS);
		if (q < 0 || w < 0)
		{
			if (q >= 0)
				sim->kill_part(q);
			if (w >= 0)
				sim->kill_part(w);
			return false;
		}

		parts[q].temp = temp;
		parts[q].vx = vx * 0.75f;
		parts[q].vy = vy * 0.75f;
		parts[q].tmp = col;
		parts[q].life = 30;

		parts[w].temp = temp;
		parts[w].vx = vx * 1.05f;
		parts[w].vy = vy * 1.05f;
		parts[w].tmp = wCharge; // +1 or -1
		parts[w].life = 6;

		sim->kill_part(i);
		return true;
	}

	inline bool TryAbsorbNearbyGluon(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		// Look for a nearby gluon carrying a compatible colour flow.
		for (int rx = -1; rx <= 1; rx++)
		for (int ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry)
				continue;
			int nx = x + rx, ny = y + ry;
			if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
				continue;

			int r = sim->photons[ny][nx];
			int rid, rt;
			if (!DecodePMAP(parts, r, rid, rt))
				continue;
			if (rt != PT_GLUO)
				continue;

			Particle &g = parts[rid];

			if (RNG::Ref().chance(1, 2))
			{
				bool anti = IsAnti(parts[i].type);

				// Gluon carries (colour=a, anticolour=b).
				// Quark with colour=b can absorb and become colour=a.
				// Anti-quark with anticolour=a can absorb and become anticolour=b.
				if (!anti)
				{
					if (parts[i].tmp == g.tmp2)
					{
						parts[i].tmp = g.tmp;
						sim->kill_part(rid);
						return true;
					}
				}
				else
				{
					if (parts[i].tmp == g.tmp)
					{
						parts[i].tmp = g.tmp2;
						sim->kill_part(rid);
						return true;
					}
				}
			}
		}
		return false;
	}

	inline bool TryHadronizeMesonUDS(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		int myType = parts[i].type;
		bool anti = IsAnti(myType);

		// Only u/d/s in the minimal hadron spectrum.
		if (!IsLightAnyQuark(myType))
			return false;

		// Try a few random partner picks to avoid scan-order bias.
		for (int tries = 0; tries < 10; tries++)
		{
			int rx = RNG::Ref().between(-2, 2);
			int ry = RNG::Ref().between(-2, 2);
			if (!rx && !ry)
				continue;
			int nx = x + rx, ny = y + ry;
			if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
				continue;

			int r = sim->photons[ny][nx];
			int rid, rt;
			if (!DecodePMAP(parts, r, rid, rt))
				continue;
			if (rid == i)
				continue;

			// Need opposite sign: quark + antiquark.
			if (anti)
			{
				if (!IsQuark(rt))
					continue;
			}
			else
			{
				if (!IsAntiQuark(rt))
					continue;
			}

			// Colour singlet requirement: colour == anticolour (same integer).
			if (parts[rid].tmp != parts[i].tmp)
				continue;

			// Determine meson species and state
			int qType = anti ? rt : myType;
			int aqType = anti ? myType : rt;

			int outType = 0, outTmp = 0;
			if (!MesonFromPair(qType, aqType, outType, outTmp))
				continue;

			int ni = sim->create_part(-3, x, y, outType);
			if (ni < 0)
				return false;

			Particle &m = parts[ni];
			m.tmp = outTmp;

			// lifetimes tuned for playability
			if (outType == PT_PION)
				m.life = (outTmp == 0) ? 1 : 3;
			else if (outType == PT_KAON)
				m.life = (outTmp == 0 || outTmp == 2) ? 90 : 120;

			m.temp = parts[i].temp;
			m.vx = 0.5f * (parts[i].vx + parts[rid].vx);
			m.vy = 0.5f * (parts[i].vy + parts[rid].vy);

			sim->kill_part(rid);
			sim->kill_part(i);
			return true;
		}
		return false;
	}

	inline bool TryHadronizeBaryonUDS(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		int myType = parts[i].type;
		bool anti = IsAnti(myType);

		if (!IsLightAnyQuark(myType))
			return false;

		// Find two nearby same-sign partners (quarks for baryon, antiquarks for anti-baryon).
		int id1 = -1, id2 = -1;
		int t1 = 0, t2 = 0;

		for (int tries = 0; tries < 18; tries++)
		{
			int rx = RNG::Ref().between(-2, 2);
			int ry = RNG::Ref().between(-2, 2);
			if (!rx && !ry)
				continue;
			int nx = x + rx, ny = y + ry;
			if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
				continue;

			int r = sim->photons[ny][nx];
			int rid, rt;
			if (!DecodePMAP(parts, r, rid, rt))
				continue;
			if (rid == i)
				continue;

			if (anti)
			{
				if (!IsAntiQuark(rt))
					continue;
			}
			else
			{
				if (!IsQuark(rt))
					continue;
			}

			if (id1 < 0)
			{
				id1 = rid;
				t1 = rt;
			}
			else if (rid != id1)
			{
				id2 = rid;
				t2 = rt;
				break;
			}
		}

		if (id1 < 0 || id2 < 0)
			return false;

		// Colour neutrality: three distinct colours/anticolours.
		int c0 = parts[i].tmp;
		int c1 = parts[id1].tmp;
		int c2 = parts[id2].tmp;
		if (!(c0 != c1 && c0 != c2 && c1 != c2))
			return false;

		Flavor f0 = QuarkFlavorFromType(myType);
		Flavor f1 = QuarkFlavorFromType(t1);
		Flavor f2 = QuarkFlavorFromType(t2);

		int outType = BaryonFromLightTriplet(f0, f1, f2, anti);
		if (!outType)
			return false;

		int ni = sim->create_part(-3, x, y, outType);
		if (ni < 0)
			return false;

		Particle &b = parts[ni];
		b.temp = parts[i].temp;
		b.vx = (parts[i].vx + parts[id1].vx + parts[id2].vx) / 3.0f;
		b.vy = (parts[i].vy + parts[id1].vy + parts[id2].vy) / 3.0f;

		// Heavier hadrons move a bit slower visually
		ClampSpeed(b, 0.6f, 5.0f);

		sim->kill_part(id1);
		sim->kill_part(id2);
		sim->kill_part(i);
		return true;
	}

	inline int UpdateQuarkCommon(UPDATE_FUNC_ARGS)
	{
		// Visual band for quarks.
		ClampSpeed(parts[i], 1.5f, 7.0f);

		// Normalise colour.
		if (parts[i].tmp < 0 || parts[i].tmp >= COLOR_COUNT)
			parts[i].tmp = RandomColor();

		// Gluon exchange can fix colour flow.
		TryAbsorbNearbyGluon(sim, i, x, y, parts);

		// Very simplified weak decays for heavy flavours.
		if (TryWeakDecayQuark(sim, i, x, y, parts))
			return 1;

		// Hadronization (light flavours only).
		if (parts[i].life <= 0 || RNG::Ref().chance(1, 2))
		{
			if (TryHadronizeMesonUDS(sim, i, x, y, parts))
				return 1;
			if (TryHadronizeBaryonUDS(sim, i, x, y, parts))
				return 1;
		}

		// Confinement timer expired: if still free, dump to gluon and disappear.
		if (parts[i].life <= 0)
		{
			int gi = sim->create_part(-3, x, y, PT_GLUO);
			if (gi >= 0)
			{
				parts[gi].temp = parts[i].temp;
				parts[gi].vx = parts[i].vx;
				parts[gi].vy = parts[i].vy;
				RandomizeGluonColourPair(parts[gi]);
				parts[gi].life = 20;
			}
			sim->kill_part(i);
			return 1;
		}

		return 0;
	}

	// Common "quark colour" graphics: uses FIRE glow, based on tmp.
	inline int GraphicsQuarkColour(GRAPHICS_FUNC_ARGS)
	{
		*firea = 40;
		if (cpart->tmp == COLOR_RED)
		{
			*firer = 255; *fireg = 80;  *fireb = 80;
		}
		else if (cpart->tmp == COLOR_GREEN)
		{
			*firer = 80;  *fireg = 255; *fireb = 80;
		}
		else
		{
			*firer = 80;  *fireg = 80;  *fireb = 255;
		}
		*pixel_mode |= FIRE_BLEND;
		return 1;
	}
}
