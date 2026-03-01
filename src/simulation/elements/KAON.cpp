#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_KAON()
{
	Identifier = "SMOD_PT_KAON";
	Name = "KAON";
	Colour = PIXPACK(0xAAFFAA);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = -0.99f;
	Gravity = 0.0f;
	NewtonianGravity = 0.05f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	Weight = -1;

	HeatConduct = 0;
	Description = "Kaon (K). tmp encodes charge/state: +1=K+, -1=K-, 0=K0, 2=K0bar. tmp2: neutral component 0=KS, 1=KL. Neutral kaons mix (K0<->K0bar) and then decay.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 120;
	DefaultProperties.tmp = 0;
	DefaultProperties.tmp2 = 0;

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

static inline void normaliseKaonState(Particle &p)
{
	// Allowed: -1, 0, +1, 2 (K0bar)
	int t = p.tmp;
	if (t == -1 || t == 0 || t == 1 || t == 2)
		p.tmp = t;
	else
		p.tmp = 0;

	// Neutral component (KS/KL) stored in tmp2.
	if (p.tmp == 0 || p.tmp == 2)
	{
		if (p.tmp2 != 0 && p.tmp2 != 1)
			p.tmp2 = RNG::Ref().chance(1, 2) ? 0 : 1;
	}
	else
	{
		p.tmp2 = 0;
	}
}

static int update(UPDATE_FUNC_ARGS)
{
	sm::ClampSpeed(parts[i], 0.8f, 7.5f);

	normaliseKaonState(parts[i]);

	// Neutral kaon mixing (very simplified):
	// flip between K0 and K0bar with a component-dependent timescale.
	if (parts[i].tmp == 0 || parts[i].tmp == 2)
	{
		parts[i].tmp3 = (parts[i].tmp3 + 1) & 0x7FFFFFFF;

		int denom = (parts[i].tmp2 == 0) ? 18 : 50; // KS mixes faster than KL
		if (RNG::Ref().chance(1, denom))
			parts[i].tmp = (parts[i].tmp == 0) ? 2 : 0;
	}

	// Decays are handled centrally.
	if (sm::TryDecay(sim, i, x, y, parts))
		return 1;

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 50;
	*firer = 180;
	*fireg = 255;
	*fireb = 180;
	*pixel_mode |= FIRE_BLEND;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	// Default: neutral kaon (K0) as an equal KS/KL mixture.
	sim->parts[i].tmp = 0;
	sim->parts[i].tmp2 = RNG::Ref().chance(1, 2) ? 0 : 1;
	sim->parts[i].tmp3 = 0;
	sim->parts[i].life = sm::DefaultLifeTicks(PT_KAON, sim->parts[i].tmp, sim->parts[i].tmp2);
	sm::SetRandomVelocity(sim->parts[i], 2.2f);
}
