#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_WBOS()
{
	Identifier = "SMOD_PT_WBOS";
	Name = "WBOS";
	Colour = PIXPACK(0xFFFF66);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = -0.99f;
	Gravity = 0.0f;
	NewtonianGravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	Weight = -1;

	HeatConduct = 0;
	Description = "W boson. tmp=+1 W+, tmp=-1 W-. Very short-lived; decays to lepton+neutrino or quark pairs (CKM-weighted).";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 6;
	DefaultProperties.tmp = +1;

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
	sm::ClampSpeed(parts[i], 2.0f, 10.0f);
	parts[i].tmp = (parts[i].tmp >= 0) ? +1 : -1;

	if (sm::TryDecay(sim, i, x, y, parts))
		return 1;
	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 90;
	*firer = 255;
	*fireg = 255;
	*fireb = 120;
	*pixel_mode |= FIRE_ADD;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].tmp = +1;
	sim->parts[i].life = sm::DefaultLifeTicks(PT_WBOS, sim->parts[i].tmp, 0);
	sm::SetRandomVelocity(sim->parts[i], 5.0f);
}
