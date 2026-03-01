#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_GLBL()
{
	Identifier = "SMOD_PT_GLBL";
	Name = "GLBL";
	Colour = PIXPACK(0xAA66FF);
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
	Description = "Glueball (gg-bound state). Decays to pions.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 40;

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

static void spawnPion(Simulation *sim, int x, int y, int charge, float temp, float vx, float vy)
{
	int ni = sim->create_part(-3, x, y, PT_PION);
	if (ni < 0)
		return;
	sim->parts[ni].tmp = charge;
	sim->parts[ni].life = (charge == 0) ? 1 : 3;
	sim->parts[ni].temp = temp;
	sim->parts[ni].vx = vx;
	sim->parts[ni].vy = vy;
}

static int update(UPDATE_FUNC_ARGS)
{
	sm::ClampSpeed(parts[i], 1.0f, 6.0f);

	if (parts[i].life <= 0)
	{
		// Very rough decay model:
		// glueball -> pi+ pi-  OR  pi0 pi0
		bool charged = RNG::Ref().chance(1, 2);
		float basevx = parts[i].vx;
		float basevy = parts[i].vy;
		float temp = parts[i].temp;

		if (charged)
		{
			spawnPion(sim, x, y, +1, temp, basevx + 1.5f, basevy);
			spawnPion(sim, x, y, -1, temp, basevx - 1.5f, basevy);
		}
		else
		{
			spawnPion(sim, x, y, 0, temp, basevx + 1.0f, basevy);
			spawnPion(sim, x, y, 0, temp, basevx - 1.0f, basevy);
		}
		sim->kill_part(i);
		return 1;
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 90;
	*firer = 210;
	*fireg = 120;
	*fireb = 255;
	*pixel_mode |= FIRE_ADD;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = 40;
	sm::SetRandomVelocity(sim->parts[i], 2.5f);
}
