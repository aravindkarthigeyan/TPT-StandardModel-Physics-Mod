#include "simulation/sm/SMInternal.h"

namespace sm
{
	namespace
	{
		inline bool IsNeutralColor(int c)
		{
			return c >= 0 && c < COLOR_COUNT;
		}

		inline void NormalizeQuarkColour(Particle &p)
		{
			if (!IsNeutralColor(p.tmp))
				p.tmp = RNG::Ref().between(0, COLOR_COUNT - 1);
		}

		inline bool ValidParticleId(const Particle *parts, int id)
		{
			return id >= 0 && id < NPART && parts[id].type;
		}

		inline int MakeHadron(Simulation *sim, Particle *parts, int x, int y, int type, int tmp, int tmp2, float vx, float vy, int lifeOverride = 0)
		{
			int nid = sim->create_part(-3, x, y, type);
			if (nid < 0)
				return -1;
			parts[nid].tmp = tmp;
			parts[nid].tmp2 = tmp2;
			parts[nid].life = (lifeOverride > 0) ? lifeOverride : DefaultLifeTicks(type, tmp, tmp2);
			parts[nid].vx = vx;
			parts[nid].vy = vy;
			return nid;
		}

		inline bool TryAbsorbNearbyGluon(Simulation *sim, int i, int x, int y, Particle *parts)
		{
			if (!TakeBudget(sim, BudgetKind::Interaction, 1))
				return false;

			// Search in Moore neighborhood.
			for (int ry = y - 1; ry <= y + 1; ry++)
			for (int rx = x - 1; rx <= x + 1; rx++)
			{
				if (rx < 0 || ry < 0 || rx >= XRES || ry >= YRES)
					continue;
				int rid, rt;
				if (!DecodePMAP(parts, sim->photons[ry][rx], rid, rt))
					continue;
				if (rt != PT_GLUO)
					continue;

				// Simple colour exchange / absorption: with some chance, quark takes gluon's colour.
				if (!Chance(sim, i, 0xA8B0u, 1, 6))
					continue;

				Particle &q = parts[i];
				Particle &g = parts[rid];
				// If quark colour matches gluon colour, swap with anti-colour.
				if (q.tmp == g.tmp)
					q.tmp = g.tmp2;
				else
					q.tmp = g.tmp;
				NormalizeQuarkColour(q);

				// Tiny kick.
				q.vx += g.vx * 0.05f;
				q.vy += g.vy * 0.05f;

				sim->kill_part(rid);
				return true;
			}

			return false;
		}

		inline bool TryAnnihilatePair(Simulation *sim, int i, int x, int y, Particle *parts)
		{
			Particle &q = parts[i];
			if (!IsAnyQuark(q.type))
				return false;

			bool qAnti = IsAntiQuark(q.type);
			Flavor qF = QuarkFlavorFromType(q.type);
			if (qF == FLAV_INVALID)
				return false;

			// Look for a matching opposite quark in radius 2 (same flavour, opposite particle/anti).
			int bestId = -1;
			int bestDist2 = 999;
			ForEachNeighbor(sim, parts, x, y, 2, false, [&](const Neighbor &nb) {
				if (nb.id == i)
					return;
				if (!IsAnyQuark(nb.type))
					return;
				bool nbAnti = IsAntiQuark(nb.type);
				if (nbAnti == qAnti)
					return;
				Flavor f2 = QuarkFlavorFromType(nb.type);
				if (f2 != qF)
					return;
				// Require colour match for a colour singlet.
				if (parts[nb.id].tmp != q.tmp)
					return;

				int dx = nb.x - x;
				int dy = nb.y - y;
				int d2 = dx * dx + dy * dy;
				if (d2 < bestDist2)
				{
					bestDist2 = d2;
					bestId = nb.id;
				}
			});

			if (bestId < 0)
				return false;

			if (!TakeBudget(sim, BudgetKind::Interaction, 2))
				return false;

			// Energy-dependent annihilation probability: faster => more likely.
			float spd = std::sqrt(q.vx * q.vx + q.vy * q.vy);
			int denom = (spd > 8.0f) ? 3 : 6;
			if (!Chance(sim, i, 0xA66Au, 1, denom))
				return false;

			// Spawn 1-2 gluons; sometimes photons for u/d.
			float vx = 0.5f * (q.vx + parts[bestId].vx);
			float vy = 0.5f * (q.vy + parts[bestId].vy);

			int outType1 = PT_GLUO;
			int outType2 = PT_GLUO;
			if ((qF == FLAV_U || qF == FLAV_D) && Chance(sim, i, 0x50483037u /*"PH07"*/, 1, 6))
			{
				outType1 = PT_PHOT;
				outType2 = PT_PHOT;
			}

			int a = sim->create_part(-3, x, y, outType1);
			int b = sim->create_part(-3, x, y, outType2);
			if (a >= 0)
			{
				parts[a].vx = vx;
				parts[a].vy = vy;
				if (parts[a].type == PT_GLUO)
					RandomizeGluonColourPair(parts[a]);
				parts[a].life = DefaultLifeTicks(parts[a].type);
			}
			if (b >= 0)
			{
				parts[b].vx = -vx;
				parts[b].vy = -vy;
				if (parts[b].type == PT_GLUO)
					RandomizeGluonColourPair(parts[b]);
				parts[b].life = DefaultLifeTicks(parts[b].type);
			}

			sim->kill_part(bestId);
			sim->kill_part(i);
			return true;
		}

