#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_ANTR()
{
	Identifier = "SMOD_PT_ANTR";
	Name = "ANTR";
	Colour = PIXPACK(0x999999);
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
	Description = "Anti-neutron. Beta-decay (charge conjugate): nbar -> pbar + e+ + nu_e. Also annihilates with baryons.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 53000;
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
	sm::ClampSpeed(parts[i], 0.6f, 6.5f);

	// Annihilation with neutron/proton
	for (int rx = -1; rx <= 1; rx++)
	for (int ry = -1; ry <= 1; ry++)
	{
		if (!rx && !ry)
			continue;
		int nx = x + rx, ny = y + ry;
		if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
			continue;
		int r = sim->photons[ny][nx];
		if (!r)
			continue;
		int rt = TYP(r);
		int ri = ID(r);
		if (ri < 0 || ri >= NPART)
			continue;
		if (rt == PT_NTRN || rt == PT_HPRT)
		{
			for (int k = 0; k < 10; k++)
			{
				int pi = sim->create_part(-3, x, y, PT_PION);
				if (pi >= 0)
				{
					int q = RNG::Ref().between(-1, 1);
					parts[pi].tmp = q;
					parts[pi].life = sm::DefaultLifeTicks(PT_PION, q, 0);
					parts[pi].temp = parts[i].temp;
					sm::SetRandomVelocity(parts[pi], 7.0f);
				}
			}
			sim->kill_part(i);
			sim->kill_part(ri);
			return 1;
		}
	}

	// Centralized beta decay
	if (sm::TryDecay(sim, i, x, y, parts))
		return 1;

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 40;
	*firer = 160;
	*fireg = 160;
	*fireb = 160;
	*pixel_mode |= FIRE_BLEND;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = sm::DefaultLifeTicks(PT_ANTR, 0, 0);
	sim->parts[i].tmp = 0;
	sm::SetRandomVelocity(sim->parts[i], 1.5f);
}
