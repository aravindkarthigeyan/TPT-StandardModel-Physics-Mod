#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_PION()
{
	Identifier = "SMOD_PT_PION";
	Name = "PION";
	Colour = PIXPACK(0xFFFFAA);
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
	Description = "Pion (pi). tmp=charge (-1,0,+1). Decays: pi0->2gamma, pi±->mu± + nu_mu.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 3;
	DefaultProperties.tmp = 0;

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

static void spawnPhotonPair(Simulation *sim, int x, int y, float temp, float vx, float vy)
{
	// Create two photons with opposite velocities.
	int p1 = sim->create_part(-3, x, y, PT_PHOT);
	int p2 = sim->create_part(-3, x, y, PT_PHOT);
	if (p1 >= 0)
	{
		sim->parts[p1].temp = temp;
		sim->parts[p1].life = 80;
		sim->parts[p1].ctype = 0x3FFFFFFF;
		sim->parts[p1].vx = vx;
		sim->parts[p1].vy = vy;
	}
	if (p2 >= 0)
	{
		sim->parts[p2].temp = temp;
		sim->parts[p2].life = 80;
		sim->parts[p2].ctype = 0x3FFFFFFF;
		sim->parts[p2].vx = -vx;
		sim->parts[p2].vy = -vy;
	}
}

static int update(UPDATE_FUNC_ARGS)
{
	sm::ClampSpeed(parts[i], 1.0f, 7.0f);

	int q = parts[i].tmp;
	if (q != -1 && q != 0 && q != 1)
		q = 0;

	if (parts[i].life <= 0)
	{
		float temp = parts[i].temp;
		float vx = parts[i].vx;
		float vy = parts[i].vy;

		if (q == 0)
		{
			// pi0 -> gamma gamma
			// Use a random axis if pion is slow.
			if (fabsf(vx) + fabsf(vy) < 0.2f)
			{
				float a = RNG::Ref().between(0, 359) * 3.14159265f / 180.0f;
				vx = 7.0f * cosf(a);
				vy = 7.0f * sinf(a);
			}
			else
			{
				// photons are "faster" than hadrons
				vx *= 1.7f;
				vy *= 1.7f;
			}
			spawnPhotonPair(sim, x, y, temp, vx, vy);
			sim->kill_part(i);
			return 1;
		}
		else
		{
			// pi± -> mu± + nu_mu (or anti-nu_mu)
			int mu = sim->create_part(-3, x, y, PT_MUON);
			if (mu >= 0)
			{
				parts[mu].tmp = q; // +1 => mu+, -1 => mu-
				parts[mu].life = 220;
				parts[mu].temp = temp;
				parts[mu].vx = vx * 0.8f;
				parts[mu].vy = vy * 0.8f;
			}
			int nu = sim->create_part(-3, x, y, PT_NUMU);
			if (nu >= 0)
			{
				// tmp: 0 = neutrino, 1 = antineutrino
				parts[nu].tmp = (q < 0) ? 1 : 0;
				parts[nu].life = 400;
				parts[nu].temp = temp;
				parts[nu].vx = vx * 1.4f;
				parts[nu].vy = vy * 1.4f;
			}
			sim->kill_part(i);
			return 1;
		}
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 70;
	*firer = 255;
	*fireg = 240;
	*fireb = 200;
	*pixel_mode |= FIRE_ADD;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	// Default: neutral pion.
	sim->parts[i].tmp = 0;
	sim->parts[i].life = 1;
	sm::SetRandomVelocity(sim->parts[i], 3.0f);
}
