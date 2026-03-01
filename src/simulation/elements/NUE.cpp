#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_NUE()
{
	Identifier = "SMOD_PT_NUE";
	Name = "NUE";
	Colour = PIXPACK(0xAADDFF);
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
	Description = "Electron neutrino. tmp: 0=nu_e, 1=anti-nu_e. Nearly non-interacting; passes through matter.";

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
	// keep neutrinos fast
	sm::ClampSpeed(parts[i], 6.0f, 12.0f);

	parts[i].tmp = parts[i].tmp ? 1 : 0;

	// Extremely rare interaction with matter.
	int under = pmap[y][x];
	if (under && RNG::Ref().chance(1, 20000))
	{
		int uid = ID(under);
		// Deposit a tiny bit of heat and (very rarely) make a lepton.
		parts[uid].temp = restrict_flt(parts[uid].temp + 10.0f, MIN_TEMP, MAX_TEMP);
		if (RNG::Ref().chance(1, 5))
		{
			int lep = sim->create_part(-3, x, y, parts[i].tmp ? PT_POSI : PT_ELEC);
			if (lep >= 0)
			{
				parts[lep].temp = parts[i].temp;
				parts[lep].vx = parts[i].vx * 0.5f;
				parts[lep].vy = parts[i].vy * 0.5f;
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
	*firer = 120;
	*fireg = 200;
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