		inline bool ChooseDownTypeCKM(Simulation *sim, int i, Flavor upLike, Flavor &outDown)
		{
			// |V_ij|^2 approx. Only rows for u-like and c-like used here.
			// For top, almost always b.
			if (upLike == FLAV_T)
			{
				outDown = FLAV_B;
				return true;
			}

			float wD = 0.95f;
			float wS = 0.05f;
			float wB = 0.00002f;
			if (upLike == FLAV_C)
			{
				wD = 0.05f;
				wS = 0.947f;
				wB = 0.0018f;
			}

			float s = wD + wS + wB;
			float r = Uniform01(sim, i, 0x434B4Du /*"CKM"*/) * s;
			if ((r -= wD) <= 0.0f)
			{
				outDown = FLAV_D;
				return true;
			}
			if ((r -= wS) <= 0.0f)
			{
				outDown = FLAV_S;
				return true;
			}
			outDown = FLAV_B;
			return true;
		}

		inline bool ChooseUpTypeCKM(Simulation *sim, int i, Flavor downLike, Flavor &outUp)
		{
			// Inverse CKM rows (rough): for b->(c,u), c dominates; for s->(u,c) etc.
			float wU = 0.95f;
			float wC = 0.05f;
			float wT = 0.0f;
			if (downLike == FLAV_B)
			{
				wU = 0.001f;
				wC = 0.999f;
			}
			else if (downLike == FLAV_S)
			{
				wU = 0.95f;
				wC = 0.05f;
			}
			else if (downLike == FLAV_D)
			{
				wU = 0.95f;
				wC = 0.05f;
			}

			float s = wU + wC + wT;
			float r = Uniform01(sim, i, 0x434B4Du /*"CKM"*/ + 1) * s;
			if ((r -= wU) <= 0.0f)
			{
				outUp = FLAV_U;
				return true;
			}
			outUp = FLAV_C;
			return true;
		}

