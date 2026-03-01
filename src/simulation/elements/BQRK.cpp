#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_BQRK()
{
	Identifier = "SMOD_PT_BQRK";
	Name = "BQRK";
	Colour = PIXPACK(0xCCAAFF);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = -0.99f;
	Gravity = 0.0f;
	NewtonianGravity = 0.02f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	Weight = -1;

	HeatConduct = 0;
	Description = "Bottom quark (b). Heavy; weakly decays via W with CKM-like weights. tmp=color (0..2).";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 80;
	DefaultProperties.tmp = 0; // colour / anticolour (0..2)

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
	return sm::UpdateQuarkCommon(UPDATE_FUNC_SUBCALL_ARGS);
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	return sm::GraphicsQuarkColour(GRAPHICS_FUNC_SUBCALL_ARGS);
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].tmp = sm::RandomColor();
	sim->parts[i].life = 80;
	sm::SetRandomVelocity(sim->parts[i], 3.0f);
}
