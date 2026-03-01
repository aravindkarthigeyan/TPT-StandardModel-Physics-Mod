#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

static void spawnJet(Simulation *sim, int x, int y, float temp, float basevx, float basevy)
{
	// Very simplified hadron collision -> parton shower.
	// Creates a small number of quarks and gluons.
	// Now includes rare strange production and initializes gluon colour pairs.
	int nG = RNG::Ref().between(2, 4);
	int nQ = RNG::Ref().between(2, 4);

	for (int k = 0; k < nG; k++)
	{
		int gi = sim->create_part(-3, x, y, PT_GLUO);
		if (gi < 0)
			break;
		sim->parts[gi].temp = temp;
		float a = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
		sim->parts[gi].vx = basevx * 0.2f + 7.0f * cosf(a);
		sim->parts[gi].vy = basevy * 0.2f + 7.0f * sinf(a);
		sim->parts[gi].life = 20;
		sm::RandomizeGluonColourPair(sim->parts[gi]);
	}
	for (int k = 0; k < nQ; k++)
	{
		// u/d most of the time, rare s.
		int roll = RNG::Ref().between(1, 100);
		int qt = (roll <= 45) ? PT_UQRK : (roll <= 90) ? PT_DQRK : PT_SQRK;
		if (RNG::Ref().chance(1, 3))
			qt = (qt == PT_UQRK) ? PT_AUQR : (qt == PT_DQRK) ? PT_ADQR : PT_ASQR;

		int qi = sim->create_part(-3, x, y, qt);
		if (qi < 0)
			break;
		sim->parts[qi].temp = temp;
		sim->parts[qi].tmp = sm::RandomColor();
		float a = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
		sim->parts[qi].vx = basevx * 0.2f + 6.0f * cosf(a);
		sim->parts[qi].vy = basevy * 0.2f + 6.0f * sinf(a);
		sim->parts[qi].life = sim->elements[qt].DefaultProperties.life;
	}
}

void Element::Element_HPRT()
{
	Identifier = "SMOD_PT_HPRT";
	Name = "HPRT";
	Colour = PIXPACK(0xFF4444);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = -0.99f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	Weight = -1;

	HeatConduct = 0;
	Description = "Hadronic proton (uud). Strongly interacting. High-energy collisions can create quark/gluon jets.";

	Properties = TYPE_ENERGY;
	DefaultProperties.life = 0; // stable

	LowPressure = IPL;
	LowPressureTransition = NT;
	HighPressure = IPH;
	HighPressureTransition = NT;
	LowTemperature = ITL;
	LowTemperatureTransition = NT;
	HighTemperature = ITH;
	HighTemperatureTransition = NT;

	Update = &update;
	Graphics = &graphics;
	Create = &create;
}

static int update(UPDATE_FUNC_ARGS)
{
	sm::ClampSpeed(parts[i], 0.8f, 7.0f);

	// Annihilation with antimatter nucleons (APRT or ANTR) in the neighborhood.
	for (int rx = -1; rx <= 1; rx++)
	for (int ry = -1; ry <= 1; ry++)
	{
		if (!rx && !ry)
			continue;
		int nx = x + rx, ny = y + ry;
		if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
			continue;
		int r = sim->photons[ny][nx];
		if (!r)
			continue;
		int rt = TYP(r);
		int rid = ID(r);
		if (rid == i)
			continue;
		if ((rt == PT_APRT || rt == PT_ANTR) && parts[rid].type == rt)
		{
			// p + pbar -> pions/photons
			for (int k = 0; k < 3; k++)
			{
				int pi = sim->create_part(-3, x, y, PT_PION);
				if (pi >= 0)
				{
					// random charge with total ~0 on average
					parts[pi].tmp = RNG::Ref().between(-1, 1);
					parts[pi].life = (parts[pi].tmp == 0) ? 1 : 3;
					parts[pi].temp = parts[i].temp;
					sm::SetRandomVelocity(parts[pi], 5.0f);
				}
			}
			sim->kill_part(rid);
			sim->kill_part(i);
			return 1;
		}
	}

	// High-energy nucleon-nucleon collision -> jets.
	if (RNG::Ref().chance(1, 8))
	{
		for (int rx = -1; rx <= 1; rx++)
		for (int ry = -1; ry <= 1; ry++)
		{
			if (!rx && !ry)
				continue;
			int nx = x + rx, ny = y + ry;
			if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
				continue;
			int r = sim->photons[ny][nx];
			if (!r)
				continue;
			int rt = TYP(r);
			int rid = ID(r);
			if (rid == i)
				continue;
			if ((rt == PT_HPRT || rt == PT_NTRN) && parts[rid].type == rt)
			{
				float v1 = parts[i].vx * parts[i].vx + parts[i].vy * parts[i].vy;
				float v2 = parts[rid].vx * parts[rid].vx + parts[rid].vy * parts[rid].vy;
				if (v1 + v2 > 30.0f) // threshold
				{
					spawnJet(sim, x, y, parts[i].temp, parts[i].vx + parts[rid].vx, parts[i].vy + parts[rid].vy);
					sim->pv[y/CELL][x/CELL] += 2.0f * CFDS;
					sim->kill_part(rid);
					sim->kill_part(i);
					return 1;
				}
			}
		}
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 50;
	*firer = 255;
	*fireg = 120;
	*fireb = 120;
	*pixel_mode |= FIRE_BLEND;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	// Protons created directly are given a modest speed.
	sim->parts[i].life = 0;
	sm::SetRandomVelocity(sim->parts[i], 2.0f);
}