		inline bool TryWeakDecayQuark(Simulation *sim, int i, int x, int y, Particle *parts)
		{
			Particle &q = parts[i];
			if (!IsAnyQuark(q.type))
				return false;

			bool anti = IsAntiQuark(q.type);
			Flavor f = QuarkFlavorFromType(q.type);
			if (f == FLAV_INVALID)
				return false;

			// Only heavy quarks (c, b, t) here.
			if (!(f == FLAV_C || f == FLAV_B || f == FLAV_T))
				return false;

			if (!TakeBudget(sim, BudgetKind::Decay, 1))
				return false;

			// Decay rate: top very fast; b moderate; c somewhat faster.
			int denom = 0;
			if (f == FLAV_T)
				denom = 4;
			else if (f == FLAV_B)
				denom = 40;
			else
				denom = 30;
			if (!Chance(sim, i, 0x5745414Bu /*"WEAK"*/, 1, denom))
				return false;

			// Select daughter flavours using CKM weights.
			int wType = PT_WBOS;
			int wTmp = 0;
			int q2Type = 0;
			int q2Tmp = q.tmp; // inherit colour

			if (!anti)
			{
				// quark
				if (f == FLAV_T)
				{
					// t -> W+ + b
					Flavor down = FLAV_B;
					ChooseDownTypeCKM(sim, i, f, down);
					q2Type = TypeFromFlavor(down, false);
					wTmp = +1;
				}
				else if (f == FLAV_B)
				{
					// b -> W- + c/u
					Flavor up = FLAV_C;
					ChooseUpTypeCKM(sim, i, f, up);
					q2Type = TypeFromFlavor(up, false);
					wTmp = -1;
				}
				else if (f == FLAV_C)
				{
					// c -> W+ + s/d
					Flavor down = FLAV_S;
					ChooseDownTypeCKM(sim, i, f, down);
					q2Type = TypeFromFlavor(down, false);
					wTmp = +1;
				}
			}
			else
			{
				// anti-quark (charge-conjugate)
				if (f == FLAV_T)
				{
					// tbar -> W- + bbar
					Flavor down = FLAV_B;
					ChooseDownTypeCKM(sim, i, f, down);
					q2Type = TypeFromFlavor(down, true);
					wTmp = -1;
				}
				else if (f == FLAV_B)
				{
					// bbar -> W+ + cbar/ubar
					Flavor up = FLAV_C;
					ChooseUpTypeCKM(sim, i, f, up);
					q2Type = TypeFromFlavor(up, true);
					wTmp = +1;
				}
				else if (f == FLAV_C)
				{
					// cbar -> W- + sbar/dbar
					Flavor down = FLAV_S;
					ChooseDownTypeCKM(sim, i, f, down);
					q2Type = TypeFromFlavor(down, true);
					wTmp = -1;
				}
			}

			if (!q2Type)
				return false;

			Particle parent = q;
			Particle d[2];
			d[0].type = wType;
			d[0].tmp = wTmp;
			d[0].tmp2 = 0;
			d[1].type = q2Type;
			d[1].tmp = q2Tmp;
			d[1].tmp2 = 0;

			// Conservation check.
			if (!CheckConservation(parent, d, 2, CONSERVE_WEAK))
				return false;

			int wid = sim->create_part(-3, x, y, wType);
			int qid = sim->create_part(-3, x, y, q2Type);
			if (wid < 0 || qid < 0)
			{
				if (wid >= 0) sim->kill_part(wid);
				if (qid >= 0) sim->kill_part(qid);
				return false;
			}

			parts[wid].tmp = wTmp;
			parts[wid].life = DefaultLifeTicks(wType, wTmp);
			parts[wid].vx = q.vx;
			parts[wid].vy = q.vy;

			parts[qid].tmp = q2Tmp;
			parts[qid].life = 30; // confinement
			parts[qid].vx = q.vx;
			parts[qid].vy = q.vy;
			// Keep the parent's string-id hint if any.
			parts[qid].tmp3 = q.tmp3;
			parts[qid].tmp4 = 0;

			sim->kill_part(i);
			return true;
		}

