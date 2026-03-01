#include "simulation/sm/SMInternal.h"

namespace sm
{
	namespace
	{
		inline int FlavorFromType(int t)
		{
			switch (t)
			{
			case PT_NUE:  return 0;
			case PT_NUMU: return 1;
			case PT_NUTA: return 2;
			default:      return 0;
			}
		}

		inline int TypeFromFlavor(int f)
		{
			switch (f)
			{
			case 0: return PT_NUE;
			case 1: return PT_NUMU;
			case 2: return PT_NUTA;
			default: return PT_NUE;
			}
		}

		// PMNS matrix (real, δ=0) from typical mixing angles (θ12≈33°, θ23≈45°, θ13≈8.6°).
		// This is *not* a precision fit; it's tuned to give plausible flavour ratios and visible oscillations.
		constexpr float U[3][3] = {
			{ 0.822f,  0.547f,  0.150f },
			{ -0.481f,  0.528f,  0.699f },
			{ 0.301f, -0.649f,  0.699f }
		};

		constexpr float DM2_21 = 7.53e-5f;
		constexpr float DM2_31 = 2.44e-3f;
		constexpr float DM2_32 = DM2_31 - DM2_21;

		// Convert our toy L/E proxy into something that produces visible oscillations.
		constexpr float LE_SCALE = 30.0f;

		inline float Sin2(float x)
		{
			float s = std::sin(x);
			return s * s;
		}

		inline void NormalizeRow(float p[3])
		{
			float s = p[0] + p[1] + p[2];
			if (s <= 0.00001f)
			{
				p[0] = 1.0f;
				p[1] = 0.0f;
				p[2] = 0.0f;
				return;
			}
			p[0] /= s;
			p[1] /= s;
			p[2] /= s;
		}

		inline void ComputeOscProb_Phase(float outP[3], int from, float LoverE)
		{
			// P_{from->beta} = δ - 4 Σ_{i<j} U_{from,i} U_{beta,i} U_{from,j} U_{beta,j} sin^2(Δij)
			float d21 = 1.267f * DM2_21 * LoverE * LE_SCALE;
			float d31 = 1.267f * DM2_31 * LoverE * LE_SCALE;
			float d32 = 1.267f * DM2_32 * LoverE * LE_SCALE;

			float s21 = Sin2(d21);
			float s31 = Sin2(d31);
			float s32 = Sin2(d32);

			for (int beta = 0; beta < 3; beta++)
			{
				float P = (from == beta) ? 1.0f : 0.0f;
				// (2,1)
				P -= 4.0f * U[from][1] * U[beta][1] * U[from][0] * U[beta][0] * s21;
				// (3,1)
				P -= 4.0f * U[from][2] * U[beta][2] * U[from][0] * U[beta][0] * s31;
				// (3,2)
				P -= 4.0f * U[from][2] * U[beta][2] * U[from][1] * U[beta][1] * s32;
				outP[beta] = std::max(0.0f, std::min(1.0f, P));
			}
			NormalizeRow(outP);
		}

		inline void ComputeOscProb_Averaged(float outP[3], int from)
		{
			// Long-baseline averaged: P = Σ_i |U_{αi}|^2 |U_{βi}|^2
			float wFrom[3] = {
				U[from][0] * U[from][0],
				U[from][1] * U[from][1],
				U[from][2] * U[from][2],
			};

			for (int beta = 0; beta < 3; beta++)
			{
				float wBeta[3] = {
					U[beta][0] * U[beta][0],
					U[beta][1] * U[beta][1],
					U[beta][2] * U[beta][2],
				};
				outP[beta] = wFrom[0] * wBeta[0] + wFrom[1] * wBeta[1] + wFrom[2] * wBeta[2];
			}
			NormalizeRow(outP);
		}

		inline int SampleFlavor(Simulation *sim, int i, int from, const float p[3])
		{
			float r = Uniform01(sim, i, 0x0C11u);
			float acc = 0.0f;
			for (int f = 0; f < 3; f++)
			{
				acc += p[f];
				if (r <= acc)
					return f;
			}
			return from;
		}

		inline bool InMatter(Simulation *sim, const Particle *parts, int x, int y)
		{
			int rid, rt;
			if (DecodePMAP(parts, sim->pmap[y][x], rid, rt))
				return true;
			return false;
		}
	}

	int UpdateNeutrinoCommon(UPDATE_FUNC_ARGS)
	{
		// Baseline proxy (ticks travelled). Keep it bounded to avoid overflow.
		if (parts[i].tmp2 < 0)
			parts[i].tmp2 = 0;
		parts[i].tmp2 = std::min(parts[i].tmp2 + 1, 1'000'000);

		// Rare weak interaction with matter (toy: charged-current absorption).
		// Energy proxy: speed.
		float spd = std::sqrt(parts[i].vx * parts[i].vx + parts[i].vy * parts[i].vy);
		int denom = 4000;
		if (spd > 10.0f)
			denom = 2500;
		else if (spd > 6.0f)
			denom = 3200;

		if (InMatter(sim, parts, x, y) && Chance(sim, i, 0xCC1u, 1, denom))
		{
			int anti = parts[i].tmp ? 1 : 0;
			int t = parts[i].type;
			int outType = PT_ELEC;
			int outTmp = 0;
			if (t == PT_NUE)
			{
				outType = anti ? PT_POSI : PT_ELEC;
				outTmp = 0;
			}
			else if (t == PT_NUMU)
			{
				outType = PT_MUON;
				outTmp = anti ? +1 : -1;
			}
			else if (t == PT_NUTA)
			{
				outType = PT_TAU;
				outTmp = anti ? +1 : -1;
			}

			int nid = sim->create_part(-3, x, y, outType);
			if (nid >= 0)
			{
				parts[nid].tmp = outTmp;
				parts[nid].life = DefaultLifeTicks(outType, outTmp);
				parts[nid].vx += parts[i].vx * 0.2f;
				parts[nid].vy += parts[i].vy * 0.2f;
			}
			sim->kill_part(i);
			return 1;
		}

		// PMNS oscillations.
		// tmp3 bit0: 0=fast averaged, 1=phase-based.
		bool phaseMode = (parts[i].tmp3 & 1);

		// Only compute every N ticks to keep it cheap.
		if ((parts[i].tmp2 & 7) == 0)
		{
			int from = FlavorFromType(parts[i].type);
			float p[3];
			if (phaseMode)
			{
				float LoverE = float(parts[i].tmp2) / std::max(0.5f, spd);
				ComputeOscProb_Phase(p, from, LoverE);

				// Matter effect toggle: tmp3 bit1 enables a cheap MSW-ish bias.
				if ((parts[i].tmp3 & 2) && InMatter(sim, parts, x, y))
				{
					// Bias towards electron flavour in matter.
					float bias = 0.15f;
					p[1] *= (1.0f - bias);
					p[2] *= (1.0f - bias);
					p[0] = 1.0f - (p[1] + p[2]);
					NormalizeRow(p);
				}
			}
			else
			{
				ComputeOscProb_Averaged(p, from);
			}

			int to = SampleFlavor(sim, i, from, p);
			if (to != from)
			{
				int newType = TypeFromFlavor(to);
				int anti = parts[i].tmp ? 1 : 0;
				sim->part_change_type(i, x, y, newType);
				// Preserve anti-flag.
				parts[i].tmp = anti;
			}
		}

		return 0;
	}
}
