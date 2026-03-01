#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_LAMB()
{
	Identifier = "SMOD_PT_LAMB";
	Name = "LAMB";
	Colour = PIXPACK(0xBBDDEE);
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
	Description = "Lambda baryon (uds). Weakly decays to p+pi- or n+pi0 (simplified).";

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

static void spawnPion(Simulation *sim, Particle *parts, int x, int y, int q, float temp, float vx, float vy)
{
	int p = sim->create_part(-3, x, y, PT_PION);
	if (p >= 0)
	{
		parts[p].tmp = q;
		parts[p].life = (q == 0) ? 1 : 3;
		parts[p].temp = temp;
		parts[p].vx = vx;
		parts[p].vy = vy;
	}
}

static void spawnAnnihilationBurst(Simulation *sim, Particle *parts, int x, int y, float temp)
{
	for (int k = 0; k < 4; k++)
	{
		int pi = sim->create_part(-3, x, y, PT_PION);
		if (pi >= 0)
		{
			parts[pi].tmp = RNG::Ref().between(-1, 1);
			parts[pi].life = (parts[pi].tmp == 0) ? 1 : 3;
			parts[pi].temp = temp;
			sm::SetRandomVelocity(parts[pi], 5.0f);
		}
	}
	// Small electromagnetic component for visibility.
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

	// Baryon-antibaryon annihilation (simplified).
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
		if (rt == PT_ALMB || rt == PT_APRT || rt == PT_ANTR)
		{
			spawnAnnihilationBurst(sim, parts, x, y, parts[i].temp);
			sim->kill_part(rid);
			sim->kill_part(i);
			return 1;
		}
	}

	if (parts[i].life <= 0)
	{
		float temp = parts[i].temp;
		float vx = parts[i].vx;
		float vy = parts[i].vy;

		int roll = RNG::Ref().between(1, 100);
		if (roll <= 64)
		{
			// Λ -> p + π-
			int p = sim->create_part(-3, x, y, PT_HPRT);
			if (p >= 0)
			{
				parts[p].temp = temp;
				parts[p].vx = vx * 0.8f;
				parts[p].vy = vy * 0.8f;
			}
			spawnPion(sim, parts, x, y, -1, temp, vx * 0.8f, vy * 0.8f);
		}
		else
		{
			// Λ -> n + π0
			int n = sim->create_part(-3, x, y, PT_NTRN);
			if (n >= 0)
			{
				parts[n].temp = temp;
				parts[n].vx = vx * 0.8f;
				parts[n].vy = vy * 0.8f;
				parts[n].life = 6000; // long-ish free neutron
			}
			spawnPion(sim, parts, x, y, 0, temp, vx * 0.8f, vy * 0.8f);
		}

		sim->kill_part(i);
		return 1;
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 70;
	*firer = 170;
	*fireg = 220;
	*fireb = 255;
	*pixel_mode |= FIRE_ADD;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = 1200;
	sm::SetRandomVelocity(sim->parts[i], 2.0f);
}