		inline bool DetermineMeson(int qType, int aqType, int &outType, int &outTmp, int &outTmp2, int &outLife)
		{
			outType = PT_PION;
			outTmp = 0;
			outTmp2 = 0;
			outLife = 0;

			Flavor qf = QuarkFlavorFromType(qType);
			Flavor af = QuarkFlavorFromType(aqType);
			if (qf == FLAV_INVALID || af == FLAV_INVALID)
				return false;

			// Meson mapping using only U/D/S valence.
			if (qf == FLAV_U && af == FLAV_D)
			{
				outType = PT_PION;
				outTmp = +1;
				return true;
			}
			if (qf == FLAV_D && af == FLAV_U)
			{
				outType = PT_PION;
				outTmp = -1;
				return true;
			}
			if (qf == FLAV_U && af == FLAV_S)
			{
				outType = PT_KAON;
				outTmp = +1;
				outTmp2 = 0;
				return true;
			}
			if (qf == FLAV_S && af == FLAV_U)
			{
				outType = PT_KAON;
				outTmp = -1;
				outTmp2 = 0;
				return true;
			}
			if (qf == FLAV_D && af == FLAV_S)
			{
				outType = PT_KAON;
				outTmp = 0;  // K0
				outTmp2 = 0; // KS by default
				return true;
			}
			if (qf == FLAV_S && af == FLAV_D)
			{
				outType = PT_KAON;
				outTmp = 2;  // K0bar
				outTmp2 = 0;
				return true;
			}

			// Same-flavour light mesons.
			if ((qf == FLAV_U && af == FLAV_U) || (qf == FLAV_D && af == FLAV_D))
			{
				outType = PT_PION;
				outTmp = 0;
				return true;
			}
			if (qf == FLAV_S && af == FLAV_S)
			{
				outType = PT_PHI;
				outTmp = 0;
				outLife = DefaultLifeTicks(PT_PHI);
				return true;
			}

			return false;
		}

		inline bool TryHadronizeMeson(Simulation *sim, int i, int x, int y, Particle *parts, int partnerId)
		{
			Particle &a = parts[i];
			Particle &b = parts[partnerId];

			if (!IsAnyQuark(a.type) || !IsAnyQuark(b.type))
				return false;

			// Determine which is quark vs anti.
			int qType = a.type;
			int aqType = b.type;
			Particle *qP = &a;
			Particle *aqP = &b;
			int qId = i;
			int aqId = partnerId;

			if (IsAntiQuark(a.type))
			{
				qType = b.type;
				aqType = a.type;
				qP = &b;
				aqP = &a;
				qId = partnerId;
				aqId = i;
			}

			if (IsAntiQuark(qType) || !IsAntiQuark(aqType))
				return false;

			// Colour singlet requirement.
			if (qP->tmp != aqP->tmp)
				return false;

			int outType, outTmp, outTmp2, outLife;
			if (!DetermineMeson(qType, aqType, outType, outTmp, outTmp2, outLife))
				return false;

			// Strict quantum-number conservation gate for hadronization.
			Particle had;
			had.type = outType;
			had.tmp = outTmp;
			had.tmp2 = outTmp2;
			SMQN inQN = GetQN(*qP) + GetQN(*aqP);
			SMQN outQN = GetQN(had);
			if (inQN.q3 != outQN.q3 || inQN.b3 != outQN.b3 ||
			    inQN.le != outQN.le || inQN.lmu != outQN.lmu || inQN.ltau != outQN.ltau ||
			    inQN.s != outQN.s || inQN.c != outQN.c || inQN.b != outQN.b || inQN.t != outQN.t)
				return false;

			// Resonance-first layer: at high energy, prefer vector mesons.
			float relvx = qP->vx - aqP->vx;
			float relvy = qP->vy - aqP->vy;
			float rel = std::sqrt(relvx * relvx + relvy * relvy);

			if (outType == PT_PION)
			{
				// For charged pions, allow rho with some probability.
				if (outTmp != 0 && (rel > 4.0f) && Chance(sim, i, 0x52484Fu /*"RHO"*/, 1, 5))
				{
					outType = PT_RHO;
					outLife = DefaultLifeTicks(PT_RHO, outTmp);
				}
				// For neutral, sometimes rho0 or omega.
				if (outTmp == 0 && (rel > 4.0f))
				{
					if (Chance(sim, i, 0x52484Fu /*"RHO"*/ + 1, 1, 6))
					{
						outType = PT_RHO;
						outTmp = 0;
						outLife = DefaultLifeTicks(PT_RHO, 0);
					}
					else if (Chance(sim, i, 0x4F4D4547u /*"OMEG"*/, 1, 9))
					{
						outType = PT_OMEG;
						outTmp = 0;
						outLife = DefaultLifeTicks(PT_OMEG);
					}
				}
			}

			float vx = 0.5f * (qP->vx + aqP->vx);
			float vy = 0.5f * (qP->vy + aqP->vy);

			int hid = MakeHadron(sim, parts, x, y, outType, outTmp, outTmp2, vx, vy, outLife);
			if (hid < 0)
				return false;

			// Clear hadron string state.
			parts[hid].tmp3 = 0;
			parts[hid].tmp4 = 0;

			sim->kill_part(qId);
			sim->kill_part(aqId);
			return true;
		}

