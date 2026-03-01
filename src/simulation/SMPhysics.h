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

	// Forward declarations for helpers defined later in this header.
	inline int DefaultLifeTicks(int type, int tmp = 0, int tmp2 = 0);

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
	// Common quark update (u/d/s confinement + simplified weak decays for s/c/b/t)
	//
	// This is NOT a full electroweak simulation. The goal is:
	// - plausible charge flow (W+ / W-)
	// - CKM-like weighted flavour transitions
	// - stable, fast gameplay
	// -------------------------------------------------------------------------
	inline float CKM2(Flavor up, Flavor down)
	{
		// Approximate |V_ij|^2 (rough PDG-ish values, rounded).
		// Rows: (u,c,t) ; Cols: (d,s,b)
		static constexpr float m[3][3] = {
			{ 0.949f, 0.0506f, 0.00001f },
			{ 0.0500f, 0.9470f, 0.0017f  },
			{ 0.00008f, 0.0016f, 0.9980f }
		};
		auto upi = (up == FLAV_U) ? 0 : (up == FLAV_C) ? 1 : 2;
		auto dni = (down == FLAV_D) ? 0 : (down == FLAV_S) ? 1 : 2;
		return m[upi][dni];
	}

	inline float QuarkMassProxy(Flavor f)
	{
		// Only used to disallow "heavier daughter" choices.
		switch (f)
		{
		case FLAV_U: return 2.2f;
		case FLAV_D: return 4.7f;
		case FLAV_S: return 95.0f;
		case FLAV_C: return 1270.0f;
		case FLAV_B: return 4180.0f;
		case FLAV_T: return 173000.0f;
		default: return 0.0f;
		}
	}

	inline bool TryWeakDecayQuark(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		int t = parts[i].type;
		bool anti = IsAnti(t);
		Flavor f = QuarkFlavorFromType(t);

		// Rough per-tick decay chances (gameplay tuned; NOT physical timescales).
		// Make heavy flavours decay on-screen but not instantly.
		int denom = 0;
		switch (f)
		{
		case FLAV_T: denom = 3; break;
		case FLAV_B: denom = 80; break;
		case FLAV_C: denom = 110; break;
		case FLAV_S: denom = 900; break;
		default:
			return false; // u/d effectively stable here
		}

		if (!RNG::Ref().chance(1, denom))
			return false;

		float temp = parts[i].temp;
		float vx = parts[i].vx;
		float vy = parts[i].vy;

		// Choose daughter quark flavour (CKM-weighted) + W charge.
		struct Opt { int outType; float w; };
		Opt opts[6];
		int nopt = 0;

		auto addOpt = [&](Flavor outF, float w) {
			int outT = TypeFromFlavor(outF, anti);
			if (outT)
			{
				opts[nopt++] = { outT, w };
			}
		};

		// kinematic-ish constraint: do not pick heavier daughters
		float mIn = QuarkMassProxy(f);

		int wCharge = 0;
		if (!anti)
		{
			// quark
			if (f == FLAV_T || f == FLAV_C)
			{
				// up-type -> down-type + W+
				wCharge = +1;
				Flavor up = f;
				for (Flavor down : { FLAV_D, FLAV_S, FLAV_B })
				{
					if (QuarkMassProxy(down) > mIn)
						continue;
					addOpt(down, CKM2(up, down));
				}
			}
			else if (f == FLAV_B || f == FLAV_S)
			{
				// down-type -> up-type + W-
				wCharge = -1;
				Flavor down = f;
				for (Flavor up : { FLAV_U, FLAV_C, FLAV_T })
				{
					if (QuarkMassProxy(up) > mIn)
						continue;
					addOpt(up, CKM2(up, down));
				}
			}
		}
		else
		{
			// antiquark (charge-conjugate)
			if (f == FLAV_T || f == FLAV_C)
			{
				// anti-up -> anti-down + W-
				wCharge = -1;
				Flavor up = f;
				for (Flavor down : { FLAV_D, FLAV_S, FLAV_B })
				{
					if (QuarkMassProxy(down) > mIn)
						continue;
					addOpt(down, CKM2(up, down));
				}
			}
			else if (f == FLAV_B || f == FLAV_S)
			{
				// anti-down -> anti-up + W+
				wCharge = +1;
				Flavor down = f;
				for (Flavor up : { FLAV_U, FLAV_C, FLAV_T })
				{
					if (QuarkMassProxy(up) > mIn)
						continue;
					addOpt(up, CKM2(up, down));
				}
			}
		}

		if (nopt <= 0 || !wCharge)
			return false;

		// pick weighted
		float sum = 0.0f;
		for (int k = 0; k < nopt; k++)
			sum += opts[k].w;
		if (sum <= 0.0f)
			return false;
		float r = RNG::Ref().uniform01() * sum;
		int pick = 0;
		for (; pick < nopt; pick++)
		{
			r -= opts[pick].w;
			if (r <= 0.0f)
				break;
		}
		if (pick >= nopt)
			pick = nopt - 1;

		int outQuarkType = opts[pick].outType;
		if (!outQuarkType)
			return false;

		// Spawn daughter quark and W boson.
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
		parts[w].life = DefaultLifeTicks(PT_WBOS, wCharge, 0);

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

			// lifetimes tuned for playability (central helper)
			if (outType == PT_PION)
			{
				m.tmp2 = 0;
				m.life = DefaultLifeTicks(PT_PION, m.tmp, 0);
			}
			else if (outType == PT_KAON)
			{
				if (m.tmp == 0 || m.tmp == 2)
				{
					// Neutral kaons are produced as a KS/KL mixture. Prefer KS for stability.
					m.tmp2 = RNG::Ref().chance(3, 4) ? 0 : 1;
					m.tmp3 = 0;
				}
				else
				{
					m.tmp2 = 0;
					m.tmp3 = 0;
				}
				m.life = DefaultLifeTicks(PT_KAON, m.tmp, m.tmp2);
			}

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
		// Heavy quarks are treated differently: they should decay weakly rather than
		// turning into a free gluon if they didn't find a hadron in time.
		if (parts[i].life <= 0)
		{
			if (IsLightAnyQuark(parts[i].type))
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
			else
			{
				// Keep heavy quarks around; they will eventually decay via TryWeakDecayQuark.
				parts[i].life = 30;
			}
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

	// -------------------------------------------------------------------------
	// "PDG-ish" properties + quantum-number bookkeeping
	// -------------------------------------------------------------------------
	struct QuantumNumbers
	{
		int Q3;   // electric charge * 3
		int B3;   // baryon number * 3
		int Le;   // electron lepton number
		int Lmu;  // muon lepton number
		int Ltau; // tau lepton number
	};

	inline QuantumNumbers QN(int Q3, int B3, int Le, int Lmu, int Ltau)
	{
		QuantumNumbers q{ Q3, B3, Le, Lmu, Ltau };
		return q;
	}

	inline QuantumNumbers AddQN(const QuantumNumbers &a, const QuantumNumbers &b)
	{
		return QN(a.Q3 + b.Q3, a.B3 + b.B3, a.Le + b.Le, a.Lmu + b.Lmu, a.Ltau + b.Ltau);
	}

	inline bool EqualQN(const QuantumNumbers &a, const QuantumNumbers &b)
	{
		return a.Q3 == b.Q3 && a.B3 == b.B3 && a.Le == b.Le && a.Lmu == b.Lmu && a.Ltau == b.Ltau;
	}

	inline int ClampInt(int v, int lo, int hi)
	{
		return (v < lo) ? lo : (v > hi) ? hi : v;
	}

	inline float MassMeV(int type, int tmp = 0, int tmp2 = 0)
	{
		switch (type)
		{
		case PT_PHOT: return 0.0f;
		case PT_GLUO: return 0.0f;
		case PT_GLBL: return 1500.0f;

		case PT_UQRK: case PT_AUQR: return 2.2f;
		case PT_DQRK: case PT_ADQR: return 4.7f;
		case PT_SQRK: case PT_ASQR: return 95.0f;
		case PT_CQRK: case PT_ACQR: return 1270.0f;
		case PT_BQRK: case PT_ABQR: return 4180.0f;
		case PT_TQRK: case PT_ATQR: return 173000.0f;

		case PT_ELEC: return 0.511f;
		case PT_POSI: return 0.511f;
		case PT_MUON: return 105.7f;
		case PT_TAU:  return 1777.0f;

		case PT_NUE: case PT_NUMU: case PT_NUTA: return 0.0f;

		case PT_PION:
			return (tmp == 0) ? 135.0f : 139.6f;
		case PT_KAON:
			// tmp2 encodes KS/KL only for neutral.
			return (tmp == 0 || tmp == 2) ? 497.6f : 493.7f;

		case PT_HPRT: return 938.3f;
		case PT_APRT: return 938.3f;
		case PT_NTRN: return 939.6f;
		case PT_ANTR: return 939.6f;
		case PT_LAMB: return 1115.7f;
		case PT_ALMB: return 1115.7f;

		case PT_WBOS: return 80379.0f;
		case PT_ZBOS: return 91188.0f;
		case PT_HIGS: return 125090.0f;
		default:
			return 0.0f;
		}
	}

	inline int DefaultLifeTicks(int type, int tmp, int tmp2)
	{
		switch (type)
		{
		case PT_PION:
			return (tmp == 0) ? 1 : 3;
		case PT_MUON:
			return 220;
		case PT_TAU:
			return 60;
		case PT_NUE: case PT_NUMU: case PT_NUTA:
			return 600;
		case PT_NTRN:
			return 53000;
		case PT_ANTR:
			return 53000;
		case PT_GLUO:
			return 20;
		case PT_GLBL:
			return 40;
		case PT_LAMB:
			return 1200;
		case PT_ALMB:
			return 1200;
		case PT_KAON:
			if (tmp == 0 || tmp == 2)
				return (tmp2 == 0) ? 45 : 220; // KS vs KL
			return 120; // charged
		case PT_WBOS:
			return 6;
		case PT_ZBOS:
			return 6;
		case PT_HIGS:
			return 6;
		default:
			return 0;
		}
	}

	inline QuantumNumbers GetQN(int type, const Particle &p)
	{
		// Note: tmp is frequently used to encode charge or particle/antiparticle.
		switch (type)
		{
		// leptons
		case PT_ELEC: return QN(-3, 0, +1, 0, 0);
		case PT_POSI: return QN(+3, 0, -1, 0, 0);
		case PT_MUON: return (p.tmp >= 0) ? QN(+3, 0, 0, -1, 0) : QN(-3, 0, 0, +1, 0);
		case PT_TAU:  return (p.tmp >= 0) ? QN(+3, 0, 0, 0, -1) : QN(-3, 0, 0, 0, +1);

		case PT_NUE:  return (p.tmp ? QN(0, 0, -1, 0, 0) : QN(0, 0, +1, 0, 0));
		case PT_NUMU: return (p.tmp ? QN(0, 0, 0, -1, 0) : QN(0, 0, 0, +1, 0));
		case PT_NUTA: return (p.tmp ? QN(0, 0, 0, 0, -1) : QN(0, 0, 0, 0, +1));

		// gauge/Higgs
		case PT_PHOT: return QN(0, 0, 0, 0, 0);
		case PT_GLUO: return QN(0, 0, 0, 0, 0);
		case PT_GLBL: return QN(0, 0, 0, 0, 0);
		case PT_WBOS: return (p.tmp >= 0) ? QN(+3, 0, 0, 0, 0) : QN(-3, 0, 0, 0, 0);
		case PT_ZBOS: return QN(0, 0, 0, 0, 0);
		case PT_HIGS: return QN(0, 0, 0, 0, 0);

		// hadrons
		case PT_HPRT: return QN(+3, +3, 0, 0, 0);
		case PT_APRT: return QN(-3, -3, 0, 0, 0);
		case PT_NTRN: return QN(0, +3, 0, 0, 0);
		case PT_ANTR: return QN(0, -3, 0, 0, 0);
		case PT_LAMB: return QN(0, +3, 0, 0, 0);
		case PT_ALMB: return QN(0, -3, 0, 0, 0);

		case PT_PION:
			// tmp = charge in {-1,0,+1}
			return QN(3 * ClampInt(p.tmp, -1, +1), 0, 0, 0, 0);
		case PT_KAON:
			// tmp = -1,0,+1,2 (K0bar)
			if (p.tmp == 1) return QN(+3, 0, 0, 0, 0);
			if (p.tmp == -1) return QN(-3, 0, 0, 0, 0);
			return QN(0, 0, 0, 0, 0);

		// quarks (store baryon number in thirds)
		case PT_UQRK: return QN(+2, +1, 0, 0, 0);
		case PT_DQRK: return QN(-1, +1, 0, 0, 0);
		case PT_SQRK: return QN(-1, +1, 0, 0, 0);
		case PT_CQRK: return QN(+2, +1, 0, 0, 0);
		case PT_BQRK: return QN(-1, +1, 0, 0, 0);
		case PT_TQRK: return QN(+2, +1, 0, 0, 0);

		case PT_AUQR: return QN(-2, -1, 0, 0, 0);
		case PT_ADQR: return QN(+1, -1, 0, 0, 0);
		case PT_ASQR: return QN(+1, -1, 0, 0, 0);
		case PT_ACQR: return QN(-2, -1, 0, 0, 0);
		case PT_ABQR: return QN(+1, -1, 0, 0, 0);
		case PT_ATQR: return QN(-2, -1, 0, 0, 0);

		default:
			return QN(0, 0, 0, 0, 0);
		}
	}

	inline bool CheckConservation(const Particle &parent, int parentType, const Particle *parts, const int *kids, int nk)
	{
		QuantumNumbers sum = QN(0, 0, 0, 0, 0);
		for (int k = 0; k < nk; k++)
		{
			int id = kids[k];
			if (id < 0)
				continue;
			sum = AddQN(sum, GetQN(parts[id].type, parts[id]));
		}
		return EqualQN(sum, GetQN(parentType, parent));
	}

	// -------------------------------------------------------------------------
	// Fast decay engine (centralized)
	// -------------------------------------------------------------------------
	struct DaughterSpec
	{
		int type;
		int tmp;
		int tmp2;
		int life;
		float speed;
	};

	inline float SuggestedSpeed(int type)
	{
		// Cheap mapping: lighter particles tend to be faster.
		float m = MassMeV(type);
		float v = 10.0f / (1.0f + m / 800.0f);
		if (v < 0.6f) v = 0.6f;
		if (v > 12.0f) v = 12.0f;
		return v;
	}

	inline bool SpawnAllOrRollback(Simulation *sim, Particle *parts, int x, int y, float temp, float basevx, float basevy,
		const DaughterSpec *ds, int nd, int *outIds)
	{
		for (int k = 0; k < nd; k++)
			outIds[k] = -1;

		for (int k = 0; k < nd; k++)
		{
			int id = sim->create_part(-3, x, y, ds[k].type);
			if (id < 0)
			{
				// rollback
				for (int j = 0; j < k; j++)
					if (outIds[j] >= 0)
						sim->kill_part(outIds[j]);
				return false;
			}

			outIds[k] = id;
			Particle &p = parts[id];
			p.temp = temp;
			if (ds[k].life >= 0)
				p.life = ds[k].life;
			p.tmp = ds[k].tmp;
			p.tmp2 = ds[k].tmp2;

			// random direction
			float a = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
			float sp = (ds[k].speed > 0.0f) ? ds[k].speed : SuggestedSpeed(ds[k].type);
			p.vx = basevx + sp * cosf(a);
			p.vy = basevy + sp * sinf(a);
		}
		return true;
	}

	inline bool SpawnTwoBodyBackToBack(Simulation *sim, Particle *parts, int x, int y, float temp, float basevx, float basevy,
		int typeA, int tmpA, int tmp2A, int lifeA,
		int typeB, int tmpB, int tmp2B, int lifeB,
		float speed)
	{
		int a = sim->create_part(-3, x, y, typeA);
		int b = sim->create_part(-3, x, y, typeB);
		if (a < 0 || b < 0)
		{
			if (a >= 0) sim->kill_part(a);
			if (b >= 0) sim->kill_part(b);
			return false;
		}

		float ang = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
		float vx = speed * cosf(ang);
		float vy = speed * sinf(ang);

		Particle &pa = parts[a];
		pa.temp = temp;
		pa.vx = basevx + vx;
		pa.vy = basevy + vy;
		pa.tmp = tmpA;
		pa.tmp2 = tmp2A;
		if (lifeA >= 0) pa.life = lifeA;

		Particle &pb = parts[b];
		pb.temp = temp;
		pb.vx = basevx - vx;
		pb.vy = basevy - vy;
		pb.tmp = tmpB;
		pb.tmp2 = tmp2B;
		if (lifeB >= 0) pb.life = lifeB;

		return true;
	}

	inline bool DecayPion(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		int q = ClampInt(parent.tmp, -1, +1);
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		if (q == 0)
		{
			// pi0 -> gamma gamma
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx, basevy,
				PT_PHOT, 0, 0, 80,
				PT_PHOT, 0, 0, 80,
				7.0f);
			if (!ok)
				return false;
			sim->kill_part(i);
			return true;
		}

		// pi+ -> mu+ + nu_mu ; pi- -> mu- + anti-nu_mu
		int muTmp = (q > 0) ? +1 : -1;
		int nuTmp = (q > 0) ? 0 : 1;

		bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx, basevy,
			PT_MUON, muTmp, 0, DefaultLifeTicks(PT_MUON, muTmp, 0),
			PT_NUMU, nuTmp, 0, DefaultLifeTicks(PT_NUMU, nuTmp, 0),
			4.0f);
		if (!ok)
			return false;

		sim->kill_part(i);
		return true;
	}

	inline bool DecayMuon(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		int q = (parent.tmp >= 0) ? +1 : -1; // +1 = mu+, -1 = mu-
		float temp = parent.temp;

		// mu- -> e- + anti-nu_e + nu_mu
		// mu+ -> e+ + nu_e + anti-nu_mu
		DaughterSpec ds[3];
		if (q < 0)
		{
			ds[0] = { PT_ELEC, 0, 0, 680, 4.0f };
			ds[1] = { PT_NUE,  1, 0, DefaultLifeTicks(PT_NUE, 1, 0), 8.0f };
			ds[2] = { PT_NUMU, 0, 0, DefaultLifeTicks(PT_NUMU, 0, 0), 7.0f };
		}
		else
		{
			ds[0] = { PT_POSI, 0, 0, 680, 4.0f };
			ds[1] = { PT_NUE,  0, 0, DefaultLifeTicks(PT_NUE, 0, 0), 8.0f };
			ds[2] = { PT_NUMU, 1, 0, DefaultLifeTicks(PT_NUMU, 1, 0), 7.0f };
		}

		int kids[3];
		if (!SpawnAllOrRollback(sim, parts, x, y, temp, parent.vx * 0.4f, parent.vy * 0.4f, ds, 3, kids))
			return false;

		// optional conservation check in debug builds
		(void)CheckConservation(parent, PT_MUON, parts, kids, 3);

		sim->kill_part(i);
		return true;
	}

	inline bool DecayTau(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		int q = (parent.tmp >= 0) ? +1 : -1;
		float temp = parent.temp;

		// Approximate branching:
		// 18% -> e nu nu
		// 17% -> mu nu nu
		// 65% -> hadrons (pions) + nu_tau
		int roll = RNG::Ref().between(1, 100);

		if (roll <= 18)
		{
			DaughterSpec ds[3];
			if (q < 0)
			{
				ds[0] = { PT_ELEC, 0, 0, 680, 4.5f };
				ds[1] = { PT_NUE,  1, 0, DefaultLifeTicks(PT_NUE, 1, 0), 8.0f };
				ds[2] = { PT_NUTA, 0, 0, DefaultLifeTicks(PT_NUTA, 0, 0), 7.5f };
			}
			else
			{
				ds[0] = { PT_POSI, 0, 0, 680, 4.5f };
				ds[1] = { PT_NUE,  0, 0, DefaultLifeTicks(PT_NUE, 0, 0), 8.0f };
				ds[2] = { PT_NUTA, 1, 0, DefaultLifeTicks(PT_NUTA, 1, 0), 7.5f };
			}
			int kids[3];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, parent.vx * 0.3f, parent.vy * 0.3f, ds, 3, kids))
				return false;
			sim->kill_part(i);
			return true;
		}
		else if (roll <= 35)
		{
			DaughterSpec ds[3];
			if (q < 0)
			{
				ds[0] = { PT_MUON, -1, 0, DefaultLifeTicks(PT_MUON, -1, 0), 3.5f };
				ds[1] = { PT_NUMU, 1, 0, DefaultLifeTicks(PT_NUMU, 1, 0), 8.0f };
				ds[2] = { PT_NUTA, 0, 0, DefaultLifeTicks(PT_NUTA, 0, 0), 7.5f };
			}
			else
			{
				ds[0] = { PT_MUON, +1, 0, DefaultLifeTicks(PT_MUON, +1, 0), 3.5f };
				ds[1] = { PT_NUMU, 0, 0, DefaultLifeTicks(PT_NUMU, 0, 0), 8.0f };
				ds[2] = { PT_NUTA, 1, 0, DefaultLifeTicks(PT_NUTA, 1, 0), 7.5f };
			}
			int kids[3];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, parent.vx * 0.3f, parent.vy * 0.3f, ds, 3, kids))
				return false;
			sim->kill_part(i);
			return true;
		}

		// hadronic
		// simplest: tau -> pion +/- (maybe + pi0) + nu_tau
		bool withPi0 = RNG::Ref().chance(1, 2);
		if (!withPi0)
		{
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, parent.vx * 0.3f, parent.vy * 0.3f,
				PT_PION, (q < 0) ? -1 : +1, 0, DefaultLifeTicks(PT_PION, (q < 0) ? -1 : +1, 0),
				PT_NUTA, (q < 0) ? 0 : 1, 0, DefaultLifeTicks(PT_NUTA, (q < 0) ? 0 : 1, 0),
				4.0f);
			if (!ok)
				return false;
			sim->kill_part(i);
			return true;
		}
		else
		{
			DaughterSpec ds[3];
			ds[0] = { PT_PION, (q < 0) ? -1 : +1, 0, DefaultLifeTicks(PT_PION, (q < 0) ? -1 : +1, 0), 3.5f };
			ds[1] = { PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0), 3.0f };
			ds[2] = { PT_NUTA, (q < 0) ? 0 : 1, 0, DefaultLifeTicks(PT_NUTA, (q < 0) ? 0 : 1, 0), 7.5f };
			int kids[3];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, parent.vx * 0.3f, parent.vy * 0.3f, ds, 3, kids))
				return false;
			sim->kill_part(i);
			return true;
		}
	}

	inline bool DecayNeutron(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;

		// n -> p + e- + anti-nu_e
		DaughterSpec ds[3] = {
			{ PT_HPRT, 0, 0, 0, 1.2f },
			{ PT_ELEC, 0, 0, 680, 3.0f },
			{ PT_NUE,  1, 0, DefaultLifeTicks(PT_NUE, 1, 0), 7.0f }
		};
		int kids[3];
		if (!SpawnAllOrRollback(sim, parts, x, y, temp, parent.vx * 0.4f, parent.vy * 0.4f, ds, 3, kids))
			return false;

		sim->kill_part(i);
		return true;
	}

	inline bool DecayAntiNeutron(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;

		// nbar -> pbar + e+ + nu_e
		DaughterSpec ds[3] = {
			{ PT_APRT, 0, 0, 0, 1.2f },
			{ PT_POSI, 0, 0, 680, 3.0f },
			{ PT_NUE,  0, 0, DefaultLifeTicks(PT_NUE, 0, 0), 7.0f }
		};
		int kids[3];
		if (!SpawnAllOrRollback(sim, parts, x, y, temp, parent.vx * 0.4f, parent.vy * 0.4f, ds, 3, kids))
			return false;

		sim->kill_part(i);
		return true;
	}

	inline bool DecayGlueball(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		bool charged = RNG::Ref().chance(1, 2);
		if (charged)
		{
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.3f, basevy * 0.3f,
				PT_PION, +1, 0, DefaultLifeTicks(PT_PION, +1, 0),
				PT_PION, -1, 0, DefaultLifeTicks(PT_PION, -1, 0),
				3.0f);
			if (!ok)
				return false;
		}
		else
		{
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.3f, basevy * 0.3f,
				PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0),
				PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0),
				3.0f);
			if (!ok)
				return false;
		}

		sim->kill_part(i);
		return true;
	}

	inline bool DecayKaon(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		int st = parent.tmp;
		// charged
		if (st == 1 || st == -1)
		{
			// Rough branching: 65% -> mu nu, 35% -> pi pi0
			if (RNG::Ref().chance(65, 100))
			{
				int muTmp = (st == 1) ? +1 : -1;
				int nuTmp = (st == 1) ? 0 : 1; // K+ -> nu_mu, K- -> anti-nu_mu
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.3f, basevy * 0.3f,
					PT_MUON, muTmp, 0, DefaultLifeTicks(PT_MUON, muTmp, 0),
					PT_NUMU, nuTmp, 0, DefaultLifeTicks(PT_NUMU, nuTmp, 0),
					3.5f);
				if (!ok)
					return false;
				sim->kill_part(i);
				return true;
			}
			else
			{
				DaughterSpec ds[2] = {
					{ PT_PION, (st == 1) ? +1 : -1, 0, DefaultLifeTicks(PT_PION, (st == 1) ? +1 : -1, 0), 3.0f },
					{ PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0), 3.0f }
				};
				int kids[2];
				if (!SpawnAllOrRollback(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f, ds, 2, kids))
					return false;
				sim->kill_part(i);
				return true;
			}
		}

		// neutral: tmp2=0 KS (2-body), tmp2=1 KL (3-body)
		int comp = (parent.tmp2 == 1) ? 1 : 0;
		if (comp == 0)
		{
			// KS -> 2 pions
			if (RNG::Ref().chance(2, 3))
			{
				// pi+ pi-
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					PT_PION, +1, 0, DefaultLifeTicks(PT_PION, +1, 0),
					PT_PION, -1, 0, DefaultLifeTicks(PT_PION, -1, 0),
					3.0f);
				if (!ok)
					return false;
			}
			else
			{
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0),
					PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0),
					3.0f);
				if (!ok)
					return false;
			}
			sim->kill_part(i);
			return true;
		}
		else
		{
			// KL -> 3 pions (very simplified)
			DaughterSpec ds[3] = {
				{ PT_PION, +1, 0, DefaultLifeTicks(PT_PION, +1, 0), 2.8f },
				{ PT_PION, -1, 0, DefaultLifeTicks(PT_PION, -1, 0), 2.8f },
				{ PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0), 2.4f }
			};
			int kids[3];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, basevx * 0.15f, basevy * 0.15f, ds, 3, kids))
				return false;
			sim->kill_part(i);
			return true;
		}
	}

	inline bool DecayLambda(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		// Rough branching:
		// 64% -> p + pi-
		// 36% -> n + pi0
		if (RNG::Ref().chance(64, 100))
		{
			DaughterSpec ds[2] = {
				{ PT_HPRT, 0, 0, 0, 1.5f },
				{ PT_PION, -1, 0, DefaultLifeTicks(PT_PION, -1, 0), 2.8f }
			};
			int kids[2];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f, ds, 2, kids))
				return false;
			sim->kill_part(i);
			return true;
		}
		else
		{
			DaughterSpec ds[2] = {
				{ PT_NTRN, 0, 0, 6000, 1.5f },
				{ PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0), 2.8f }
			};
			int kids[2];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f, ds, 2, kids))
				return false;
			sim->kill_part(i);
			return true;
		}
	}

	inline bool DecayAntiLambda(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		if (RNG::Ref().chance(64, 100))
		{
			DaughterSpec ds[2] = {
				{ PT_APRT, 0, 0, 0, 1.5f },
				{ PT_PION, +1, 0, DefaultLifeTicks(PT_PION, +1, 0), 2.8f }
			};
			int kids[2];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f, ds, 2, kids))
				return false;
			sim->kill_part(i);
			return true;
		}
		else
		{
			DaughterSpec ds[2] = {
				{ PT_ANTR, 0, 0, 6000, 1.5f },
				{ PT_PION, 0, 0, DefaultLifeTicks(PT_PION, 0, 0), 2.8f }
			};
			int kids[2];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f, ds, 2, kids))
				return false;
			sim->kill_part(i);
			return true;
		}
	}

	inline bool DecayW(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		int q = (parent.tmp >= 0) ? +1 : -1; // W+ or W-
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		// Approx branching (very rough): 33% leptonic, 67% hadronic.
		bool leptonic = RNG::Ref().chance(33, 100);
		if (leptonic)
		{
			// Choose lepton family roughly equally.
			int fam = RNG::Ref().between(0, 2); // 0=e, 1=mu, 2=tau
			if (fam == 0)
			{
				// W+ -> e+ nu_e ; W- -> e- anti-nu_e
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					(q > 0) ? PT_POSI : PT_ELEC, 0, 0, 680,
					PT_NUE, (q > 0) ? 0 : 1, 0, DefaultLifeTicks(PT_NUE, (q > 0) ? 0 : 1, 0),
					5.0f);
				if (!ok)
					return false;
			}
			else if (fam == 1)
			{
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					PT_MUON, (q > 0) ? +1 : -1, 0, DefaultLifeTicks(PT_MUON, (q > 0) ? +1 : -1, 0),
					PT_NUMU, (q > 0) ? 0 : 1, 0, DefaultLifeTicks(PT_NUMU, (q > 0) ? 0 : 1, 0),
					5.0f);
				if (!ok)
					return false;
			}
			else
			{
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					PT_TAU, (q > 0) ? +1 : -1, 0, DefaultLifeTicks(PT_TAU, (q > 0) ? +1 : -1, 0),
					PT_NUTA, (q > 0) ? 0 : 1, 0, DefaultLifeTicks(PT_NUTA, (q > 0) ? 0 : 1, 0),
					5.0f);
				if (!ok)
					return false;
			}

			sim->kill_part(i);
			return true;
		}

		// Hadronic: pick (up, anti-down) for W+ or (anti-up, down) for W-.
		struct Pair { Flavor up; Flavor down; float w; };
		Pair pairs[6] = {
			{ FLAV_U, FLAV_D, CKM2(FLAV_U, FLAV_D) },
			{ FLAV_U, FLAV_S, CKM2(FLAV_U, FLAV_S) },
			{ FLAV_U, FLAV_B, CKM2(FLAV_U, FLAV_B) },
			{ FLAV_C, FLAV_D, CKM2(FLAV_C, FLAV_D) },
			{ FLAV_C, FLAV_S, CKM2(FLAV_C, FLAV_S) },
			{ FLAV_C, FLAV_B, CKM2(FLAV_C, FLAV_B) },
		};
		float sum = 0.0f;
		for (auto &p : pairs) sum += p.w;
		float r = RNG::Ref().uniform01() * sum;
		int pick = 0;
		for (; pick < 6; pick++)
		{
			r -= pairs[pick].w;
			if (r <= 0.0f)
				break;
		}
		if (pick >= 6) pick = 5;

		int col = RandomColor();
		int tA = 0;
		int tB = 0;
		if (q > 0)
		{
			// W+ -> up + anti-down
			tA = TypeFromFlavor(pairs[pick].up, false);
			tB = TypeFromFlavor(pairs[pick].down, true);
		}
		else
		{
			// W- -> anti-up + down
			tA = TypeFromFlavor(pairs[pick].up, true);
			tB = TypeFromFlavor(pairs[pick].down, false);
		}

		if (!tA || !tB)
			return false;

		bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
			tA, col, 0, 30,
			tB, col, 0, 30,
			5.5f);
		if (!ok)
			return false;

		sim->kill_part(i);
		return true;
	}

	inline bool DecayZ(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		// Rough: 20% neutrinos, 10% charged leptons, 70% quarks.
		int roll = RNG::Ref().between(1, 100);
		if (roll <= 20)
		{
			int fam = RNG::Ref().between(0, 2);
			int nuType = (fam == 0) ? PT_NUE : (fam == 1) ? PT_NUMU : PT_NUTA;
			// Z -> nu + anti-nu
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
				nuType, 0, 0, DefaultLifeTicks(nuType, 0, 0),
				nuType, 1, 0, DefaultLifeTicks(nuType, 1, 0),
				6.0f);
			if (!ok)
				return false;
			sim->kill_part(i);
			return true;
		}
		else if (roll <= 30)
		{
			int fam = RNG::Ref().between(0, 2);
			if (fam == 0)
			{
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					PT_ELEC, 0, 0, 680,
					PT_POSI, 0, 0, 680,
					5.5f);
				if (!ok) return false;
			}
			else if (fam == 1)
			{
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					PT_MUON, -1, 0, DefaultLifeTicks(PT_MUON, -1, 0),
					PT_MUON, +1, 0, DefaultLifeTicks(PT_MUON, +1, 0),
					5.0f);
				if (!ok) return false;
			}
			else
			{
				bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
					PT_TAU, -1, 0, DefaultLifeTicks(PT_TAU, -1, 0),
					PT_TAU, +1, 0, DefaultLifeTicks(PT_TAU, +1, 0),
					4.5f);
				if (!ok) return false;
			}
			sim->kill_part(i);
			return true;
		}

		// quarks
		Flavor choices[5] = { FLAV_U, FLAV_D, FLAV_S, FLAV_C, FLAV_B };
		int pick = RNG::Ref().between(0, 4);
		Flavor f = choices[pick];
		int col = RandomColor();
		int qt = TypeFromFlavor(f, false);
		int aq = TypeFromFlavor(f, true);
		if (!qt || !aq)
			return false;

		bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.2f, basevy * 0.2f,
			qt, col, 0, 30,
			aq, col, 0, 30,
			6.0f);
		if (!ok)
			return false;

		sim->kill_part(i);
		return true;
	}

	inline bool DecayHiggs(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		Particle parent = parts[i];
		float temp = parent.temp;
		float basevx = parent.vx;
		float basevy = parent.vy;

		// Very rough branching table for gameplay.
		// Weights roughly follow H(125) but simplified.
		// bb:58, WW:21, gg:8, tau:6, cc:3, ZZ:3, gamgam:1
		int roll = RNG::Ref().between(1, 100);

		if (roll <= 58)
		{
			int col = RandomColor();
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.1f, basevy * 0.1f,
				PT_BQRK, col, 0, 30,
				PT_ABQR, col, 0, 30,
				4.0f);
			if (!ok) return false;
		}
		else if (roll <= 79)
		{
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.1f, basevy * 0.1f,
				PT_WBOS, +1, 0, DefaultLifeTicks(PT_WBOS, +1, 0),
				PT_WBOS, -1, 0, DefaultLifeTicks(PT_WBOS, -1, 0),
				4.0f);
			if (!ok) return false;
		}
		else if (roll <= 87)
		{
			// gg
			DaughterSpec ds[2] = {
				{ PT_GLUO, 0, 0, DefaultLifeTicks(PT_GLUO, 0, 0), 4.5f },
				{ PT_GLUO, 0, 0, DefaultLifeTicks(PT_GLUO, 0, 0), 4.5f }
			};
			int kids[2];
			if (!SpawnAllOrRollback(sim, parts, x, y, temp, basevx * 0.1f, basevy * 0.1f, ds, 2, kids))
				return false;
			// give colour pairs
			RandomizeGluonColourPair(parts[kids[0]]);
			RandomizeGluonColourPair(parts[kids[1]]);
		}
		else if (roll <= 93)
		{
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.1f, basevy * 0.1f,
				PT_TAU, -1, 0, DefaultLifeTicks(PT_TAU, -1, 0),
				PT_TAU, +1, 0, DefaultLifeTicks(PT_TAU, +1, 0),
				3.5f);
			if (!ok) return false;
		}
		else if (roll <= 96)
		{
			int col = RandomColor();
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.1f, basevy * 0.1f,
				PT_CQRK, col, 0, 30,
				PT_ACQR, col, 0, 30,
				4.0f);
			if (!ok) return false;
		}
		else if (roll <= 99)
		{
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.1f, basevy * 0.1f,
				PT_ZBOS, 0, 0, DefaultLifeTicks(PT_ZBOS, 0, 0),
				PT_ZBOS, 0, 0, DefaultLifeTicks(PT_ZBOS, 0, 0),
				4.0f);
			if (!ok) return false;
		}
		else
		{
			bool ok = SpawnTwoBodyBackToBack(sim, parts, x, y, temp, basevx * 0.1f, basevy * 0.1f,
				PT_PHOT, 0, 0, 80,
				PT_PHOT, 0, 0, 80,
				7.0f);
			if (!ok) return false;
		}

		sim->kill_part(i);
		return true;
	}

	inline bool TryDecay(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		int t = parts[i].type;
		// only decay when life counter is finished (most of these use PROP_LIFE_DEC)
		if (parts[i].life > 0)
			return false;

		switch (t)
		{
		case PT_PION: return DecayPion(sim, i, x, y, parts);
		case PT_MUON: return DecayMuon(sim, i, x, y, parts);
		case PT_TAU:  return DecayTau(sim, i, x, y, parts);
		case PT_NTRN: return DecayNeutron(sim, i, x, y, parts);
		case PT_ANTR: return DecayAntiNeutron(sim, i, x, y, parts);
		case PT_GLBL: return DecayGlueball(sim, i, x, y, parts);
		case PT_KAON: return DecayKaon(sim, i, x, y, parts);
		case PT_LAMB: return DecayLambda(sim, i, x, y, parts);
		case PT_ALMB: return DecayAntiLambda(sim, i, x, y, parts);
		case PT_WBOS: return DecayW(sim, i, x, y, parts);
		case PT_ZBOS: return DecayZ(sim, i, x, y, parts);
		case PT_HIGS: return DecayHiggs(sim, i, x, y, parts);
		default:
			return false;
		}
	}

	// -------------------------------------------------------------------------
	// Neutrinos (NUE/NUMU/NUTA): oscillations + rare interactions
	// -------------------------------------------------------------------------
	inline void PMNSMatrix(float U[3][3])
	{
		// Approximate best-fit angles (no CP phase). Numbers don't need to be perfect.
		const float th12 = 33.4f * 3.14159265f / 180.0f;
		const float th23 = 49.0f * 3.14159265f / 180.0f;
		const float th13 = 8.6f  * 3.14159265f / 180.0f;

		float c12 = cosf(th12), s12 = sinf(th12);
		float c23 = cosf(th23), s23 = sinf(th23);
		float c13 = cosf(th13), s13 = sinf(th13);

		U[0][0] = c12 * c13;
		U[0][1] = s12 * c13;
		U[0][2] = s13;

		U[1][0] = -s12 * c23 - c12 * s23 * s13;
		U[1][1] =  c12 * c23 - s12 * s23 * s13;
		U[1][2] =  s23 * c13;

		U[2][0] =  s12 * s23 - c12 * c23 * s13;
		U[2][1] = -c12 * s23 - s12 * c23 * s13;
		U[2][2] =  c23 * c13;
	}

	inline void NeutrinoOscillationProb(int from, float L_over_E, float outP[3])
	{
		// Vacuum oscillation (no CP), with game-scaled mass splittings.
		// Use hierarchy Δm31 >> Δm21.
		const float dm21 = 1.0f;
		const float dm31 = 32.0f;
		const float dm32 = dm31 - dm21;
		const float k = 0.002f; // global scale to make oscillations visible

		float U[3][3];
		PMNSMatrix(U);

		float d21 = k * dm21 * L_over_E;
		float d31 = k * dm31 * L_over_E;
		float d32 = k * dm32 * L_over_E;

		float s21 = sinf(d21);
		float s31 = sinf(d31);
		float s32 = sinf(d32);
		float s2_21 = s21 * s21;
		float s2_31 = s31 * s31;
		float s2_32 = s32 * s32;

		for (int b = 0; b < 3; b++)
			outP[b] = (from == b) ? 1.0f : 0.0f;

		for (int b = 0; b < 3; b++)
		{
			// i<j terms: (1,2),(1,3),(2,3) -> 21,31,32
			float term21 = -4.0f * U[from][0] * U[b][0] * U[from][1] * U[b][1] * s2_21;
			float term31 = -4.0f * U[from][0] * U[b][0] * U[from][2] * U[b][2] * s2_31;
			float term32 = -4.0f * U[from][1] * U[b][1] * U[from][2] * U[b][2] * s2_32;
			outP[b] += term21 + term31 + term32;
		}

		// Clamp and renormalize.
		float sum = 0.0f;
		for (int b = 0; b < 3; b++)
		{
			if (outP[b] < 0.0f) outP[b] = 0.0f;
			sum += outP[b];
		}
		if (sum <= 0.0f)
		{
			outP[0] = outP[1] = outP[2] = 0.0f;
			outP[from] = 1.0f;
			return;
		}
		for (int b = 0; b < 3; b++)
			outP[b] /= sum;
	}

	inline int NeutrinoFlavorFromType(int t)
	{
		if (t == PT_NUE) return 0;
		if (t == PT_NUMU) return 1;
		return 2; // NUTA
	}

	inline int NeutrinoTypeFromFlavor(int f)
	{
		switch (f)
		{
		case 0: return PT_NUE;
		case 1: return PT_NUMU;
		default: return PT_NUTA;
		}
	}

	inline int UpdateNeutrinoCommon(UPDATE_FUNC_ARGS)
	{
		ClampSpeed(parts[i], 6.0f, 12.0f);
		parts[i].tmp = parts[i].tmp ? 1 : 0; // anti flag

		// Baseline counter (ticks). tmp2 is preserved across oscillations.
		if (parts[i].tmp2 < 0) parts[i].tmp2 = 0;
		parts[i].tmp2 = (parts[i].tmp2 + 1) & 0x7FFFFFFF;

		// Oscillate occasionally (cheap). Higher energy (speed) -> slower oscillation.
		if (RNG::Ref().chance(1, 18))
		{
			int from = NeutrinoFlavorFromType(parts[i].type);
			float speed = hypotf(parts[i].vx, parts[i].vy);
			if (speed < 0.5f) speed = 0.5f;
			float L_over_E = float(parts[i].tmp2) / speed;
			float P[3];
			NeutrinoOscillationProb(from, L_over_E, P);
			float r = RNG::Ref().uniform01();
			int to = 0;
			if (r < P[0]) to = 0;
			else if (r < P[0] + P[1]) to = 1;
			else to = 2;
			int newType = NeutrinoTypeFromFlavor(to);
			if (newType != parts[i].type)
			{
				parts[i].type = newType;
			}
		}

		// Rare interaction with matter at same location.
		int under = pmap[y][x];
		if (under)
		{
			int uid = ID(under);
			int ut = TYP(under);
			if (uid >= 0 && uid < NPART && parts[uid].type == ut)
			{
				int flav = NeutrinoFlavorFromType(parts[i].type);
				// Flavour-dependent interaction rates (still extremely rare)
				int denom = (flav == 0) ? 20000 : (flav == 1) ? 30000 : 40000;
				if (RNG::Ref().chance(1, denom))
				{
					parts[uid].temp = restrict_flt(parts[uid].temp + 12.0f, MIN_TEMP, MAX_TEMP);

					// Charged-current interaction (very rare): produce matching charged lepton.
					if (RNG::Ref().chance(1, 18))
					{
						int lepType = (flav == 0) ? ((parts[i].tmp) ? PT_POSI : PT_ELEC)
							: (flav == 1) ? PT_MUON
							: PT_TAU;

						int li = sim->create_part(-3, x, y, lepType);
						if (li >= 0)
						{
							parts[li].temp = parts[i].temp;
							parts[li].vx = parts[i].vx * 0.3f;
							parts[li].vy = parts[i].vy * 0.3f;

							// set charge for MUON/TAU
							if (lepType == PT_MUON || lepType == PT_TAU)
							{
								// neutrino -> l- ; anti-neutrino -> l+
								parts[li].tmp = parts[i].tmp ? +1 : -1;
								parts[li].life = DefaultLifeTicks(lepType, parts[li].tmp, 0);
							}
						}
					}

					sim->kill_part(i);
					return 1;
				}
			}
		}

		return 0;
	}

}
