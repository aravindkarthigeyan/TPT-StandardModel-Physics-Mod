#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_MUON()
{
	Identifier = "SMOD_PT_MUON";
	Name = "MUON";
	Colour = PIXPACK(0x55FF55);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = -0.99f;
	Gravity = 0.0f;
	NewtonianGravity = 0.01f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	Weight = -1;

	HeatConduct = 0;
	Description = "Muon. tmp=charge (+1 mu+, -1 mu-). Decays are handled centrally.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 220;
	DefaultProperties.tmp = -1;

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
	sm::ClampSpeed(parts[i], 1.0f, 7.0f);
	parts[i].tmp = (parts[i].tmp >= 0) ? +1 : -1;

	if (sm::TryDecay(sim, i, x, y, parts))
		return 1;

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 70;
	*firer = 100;
	*fireg = 255;
	*fireb = 100;
	*pixel_mode |= FIRE_BLEND;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].tmp = -1;
	sim->parts[i].life = sm::DefaultLifeTicks(PT_MUON, sim->parts[i].tmp, 0);
	sm::SetRandomVelocity(sim->parts[i], 3.0f);
}