		inline bool TryHadronizeBaryon(Simulation *sim, int i, int x, int y, Particle *parts)
		{
			Particle &q0 = parts[i];
			if (!IsAnyQuark(q0.type))
				return false;
			bool anti = IsAntiQuark(q0.type);

			// Find two more quarks of same (anti-)kind with distinct colours.
			int needC1 = -1, needC2 = -1;
			bool used[3] = {false, false, false};
			if (IsNeutralColor(q0.tmp))
				used[q0.tmp] = true;
			for (int c = 0; c < 3; c++)
				if (!used[c])
				{
					if (needC1 < 0) needC1 = c;
					else needC2 = c;
				}

			int id1 = -1, id2 = -1;
			ForEachNeighbor(sim, parts, x, y, 2, false, [&](const Neighbor &nb) {
				if (id2 >= 0)
					return;
				if (!IsAnyQuark(nb.type))
					return;
				if (IsAntiQuark(nb.type) != anti)
					return;
				int c = parts[nb.id].tmp;
				if (c == needC1 && id1 < 0)
					id1 = nb.id;
				else if (c == needC2 && id2 < 0)
					id2 = nb.id;
			});

			if (id1 < 0 || id2 < 0)
				return false;

			// Determine baryon type from flavours.
			Flavor f0 = QuarkFlavorFromType(q0.type);
			Flavor f1 = QuarkFlavorFromType(parts[id1].type);
			Flavor f2 = QuarkFlavorFromType(parts[id2].type);
			if (f0 == FLAV_INVALID || f1 == FLAV_INVALID || f2 == FLAV_INVALID)
				return false;

			int countU = (f0 == FLAV_U) + (f1 == FLAV_U) + (f2 == FLAV_U);
			int countD = (f0 == FLAV_D) + (f1 == FLAV_D) + (f2 == FLAV_D);
			int countS = (f0 == FLAV_S) + (f1 == FLAV_S) + (f2 == FLAV_S);

			int outType = 0;
			int outTmp = 0;
			if (countS > 0)
			{
				outType = anti ? PT_ALMB : PT_LAMB;
				outTmp = 0;
			}
			else
			{
				if (!anti)
				{
					if (countU == 3)
					{
						outType = PT_DELT;
						outTmp = +2;
					}
					else if (countD == 3)
					{
						outType = PT_DELT;
						outTmp = -1;
					}
					else if (countU == 2 && countD == 1)
					{
						// Proton vs Delta+
						if (Chance(sim, i, 0xDE17u, 1, 4))
						{
							outType = PT_DELT;
							outTmp = +1;
						}
						else
							outType = PT_HPRT;
					}
					else if (countU == 1 && countD == 2)
					{
						// Neutron vs Delta0
						if (Chance(sim, i, 0xDE17u + 1, 1, 4))
						{
							outType = PT_DELT;
							outTmp = 0;
						}
						else
							outType = PT_NTRN;
					}
				}
				else
				{
					// Anti-baryons (no anti-delta in this mod)
					if (countU == 2 && countD == 1)
						outType = PT_APRT;
					else if (countU == 1 && countD == 2)
						outType = PT_ANTR;
					else
						outType = PT_ANTR;
				}
			}

			if (!outType)
				return false;

			// Strict conservation gate.
			Particle had;
			had.type = outType;
			had.tmp = outTmp;
			had.tmp2 = 0;
			SMQN inQN = GetQN(q0) + GetQN(parts[id1]) + GetQN(parts[id2]);
			SMQN outQN = GetQN(had);
			if (inQN.q3 != outQN.q3 || inQN.b3 != outQN.b3 ||
			    inQN.le != outQN.le || inQN.lmu != outQN.lmu || inQN.ltau != outQN.ltau ||
			    inQN.s != outQN.s || inQN.c != outQN.c || inQN.b != outQN.b || inQN.t != outQN.t)
				return false;

			float vx = (q0.vx + parts[id1].vx + parts[id2].vx) / 3.0f;
			float vy = (q0.vy + parts[id1].vy + parts[id2].vy) / 3.0f;

			int hid = MakeHadron(sim, parts, x, y, outType, outTmp, 0, vx, vy);
			if (hid < 0)
				return false;

			sim->kill_part(id1);
			sim->kill_part(id2);
			sim->kill_part(i);
			return true;
		}

