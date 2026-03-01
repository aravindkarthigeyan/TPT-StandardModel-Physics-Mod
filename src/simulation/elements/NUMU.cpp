#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_NUMU()
{
	Identifier = "SMOD_PT_NUMU";
	Name = "NUMU";
	Colour = PIXPACK(0xDDAAFF);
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
	Description = "Muon neutrino. tmp: 0=nu_mu, 1=anti-nu_mu. Nearly non-interacting; passes through matter.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 600;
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

static int update(UPDATE_FUNC_ARGS)
{
	sm::ClampSpeed(parts[i], 6.0f, 12.0f);
	parts[i].tmp = parts[i].tmp ? 1 : 0;

	// Rare interaction with matter.
	int under = pmap[y][x];
	if (under && RNG::Ref().chance(1, 30000))
	{
		int uid = ID(under);
		parts[uid].temp = restrict_flt(parts[uid].temp + 15.0f, MIN_TEMP, MAX_TEMP);
		// Very rarely produce a muon (charged current interaction)
		if (RNG::Ref().chance(1, 20))
		{
			int mu = sim->create_part(-3, x, y, PT_MUON);
			if (mu >= 0)
			{
				parts[mu].tmp = parts[i].tmp ? +1 : -1; // anti-nu_mu tends to produce mu+
				parts[mu].life = 220;
				parts[mu].temp = parts[i].temp;
				parts[mu].vx = parts[i].vx * 0.3f;
				parts[mu].vy = parts[i].vy * 0.3f;
			}
		}
		sim->kill_part(i);
		return 1;
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 30;
	*firer = 200;
	*fireg = 140;
	*fireb = 255;
	*pixel_mode |= FIRE_ADD;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].tmp = 0;
	sim->parts[i].life = 600;
	sm::SetRandomVelocity(sim->parts[i], 10.0f);
}
