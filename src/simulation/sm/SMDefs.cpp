#include "simulation/sm/SMInternal.h"

namespace sm
{
	bool IsQuark(int t)
	{
		return t == PT_UQRK || t == PT_DQRK || t == PT_SQRK || t == PT_CQRK || t == PT_BQRK || t == PT_TQRK;
	}

	bool IsAntiQuark(int t)
	{
		return t == PT_AUQR || t == PT_ADQR || t == PT_ASQR || t == PT_ACQR || t == PT_ABQR || t == PT_ATQR;
	}

	bool IsAnyQuark(int t)
	{
		return IsQuark(t) || IsAntiQuark(t);
	}

	bool IsAnti(int t)
	{
		return IsAntiQuark(t) || t == PT_APRT || t == PT_ANTR || t == PT_ALMB;
	}

	float MassMeV(int type, int tmp, int tmp2)
	{
		(void)tmp;
		(void)tmp2;
		switch (type)
		{
		// leptons
		case PT_ELEC: return 0.511f;
		case PT_POSI: return 0.511f;
		case PT_MUON: return 105.658f;
		case PT_TAU:  return 1776.86f;
		case PT_NUE:
		case PT_NUMU:
		case PT_NUTA:
			return 0.0f;

		// gauge / Higgs
		case PT_PHOT: return 0.0f;
		case PT_GLUO: return 0.0f;
		case PT_GLBL: return 1600.0f; // toy value
		case PT_WBOS: return 80379.0f;
		case PT_ZBOS: return 91188.0f;
		case PT_HIGS: return 125090.0f;

		// quarks (current masses; not observable free)
		case PT_UQRK:
		case PT_AUQR:
			return 2.2f;
		case PT_DQRK:
		case PT_ADQR:
			return 4.7f;
		case PT_SQRK:
		case PT_ASQR:
			return 96.0f;
		case PT_CQRK:
		case PT_ACQR:
			return 1270.0f;
		case PT_BQRK:
		case PT_ABQR:
			return 4180.0f;
		case PT_TQRK:
		case PT_ATQR:
			return 173000.0f;

		// hadrons
		case PT_HPRT:
		case PT_APRT:
			return 938.272f;
		case PT_NTRN:
		case PT_ANTR:
			return 939.565f;
		case PT_LAMB:
		case PT_ALMB:
			return 1115.683f;
		case PT_PION:
			return (tmp == 0) ? 134.977f : 139.570f;
		case PT_KAON:
			return 493.677f;

		// resonances (minimal set)
		case PT_RHO:
			return 775.26f;
		case PT_OMEG:
			return 782.65f;
		case PT_PHI:
			return 1019.46f;
		case PT_DELT:
			return 1232.0f;
		default:
			return 0.0f;
		}
	}

	int DefaultLifeTicks(int type, int tmp, int tmp2)
	{
		(void)tmp2;
		switch (type)
		{
		case PT_PION:
			// very short-lived in reality; game-scaled
			return (tmp == 0) ? 1 : 3;
		case PT_MUON:
			return 220;
		case PT_TAU:
			return 60;
		case PT_NUE:
		case PT_NUMU:
		case PT_NUTA:
			return 600;
		case PT_NTRN:
		case PT_ANTR:
			return 53000;
		case PT_GLUO:
			return 20;
		case PT_GLBL:
			return 40;
		case PT_LAMB:
		case PT_ALMB:
			return 1200;
		case PT_KAON:
			// tmp: -1,0,+1,2 (K0bar)
			if (tmp == 0 || tmp == 2)
				return (tmp2 == 0) ? 45 : 220; // KS vs KL
			return 120; // charged
		case PT_WBOS:
		case PT_ZBOS:
		case PT_HIGS:
			return 6;
		case PT_RHO:
			return 2;
		case PT_OMEG:
			return 3;
		case PT_PHI:
			return 4;
		case PT_DELT:
			return 3;
		default:
			return 0;
		}
	}
}