		inline bool TryHadronizeLocal(Simulation *sim, int i, int x, int y, Particle *parts)
		{
			Particle &q = parts[i];
			if (!IsAnyQuark(q.type))
				return false;

			// First: if we have a string partner, try that.
			int stringId = q.tmp3;
			int partner = q.tmp4;
			if (stringId > 0 && ValidParticleId(parts, partner))
			{
				Particle &p = parts[partner];
				if (IsAnyQuark(p.type) && (IsAntiQuark(p.type) != IsAntiQuark(q.type)) && p.tmp == q.tmp)
				{
					// Must still be close.
					int dx = int(p.x) - x;
					int dy = int(p.y) - y;
					if (dx * dx + dy * dy <= 25)
					{
						if (TryHadronizeMeson(sim, i, x, y, parts, partner))
							return true;
					}
				}
			}

			// Try meson (q-qbar) in radius 3.
			int bestId = -1;
			int bestScore = -999999;
			bool qAnti = IsAntiQuark(q.type);
			ForEachNeighbor(sim, parts, x, y, 3, false, [&](const Neighbor &nb) {
				if (nb.id == i)
					return;
				if (!IsAnyQuark(nb.type))
					return;
				bool nbAnti = IsAntiQuark(nb.type);
				if (nbAnti == qAnti)
					return;
				if (parts[nb.id].tmp != q.tmp)
					return;
				int dx = nb.x - x;
				int dy = nb.y - y;
				int d2 = dx * dx + dy * dy;
				int score = -d2;
				if (stringId > 0 && parts[nb.id].tmp3 == stringId)
					score += 10;
				if (score > bestScore)
				{
					bestScore = score;
					bestId = nb.id;
				}
			});

			if (bestId >= 0)
			{
				if (TryHadronizeMeson(sim, i, x, y, parts, bestId))
					return true;
			}

			// Try baryon only for quarks/anti-quarks if we are close to confinement.
			if (q.life <= 8)
			{
				if (TryHadronizeBaryon(sim, i, x, y, parts))
					return true;
			}

			return false;
		}
	}

	int UpdateQuarkCommon(UPDATE_FUNC_ARGS)
	{
		Particle &q = parts[i];
		if (!IsAnyQuark(q.type))
			return 0;

		NormalizeQuarkColour(q);

		// Keep speeds in a sane range.
		ClampSpeed(q, 0.0f, 12.0f);

		// 1) Gluon colour exchange.
		TryAbsorbNearbyGluon(sim, i, x, y, parts);

		// 2) Heavy-quark weak decays (top/bottom/charm).
		if (TryWeakDecayQuark(sim, i, x, y, parts))
			return 1;

		// 3) Quark-antiquark annihilation.
		if (TryAnnihilatePair(sim, i, x, y, parts))
			return 1;

		// 4) Hadronization / confinement.
		if (q.life <= 0)
		{
			// If confinement timer expires without hadronization: turn into gluon.
			int g = sim->create_part(-3, x, y, PT_GLUO);
			if (g >= 0)
			{
				parts[g].vx = q.vx;
				parts[g].vy = q.vy;
				RandomizeGluonColourPair(parts[g]);
				parts[g].life = DefaultLifeTicks(PT_GLUO);
			}
			sim->kill_part(i);
			return 1;
		}

		// Only attempt hadronization sometimes to avoid heavy scans.
		if (q.life <= 14 && Chance(sim, i, 0x48414452u /*"HADR"*/, 1, 2))
		{
			if (TakeBudget(sim, BudgetKind::Hadronize, 1))
			{
				if (TryHadronizeLocal(sim, i, x, y, parts))
					return 1;
			}
		}

		return 0;
	}
}
