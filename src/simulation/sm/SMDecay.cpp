#include "simulation/sm/SMInternal.h"

namespace sm
{
	namespace
	{
		// Sentinel tmp values for table-driven decays.
		constexpr int TMP_ANY = std::numeric_limits<int>::min();
		constexpr int TMP_COPY_PARENT = std::numeric_limits<int>::min() + 1;
		constexpr int TMP_COLOR = std::numeric_limits<int>::min() + 2; // shared per-channel random color

		enum DecayFlags : uint32_t
		{
			DF_NONE = 0,
			DF_WEAK = 1u << 0,
			DF_SAME_COLOR = 1u << 1,
		};

		struct DaughterSpec
		{
			int type;
			int tmp;
			int tmp2;
			int life;     // 0 => DefaultLifeTicks
			float kick;   // magnitude of velocity kick
		};

		struct DecayChannel
		{
			int parentType;
			int parentTmp;
			int parentTmp2;
			float weight;
			uint32_t flags;
			int nd;
			DaughterSpec d[4];
		};

		// Notes:
		// - tmp is used as charge (pions, muons, W) or colour (quarks) depending on particle.
		// - neutrino tmp: 0 neutrino, 1 anti-neutrino.
		static const DecayChannel gChannels[] = {
			// ---------------- PION ----------------
			{ PT_PION, 0, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_PHOT, 0, 0, 680, 6.0f}, {PT_PHOT, 0, 0, 680, 6.0f} } },
			{ PT_PION, +1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_MUON, +1, 0, 0, 3.0f}, {PT_NUMU, 0, 0, 0, 8.0f} } },
			{ PT_PION, -1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_MUON, -1, 0, 0, 3.0f}, {PT_NUMU, 1, 0, 0, 8.0f} } },

			// ---------------- MUON ----------------
			{ PT_MUON, -1, TMP_ANY, 1.0f, DF_WEAK, 3, { {PT_ELEC, 0, 0, 800, 3.0f}, {PT_NUE, 1, 0, 0, 7.0f}, {PT_NUMU, 0, 0, 0, 6.0f} } },
			{ PT_MUON, +1, TMP_ANY, 1.0f, DF_WEAK, 3, { {PT_POSI, 0, 0, 800, 3.0f}, {PT_NUE, 0, 0, 0, 7.0f}, {PT_NUMU, 1, 0, 0, 6.0f} } },

			// ---------------- TAU ----------------
			// tau- leptonic
			{ PT_TAU, -1, TMP_ANY, 0.18f, DF_WEAK, 3, { {PT_ELEC, 0, 0, 900, 3.0f}, {PT_NUE, 1, 0, 0, 7.0f}, {PT_NUTA, 0, 0, 0, 6.5f} } },
			{ PT_TAU, -1, TMP_ANY, 0.17f, DF_WEAK, 3, { {PT_MUON, -1, 0, 0, 3.0f}, {PT_NUMU, 1, 0, 0, 7.0f}, {PT_NUTA, 0, 0, 0, 6.5f} } },
			// tau- hadronic-ish (toy)
			{ PT_TAU, -1, TMP_ANY, 0.35f, DF_WEAK, 2, { {PT_PION, -1, 0, 0, 3.5f}, {PT_NUTA, 0, 0, 0, 7.5f} } },
			{ PT_TAU, -1, TMP_ANY, 0.30f, DF_WEAK, 3, { {PT_PION, -1, 0, 0, 3.0f}, {PT_PION, 0, 0, 0, 2.8f}, {PT_NUTA, 0, 0, 0, 7.0f} } },
			// tau+ channels (conjugates)
			{ PT_TAU, +1, TMP_ANY, 0.18f, DF_WEAK, 3, { {PT_POSI, 0, 0, 900, 3.0f}, {PT_NUE, 0, 0, 0, 7.0f}, {PT_NUTA, 1, 0, 0, 6.5f} } },
			{ PT_TAU, +1, TMP_ANY, 0.17f, DF_WEAK, 3, { {PT_MUON, +1, 0, 0, 3.0f}, {PT_NUMU, 0, 0, 0, 7.0f}, {PT_NUTA, 1, 0, 0, 6.5f} } },
			{ PT_TAU, +1, TMP_ANY, 0.35f, DF_WEAK, 2, { {PT_PION, +1, 0, 0, 3.5f}, {PT_NUTA, 1, 0, 0, 7.5f} } },
			{ PT_TAU, +1, TMP_ANY, 0.30f, DF_WEAK, 3, { {PT_PION, +1, 0, 0, 3.0f}, {PT_PION, 0, 0, 0, 2.8f}, {PT_NUTA, 1, 0, 0, 7.0f} } },

			// ---------------- NTRN / ANTR (beta decay) ----------------
			{ PT_NTRN, TMP_ANY, TMP_ANY, 1.0f, DF_WEAK, 3, { {PT_HPRT, 0, 0, 0, 1.2f}, {PT_ELEC, 0, 0, 900, 2.5f}, {PT_NUE, 1, 0, 0, 7.0f} } },
			{ PT_ANTR, TMP_ANY, TMP_ANY, 1.0f, DF_WEAK, 3, { {PT_APRT, 0, 0, 0, 1.2f}, {PT_POSI, 0, 0, 900, 2.5f}, {PT_NUE, 0, 0, 0, 7.0f} } },

			// ---------------- LAMB / ALMB ----------------
			{ PT_LAMB, TMP_ANY, TMP_ANY, 0.64f, DF_WEAK, 2, { {PT_HPRT, 0, 0, 0, 2.0f}, {PT_PION, -1, 0, 0, 3.0f} } },
			{ PT_LAMB, TMP_ANY, TMP_ANY, 0.36f, DF_WEAK, 2, { {PT_NTRN, 0, 0, 0, 2.0f}, {PT_PION, 0, 0, 0, 2.8f} } },
			{ PT_ALMB, TMP_ANY, TMP_ANY, 0.64f, DF_WEAK, 2, { {PT_APRT, 0, 0, 0, 2.0f}, {PT_PION, +1, 0, 0, 3.0f} } },
			{ PT_ALMB, TMP_ANY, TMP_ANY, 0.36f, DF_WEAK, 2, { {PT_ANTR, 0, 0, 0, 2.0f}, {PT_PION, 0, 0, 0, 2.8f} } },

			// ---------------- KAON (charged) ----------------
			{ PT_KAON, +1, TMP_ANY, 0.63f, DF_WEAK, 2, { {PT_MUON, +1, 0, 0, 3.0f}, {PT_NUMU, 0, 0, 0, 7.0f} } },
			{ PT_KAON, +1, TMP_ANY, 0.21f, DF_WEAK, 2, { {PT_PION, +1, 0, 0, 2.5f}, {PT_PION, 0, 0, 0, 2.0f} } },
			{ PT_KAON, -1, TMP_ANY, 0.63f, DF_WEAK, 2, { {PT_MUON, -1, 0, 0, 3.0f}, {PT_NUMU, 1, 0, 0, 7.0f} } },
			{ PT_KAON, -1, TMP_ANY, 0.21f, DF_WEAK, 2, { {PT_PION, -1, 0, 0, 2.5f}, {PT_PION, 0, 0, 0, 2.0f} } },

			// ---------------- KAON (neutral KS / KL) ----------------
			// KS: pi+pi- and pi0pi0 (works for both K0 and K0bar; CP mixture)
			{ PT_KAON, 0, 0, 0.69f, DF_WEAK, 2, { {PT_PION, +1, 0, 0, 2.4f}, {PT_PION, -1, 0, 0, 2.4f} } },
			{ PT_KAON, 2, 0, 0.69f, DF_WEAK, 2, { {PT_PION, +1, 0, 0, 2.4f}, {PT_PION, -1, 0, 0, 2.4f} } },
			{ PT_KAON, 0, 0, 0.31f, DF_WEAK, 2, { {PT_PION, 0, 0, 0, 2.2f}, {PT_PION, 0, 0, 0, 2.2f} } },
			{ PT_KAON, 2, 0, 0.31f, DF_WEAK, 2, { {PT_PION, 0, 0, 0, 2.2f}, {PT_PION, 0, 0, 0, 2.2f} } },
			// KL: semileptonic + 3pi (ΔS = ΔQ toy)
			{ PT_KAON, 0, 1, 0.40f, DF_WEAK, 3, { {PT_PION, -1, 0, 0, 2.0f}, {PT_POSI, 0, 0, 900, 2.0f}, {PT_NUE, 0, 0, 0, 6.0f} } },
			{ PT_KAON, 2, 1, 0.40f, DF_WEAK, 3, { {PT_PION, +1, 0, 0, 2.0f}, {PT_ELEC, 0, 0, 900, 2.0f}, {PT_NUE, 1, 0, 0, 6.0f} } },
			{ PT_KAON, 0, 1, 0.27f, DF_WEAK, 3, { {PT_PION, -1, 0, 0, 2.0f}, {PT_MUON, +1, 0, 0, 2.0f}, {PT_NUMU, 0, 0, 0, 6.0f} } },
			{ PT_KAON, 2, 1, 0.27f, DF_WEAK, 3, { {PT_PION, +1, 0, 0, 2.0f}, {PT_MUON, -1, 0, 0, 2.0f}, {PT_NUMU, 1, 0, 0, 6.0f} } },
			{ PT_KAON, 0, 1, 0.33f, DF_WEAK, 3, { {PT_PION, +1, 0, 0, 2.0f}, {PT_PION, -1, 0, 0, 2.0f}, {PT_PION, 0, 0, 0, 1.8f} } },
			{ PT_KAON, 2, 1, 0.33f, DF_WEAK, 3, { {PT_PION, +1, 0, 0, 2.0f}, {PT_PION, -1, 0, 0, 2.0f}, {PT_PION, 0, 0, 0, 1.8f} } },

			// ---------------- WBOS ----------------
			// Leptonic (weights ~1 each)
			{ PT_WBOS, +1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_POSI, 0, 0, 900, 6.0f}, {PT_NUE, 0, 0, 0, 8.0f} } },
			{ PT_WBOS, +1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_MUON, +1, 0, 0, 6.0f}, {PT_NUMU, 0, 0, 0, 8.0f} } },
			{ PT_WBOS, +1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_TAU, +1, 0, 0, 6.0f}, {PT_NUTA, 0, 0, 0, 8.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_ELEC, 0, 0, 900, 6.0f}, {PT_NUE, 1, 0, 0, 8.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_MUON, -1, 0, 0, 6.0f}, {PT_NUMU, 1, 0, 0, 8.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 1.0f, DF_WEAK, 2, { {PT_TAU, -1, 0, 0, 6.0f}, {PT_NUTA, 1, 0, 0, 8.0f} } },
			// Hadronic (weights = 3 * |V_ij|^2; total ~6)
			{ PT_WBOS, +1, TMP_ANY, 2.847f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_UQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ADQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, +1, TMP_ANY, 0.150f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_UQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ASQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, +1, TMP_ANY, 0.00005f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_UQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ABQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, +1, TMP_ANY, 0.150f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_CQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ADQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, +1, TMP_ANY, 2.841f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_CQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ASQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, +1, TMP_ANY, 0.0054f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_CQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ABQR, TMP_COLOR, 0, 30, 7.0f} } },

			{ PT_WBOS, -1, TMP_ANY, 2.847f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_DQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_AUQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 0.150f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_SQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_AUQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 0.00005f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_BQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_AUQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 0.150f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_DQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ACQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 2.841f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_SQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ACQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_WBOS, -1, TMP_ANY, 0.0054f, DF_WEAK | DF_SAME_COLOR, 2, { {PT_BQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ACQR, TMP_COLOR, 0, 30, 7.0f} } },

			// ---------------- ZBOS ----------------
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_ELEC, 0, 0, 900, 6.0f}, {PT_POSI, 0, 0, 900, 6.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_MUON, -1, 0, 0, 6.0f}, {PT_MUON, +1, 0, 0, 6.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_TAU, -1, 0, 0, 6.0f}, {PT_TAU, +1, 0, 0, 6.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 2.0f, DF_NONE, 2, { {PT_NUE, 0, 0, 0, 7.0f}, {PT_NUE, 1, 0, 0, 7.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 2.0f, DF_NONE, 2, { {PT_NUMU, 0, 0, 0, 7.0f}, {PT_NUMU, 1, 0, 0, 7.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 2.0f, DF_NONE, 2, { {PT_NUTA, 0, 0, 0, 7.0f}, {PT_NUTA, 1, 0, 0, 7.0f} } },
			// hadronic-ish (equal-ish weights)
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 5.0f, DF_SAME_COLOR, 2, { {PT_UQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_AUQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 5.0f, DF_SAME_COLOR, 2, { {PT_DQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ADQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 5.0f, DF_SAME_COLOR, 2, { {PT_SQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ASQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 5.0f, DF_SAME_COLOR, 2, { {PT_CQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ACQR, TMP_COLOR, 0, 30, 7.0f} } },
			{ PT_ZBOS, TMP_ANY, TMP_ANY, 5.0f, DF_SAME_COLOR, 2, { {PT_BQRK, TMP_COLOR, 0, 30, 7.0f}, {PT_ABQR, TMP_COLOR, 0, 30, 7.0f} } },

			// ---------------- HIGS ----------------
			{ PT_HIGS, TMP_ANY, TMP_ANY, 58.0f, DF_SAME_COLOR, 2, { {PT_BQRK, TMP_COLOR, 0, 30, 6.0f}, {PT_ABQR, TMP_COLOR, 0, 30, 6.0f} } },
			{ PT_HIGS, TMP_ANY, TMP_ANY, 21.0f, DF_NONE, 2, { {PT_WBOS, +1, 0, 0, 5.0f}, {PT_WBOS, -1, 0, 0, 5.0f} } },
			{ PT_HIGS, TMP_ANY, TMP_ANY, 8.0f, DF_NONE, 2, { {PT_GLUO, 0, 0, 20, 7.0f}, {PT_GLUO, 0, 0, 20, 7.0f} } },
			{ PT_HIGS, TMP_ANY, TMP_ANY, 6.0f, DF_NONE, 2, { {PT_TAU, -1, 0, 0, 5.0f}, {PT_TAU, +1, 0, 0, 5.0f} } },
			{ PT_HIGS, TMP_ANY, TMP_ANY, 3.0f, DF_SAME_COLOR, 2, { {PT_CQRK, TMP_COLOR, 0, 30, 6.0f}, {PT_ACQR, TMP_COLOR, 0, 30, 6.0f} } },
			{ PT_HIGS, TMP_ANY, TMP_ANY, 3.0f, DF_NONE, 2, { {PT_ZBOS, 0, 0, 0, 5.0f}, {PT_ZBOS, 0, 0, 0, 5.0f} } },
			{ PT_HIGS, TMP_ANY, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_PHOT, 0, 0, 680, 8.0f}, {PT_PHOT, 0, 0, 680, 8.0f} } },

			// ---------------- GLBL ----------------
			{ PT_GLBL, TMP_ANY, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_PION, +1, 0, 0, 3.0f}, {PT_PION, -1, 0, 0, 3.0f} } },
			{ PT_GLBL, TMP_ANY, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_PION, 0, 0, 0, 3.0f}, {PT_PION, 0, 0, 0, 3.0f} } },

			// ---------------- Resonances ----------------
			{ PT_RHO, 0, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_PION, +1, 0, 0, 3.0f}, {PT_PION, -1, 0, 0, 3.0f} } },
			{ PT_RHO, +1, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_PION, +1, 0, 0, 3.0f}, {PT_PION, 0, 0, 0, 3.0f} } },
			{ PT_RHO, -1, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_PION, -1, 0, 0, 3.0f}, {PT_PION, 0, 0, 0, 3.0f} } },

			{ PT_OMEG, TMP_ANY, TMP_ANY, 1.0f, DF_NONE, 3, { {PT_PION, +1, 0, 0, 2.5f}, {PT_PION, -1, 0, 0, 2.5f}, {PT_PION, 0, 0, 0, 2.0f} } },
			{ PT_PHI, TMP_ANY, TMP_ANY, 0.5f, DF_NONE, 2, { {PT_KAON, +1, 0, 0, 2.5f}, {PT_KAON, -1, 0, 0, 2.5f} } },
			{ PT_PHI, TMP_ANY, TMP_ANY, 0.5f, DF_NONE, 2, { {PT_KAON, 0, 0, 0, 2.5f}, {PT_KAON, 2, 0, 0, 2.5f} } },

			// Delta baryon: charge state tmp = -1,0,+1,+2
			{ PT_DELT, +2, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_HPRT, 0, 0, 0, 2.0f}, {PT_PION, +1, 0, 0, 3.0f} } },
			{ PT_DELT, +1, TMP_ANY, 0.5f, DF_NONE, 2, { {PT_HPRT, 0, 0, 0, 2.0f}, {PT_PION, 0, 0, 0, 3.0f} } },
			{ PT_DELT, +1, TMP_ANY, 0.5f, DF_NONE, 2, { {PT_NTRN, 0, 0, 0, 2.0f}, {PT_PION, +1, 0, 0, 3.0f} } },
			{ PT_DELT, 0, TMP_ANY, 0.5f, DF_NONE, 2, { {PT_NTRN, 0, 0, 0, 2.0f}, {PT_PION, 0, 0, 0, 3.0f} } },
			{ PT_DELT, 0, TMP_ANY, 0.5f, DF_NONE, 2, { {PT_HPRT, 0, 0, 0, 2.0f}, {PT_PION, -1, 0, 0, 3.0f} } },
			{ PT_DELT, -1, TMP_ANY, 1.0f, DF_NONE, 2, { {PT_NTRN, 0, 0, 0, 2.0f}, {PT_PION, -1, 0, 0, 3.0f} } },
		};

		inline bool ChannelMatches(const DecayChannel &ch, const Particle &p)
		{
			if (p.type != ch.parentType)
				return false;
			if (ch.parentTmp != TMP_ANY && p.tmp != ch.parentTmp)
				return false;
			if (ch.parentTmp2 != TMP_ANY && p.tmp2 != ch.parentTmp2)
				return false;
			return true;
		}

		struct Spawned
		{
			int id = -1;
			Particle particle{}; // staged copy
		};

		inline void ApplyKick2Body(Simulation *sim, int parentI, const Particle &parent, Spawned &a, Spawned &b, float kick)
		{
			float ang = Uniform01(sim, parentI, 0xA11CEu) * 6.283185307f;
			float dx = std::cos(ang);
			float dy = std::sin(ang);

			float m1 = std::max(1.0f, MassMeV(a.particle.type, a.particle.tmp, a.particle.tmp2));
			float m2 = std::max(1.0f, MassMeV(b.particle.type, b.particle.tmp, b.particle.tmp2));

			float v1 = kick * (m2 / (m1 + m2));
			float v2 = kick * (m1 / (m1 + m2));

			a.particle.vx = parent.vx + dx * v1;
			a.particle.vy = parent.vy + dy * v1;
			b.particle.vx = parent.vx - dx * v2;
			b.particle.vy = parent.vy - dy * v2;
		}

		inline void PrepareDaughter(const Particle &parent, const DaughterSpec &spec, int channelColor, Spawned &out)
		{
			out.particle = Particle{};
			out.particle.type = spec.type;
			out.particle.temp = parent.temp;

			out.particle.tmp = spec.tmp;
			out.particle.tmp2 = spec.tmp2;

			if (out.particle.tmp == TMP_COPY_PARENT)
				out.particle.tmp = parent.tmp;
			if (out.particle.tmp == TMP_COLOR)
				out.particle.tmp = channelColor;

			out.particle.life = spec.life;
			if (out.particle.life <= 0)
				out.particle.life = DefaultLifeTicks(out.particle.type, out.particle.tmp, out.particle.tmp2);

			out.particle.tmp3 = 0;
			out.particle.tmp4 = 0;
		}

		inline bool SpawnAllOrRollback(Simulation *sim, int parentI, int x, int y, Particle *parts, const Particle &parent, const DecayChannel &ch, std::array<Spawned, 4> &out)
		{
			// Precompute shared colour for channels that need it.
			int channelColor = 0;
			if (ch.flags & DF_SAME_COLOR)
				channelColor = Between(sim, parentI, 0x434F4C4Fu /*"COLO"*/ + static_cast<uint32_t>(parent.type), 0, COLOR_COUNT - 1);

			for (int k = 0; k < ch.nd; k++)
				PrepareDaughter(parent, ch.d[k], channelColor, out[k]);

			// Conservation gate.
			Particle daughtersTmp[4];
			for (int k = 0; k < ch.nd; k++)
				daughtersTmp[k] = out[k].particle;

			uint32_t cflags = (ch.flags & DF_WEAK) ? CONSERVE_WEAK : CONSERVE_STRONG;
			if (!CheckConservation(parent, daughtersTmp, ch.nd, cflags))
				return false;

			// Allocate particles.
			int created[4] = { -1, -1, -1, -1 };
			for (int k = 0; k < ch.nd; k++)
			{
				int nid = sim->create_part(-3, x, y, out[k].particle.type);
				if (nid < 0)
				{
					for (int j = 0; j < k; j++)
						if (created[j] >= 0)
							sim->kill_part(created[j]);
					return false;
				}
				created[k] = nid;
				out[k].id = nid;
			}

			// Apply per-daughter fields.
			for (int k = 0; k < ch.nd; k++)
			{
				Particle &pp = parts[out[k].id];
				pp.temp = out[k].particle.temp;
				pp.tmp = out[k].particle.tmp;
				pp.tmp2 = out[k].particle.tmp2;
				pp.tmp3 = out[k].particle.tmp3;
				pp.tmp4 = out[k].particle.tmp4;
				pp.life = out[k].particle.life;

				// Special init: gluons need (colour, anticolour)
				if (pp.type == PT_GLUO)
					RandomizeGluonColourPair(pp);
			}

			// Local "string" hint for hadronic decays: keep the two quarks correlated
			// for hadronization without any global scanning.
			if (ch.nd == 2 && (ch.flags & DF_SAME_COLOR) &&
			    IsAnyQuark(parts[out[0].id].type) && IsAnyQuark(parts[out[1].id].type))
			{
				uint32_t sid = Hash32(static_cast<uint32_t>(sim->currentTick) ^
				                    static_cast<uint32_t>(parentI * 0x9e3779b9U) ^
				                    0x53545249U /*"STRI"*/);
				int sid16 = static_cast<int>((sid & 0x7FFFU) + 1U);
				parts[out[0].id].tmp3 = sid16;
				parts[out[1].id].tmp3 = sid16;
				parts[out[0].id].tmp4 = out[1].id;
				parts[out[1].id].tmp4 = out[0].id;
			}

			// Kinematics
			if (ch.nd == 2)
			{
				float kick = std::max(ch.d[0].kick, ch.d[1].kick);
				ApplyKick2Body(sim, parentI, parent, out[0], out[1], kick);
				parts[out[0].id].vx = out[0].particle.vx;
				parts[out[0].id].vy = out[0].particle.vy;
				parts[out[1].id].vx = out[1].particle.vx;
				parts[out[1].id].vy = out[1].particle.vy;
			}
			else
			{
				float px = 0.0f, py = 0.0f;
				for (int k = 0; k < ch.nd; k++)
				{
					float m = std::max(1.0f, MassMeV(out[k].particle.type, out[k].particle.tmp, out[k].particle.tmp2));
					if (k == ch.nd - 1)
						break;
					float ang = Uniform01(sim, parentI, 0x44454341u /*"DECA"*/ + 31u * k) * 6.283185307f;
					float dx = std::cos(ang);
					float dy = std::sin(ang);
					float v = ch.d[k].kick;
					out[k].particle.vx = parent.vx + dx * v;
					out[k].particle.vy = parent.vy + dy * v;
					px += m * (out[k].particle.vx - parent.vx);
					py += m * (out[k].particle.vy - parent.vy);
				}

				int last = ch.nd - 1;
				float mL = std::max(1.0f, MassMeV(out[last].particle.type, out[last].particle.tmp, out[last].particle.tmp2));
				out[last].particle.vx = parent.vx - px / mL;
				out[last].particle.vy = parent.vy - py / mL;

				for (int k = 0; k < ch.nd; k++)
				{
					parts[out[k].id].vx = out[k].particle.vx;
					parts[out[k].id].vy = out[k].particle.vy;
				}
			}

			// Prevent insane velocities (especially for N-body correction).
			for (int k = 0; k < ch.nd; k++)
				ClampSpeed(parts[out[k].id], 0.0f, 14.0f);

			return true;
		}
	}

	bool TryDecay(Simulation *sim, int i, int x, int y, Particle *parts)
	{
		if (!sim || !parts)
			return false;
		if (i < 0 || i >= NPART)
			return false;

		Particle &p = parts[i];
		if (!p.type)
			return false;

		// The engine decrements life; we attempt decays once it reaches 0.
		if (p.life > 0)
			return false;

		if (!TakeBudget(sim, BudgetKind::Decay, 1))
			return false;

		// Gather candidates.
		const DecayChannel *cands[32];
		int nc = 0;
		float wsum = 0.0f;
		for (const auto &ch : gChannels)
		{
			if (!ChannelMatches(ch, p))
				continue;
			if (nc < 32)
				cands[nc++] = &ch;
			wsum += ch.weight;
		}
		if (nc == 0 || wsum <= 0.0f)
			return false;

		// Weighted sample.
		float r = Uniform01(sim, i, 0xDEC0DEu) * wsum;
		const DecayChannel *picked = cands[0];
		for (int k = 0; k < nc; k++)
		{
			r -= cands[k]->weight;
			if (r <= 0.0f)
			{
				picked = cands[k];
				break;
			}
		}

		std::array<Spawned, 4> spawned;
		if (!SpawnAllOrRollback(sim, i, x, y, parts, p, *picked, spawned))
		{
			// If the decay couldn't happen (no particles available), retry later.
			p.life = 2;
			return false;
		}

		sim->kill_part(i);
		return true;
	}
}
