#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_ALMB()
{
	Identifier = "SMOD_PT_ALMB";
	Name = "ALMB";
	Colour = PIXPACK(0xEEBBDD);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = -0.99f;
	Gravity = 0.0f;
	NewtonianGravity = 0.08f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	Weight = -1;

	HeatConduct = 0;
	Description = "Anti-lambda baryon. Weakly decays to pbar+pi+ or nbar+pi0 (simplified).";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 1200;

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

static void spawnAnnihilationBurst(Simulation *sim, Particle *parts, int x, int y, float temp)
{
	for (int k = 0; k < 4; k++)
	{
		int pi = sim->create_part(-3, x, y, PT_PION);
		if (pi >= 0)
		{
			int q = RNG::Ref().between(-1, 1);
			parts[pi].tmp = q;
			parts[pi].life = sm::DefaultLifeTicks(PT_PION, q, 0);
			parts[pi].temp = temp;
			sm::SetRandomVelocity(parts[pi], 5.0f);
		}
	}
	if (RNG::Ref().chance(1, 2))
	{
		int g = sim->create_part(-3, x, y, PT_PHOT);
		if (g >= 0)
		{
			parts[g].temp = temp;
			sm::SetRandomVelocity(parts[g], 7.0f);
		}
	}
}

static int update(UPDATE_FUNC_ARGS)
{
	sm::ClampSpeed(parts[i], 0.3f, 6.0f);

	for (int rx = -1; rx <= 1; rx++)
	for (int ry = -1; ry <= 1; ry++)
	{
		if (!rx && !ry)
			continue;
		int nx = x + rx, ny = y + ry;
		if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
			continue;

		int rid, rt;
		if (!sm::DecodePMAP(parts, sim->photons[ny][nx], rid, rt) || rid == i)
			continue;
		if (rt == PT_LAMB || rt == PT_HPRT || rt == PT_NTRN)
		{
			spawnAnnihilationBurst(sim, parts, x, y, parts[i].temp);
			sim->kill_part(rid);
			sim->kill_part(i);
			return 1;
		}
	}

	if (sm::TryDecay(sim, i, x, y, parts))
		return 1;
	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 70;
	*firer = 255;
	*fireg = 180;
	*fireb = 220;
	*pixel_mode |= FIRE_ADD;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = sm::DefaultLifeTicks(PT_ALMB, 0, 0);
	sm::SetRandomVelocity(sim->parts[i], 2.0f);
}
