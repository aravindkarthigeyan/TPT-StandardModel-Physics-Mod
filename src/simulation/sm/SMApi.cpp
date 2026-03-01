#include "simulation/sm/SMInternal.h"

namespace sm
{
	namespace
	{
		struct SMBudgetState
		{
			int lastTick = -1;
			int decayBudget = 0;
			int interactionBudget = 0;
			int hadronizeBudget = 0;
		};

		SMBudgetState gBudget;

		constexpr int DECAY_BUDGET_PER_TICK = 2000;
		constexpr int INTERACTION_BUDGET_PER_TICK = 1000;
		constexpr int HADRONIZE_BUDGET_PER_TICK = 700;
	}

	void BeginSimTick(Simulation *sim)
	{
		if (!sim)
			return;
		if (gBudget.lastTick == sim->currentTick)
			return;
		gBudget.lastTick = sim->currentTick;
		gBudget.decayBudget = DECAY_BUDGET_PER_TICK;
		gBudget.interactionBudget = INTERACTION_BUDGET_PER_TICK;
		gBudget.hadronizeBudget = HADRONIZE_BUDGET_PER_TICK;
	}

	bool TakeBudget(Simulation *sim, BudgetKind kind, int cost)
	{
		if (!sim)
			return true;
		BeginSimTick(sim);
		if (cost <= 0)
			return true;

		int *bucket = nullptr;
		switch (kind)
		{
		case BudgetKind::Decay:
			bucket = &gBudget.decayBudget;
			break;
		case BudgetKind::Interaction:
			bucket = &gBudget.interactionBudget;
			break;
		case BudgetKind::Hadronize:
			bucket = &gBudget.hadronizeBudget;
			break;
		default:
			bucket = &gBudget.interactionBudget;
			break;
		}

		if (*bucket < cost)
			return false;
		*bucket -= cost;
		return true;
	}

	int RandomColor()
	{
		return RNG::Ref().between(0, COLOR_COUNT - 1);
	}

	void RandomizeGluonColourPair(Particle &p)
	{
		int c = RNG::Ref().between(0, COLOR_COUNT - 1);
		int a = RNG::Ref().between(0, COLOR_COUNT - 1);
		if (a == c)
			a = (a + 1) % COLOR_COUNT;
		p.tmp = c;
		p.tmp2 = a;
	}

	void SetRandomVelocity(Particle &p, float speed)
	{
		float a = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
		p.vx = speed * std::cos(a);
		p.vy = speed * std::sin(a);
	}

	void ClampSpeed(Particle &p, float minSpeed, float maxSpeed)
	{
		float v2 = p.vx * p.vx + p.vy * p.vy;
		if (v2 <= 0.000001f)
			return;
		float v = std::sqrt(v2);
		if (v < minSpeed)
		{
			float s = minSpeed / v;
			p.vx *= s;
			p.vy *= s;
		}
		else if (v > maxSpeed)
		{
			float s = maxSpeed / v;
			p.vx *= s;
			p.vy *= s;
		}
	}

	bool DecodePMAP(const Particle *parts, int r, int &id, int &type)
	{
		if (!r)
			return false;
		id = ID(r);
		type = TYP(r);
		if (id < 0 || id >= NPART)
			return false;
		if (type <= 0 || type >= PT_NUM)
			return false;
		if (!parts[id].type)
			return false;
		if (parts[id].type != type)
			return false;
		return true;
	}

	int GraphicsQuarkColour(GRAPHICS_FUNC_ARGS)
	{
		*firea = 40;
		if (cpart->tmp == COLOR_RED)
		{
			*firer = 255;
			*fireg = 80;
			*fireb = 80;
		}
		else if (cpart->tmp == COLOR_GREEN)
		{
			*firer = 80;
			*fireg = 255;
			*fireb = 80;
		}
		else
		{
			*firer = 80;
			*fireg = 80;
			*fireb = 255;
		}
		*pixel_mode |= FIRE_BLEND;
		return 1;
	}
}
