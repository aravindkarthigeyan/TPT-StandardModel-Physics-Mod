#include "simulation/sm/SMInternal.h"

namespace sm
{
	SMQN GetQNType(int type, int tmp, int tmp2)
	{
		Particle p;
		p.type = type;
		p.tmp = tmp;
		p.tmp2 = tmp2;
		return GetQN(p);
	}

	SMQN GetQN(const Particle &p)
	{
		SMQN q;
		int t = p.type;

		// --- leptons ---
		switch (t)
		{
		case PT_ELEC:
			q.q3 = -3;
			q.le = +1;
			return q;
		case PT_POSI:
			q.q3 = +3;
			q.le = -1;
			return q;
		case PT_MUON:
			if (p.tmp >= 0)
			{
				q.q3 = +3;
				q.lmu = -1;
			}
			else
			{
				q.q3 = -3;
				q.lmu = +1;
			}
			return q;
		case PT_TAU:
			if (p.tmp >= 0)
			{
				q.q3 = +3;
				q.ltau = -1;
			}
			else
			{
				q.q3 = -3;
				q.ltau = +1;
			}
			return q;

		case PT_NUE:
			q.le = p.tmp ? -1 : +1;
			return q;
		case PT_NUMU:
			q.lmu = p.tmp ? -1 : +1;
			return q;
		case PT_NUTA:
			q.ltau = p.tmp ? -1 : +1;
			return q;
		default:
			break;
		}

		// --- gauge / Higgs ---
		if (t == PT_PHOT || t == PT_GLUO || t == PT_GLBL || t == PT_ZBOS || t == PT_HIGS)
			return q;
		if (t == PT_WBOS)
		{
			q.q3 = (p.tmp >= 0) ? +3 : -3;
			return q;
		}

		// --- quarks ---
		if (IsAnyQuark(t))
		{
			bool anti = IsAntiQuark(t);
			Flavor f = QuarkFlavorFromType(t);
			int sgn = anti ? -1 : +1;
			q.q3 = sgn * QuarkCharge3(f);
			q.b3 = sgn * 1; // 1/3 in "thirds"
			// flavour quantum numbers
			switch (f)
			{
			case FLAV_S:
				q.s = -sgn; // s has S=-1; sbar has S=+1
				break;
			case FLAV_C:
				q.c = +sgn;
				break;
			case FLAV_B:
				q.b = -sgn; // bottomness: b = -1, bbar = +1
				break;
			case FLAV_T:
				q.t = +sgn;
				break;
			default:
				break;
			}
			return q;
		}

		// --- hadrons ---
		switch (t)
		{
		case PT_HPRT:
			q.q3 = +3;
			q.b3 = +3;
			return q;
		case PT_APRT:
			q.q3 = -3;
			q.b3 = -3;
			return q;
		case PT_NTRN:
			q.q3 = 0;
			q.b3 = +3;
			return q;
		case PT_ANTR:
			q.q3 = 0;
			q.b3 = -3;
			return q;
		case PT_LAMB:
			q.q3 = 0;
			q.b3 = +3;
			q.s = -1;
			return q;
		case PT_ALMB:
			q.q3 = 0;
			q.b3 = -3;
			q.s = +1;
			return q;
		case PT_PION:
			q.q3 = 3 * std::max(-1, std::min(+1, p.tmp));
			return q;
		case PT_KAON:
			// tmp = -1 (K-), 0 (K0), +1 (K+), 2 (K0bar)
			if (p.tmp == +1)
			{
				q.q3 = +3;
				q.s = +1;
			}
			else if (p.tmp == -1)
			{
				q.q3 = -3;
				q.s = -1;
			}
			else if (p.tmp == 0)
			{
				q.q3 = 0;
				q.s = +1;
			}
			else
			{
				q.q3 = 0;
				q.s = -1;
			}
			return q;
		case PT_RHO:
			q.q3 = 3 * std::max(-1, std::min(+1, p.tmp));
			return q;
		case PT_OMEG:
			return q;
		case PT_PHI:
			return q;
		case PT_DELT:
			// tmp encodes charge state: -1,0,+1,+2
			q.q3 = 3 * std::max(-1, std::min(+2, p.tmp));
			q.b3 = +3;
			return q;
		default:
			break;
		}

		return q;
	}

	bool CheckConservation(const Particle &parent, const Particle *daughters, int nd, uint32_t flags)
	{
		SMQN p = GetQN(parent);
		SMQN sum;
		for (int k = 0; k < nd; k++)
			sum = sum + GetQN(daughters[k]);

		// Always enforce electric charge and baryon number.
		if (p.q3 != sum.q3)
			return false;
		if (p.b3 != sum.b3)
			return false;

		// Leptons:
		if (flags & CONSERVE_OSC)
		{
			// Oscillations: preserve total lepton number, but not flavours.
			int pL = p.le + p.lmu + p.ltau;
			int sL = sum.le + sum.lmu + sum.ltau;
			if (pL != sL)
				return false;
		}
		else
		{
			// Default: preserve each family number.
			if (p.le != sum.le || p.lmu != sum.lmu || p.ltau != sum.ltau)
				return false;
		}

		// Flavours:
		if (!(flags & CONSERVE_WEAK))
		{
			if (p.s != sum.s || p.c != sum.c || p.b != sum.b || p.t != sum.t)
				return false;
		}

		return true;
	}
}
