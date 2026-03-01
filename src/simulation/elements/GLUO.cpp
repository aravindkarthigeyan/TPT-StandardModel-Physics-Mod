#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_GLUO()
{
	Identifier = "SMOD_PT_GLUO";
	Name = "GLUO";
	Colour = PIXPACK(0xDDDDDD);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = -0.99f;
	Gravity = 0.0f;
	NewtonianGravity = 0.03f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;
	Weight = -1;

	HeatConduct = 0;
	Description = "Gluon (g). Carries (colour, anticolour) in (tmp,tmp2). Exchanges colour with quarks. Short-lived (confinement).";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 20;
	DefaultProperties.tmp = 0;
	DefaultProperties.tmp2 = 1;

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
	sm::ClampSpeed(parts[i], 2.0f, 8.0f);

	// If two gluons meet, they can form a glueball.
	for (int rx = -1; rx <= 1; rx++)
	for (int ry = -1; ry <= 1; ry++)
	{
		if (!rx && !ry)
			continue;
		int nx = x + rx, ny = y + ry;
		if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
			continue;

		int r = sim->photons[ny][nx];
		int rid, rt;
		if (!sm::DecodePMAP(parts, r, rid, rt))
			continue;
		if (rid == i)
			continue;

		if (rt == PT_GLUO && rid > i && RNG::Ref().chance(1, 4))
		{
			int gb = sim->create_part(-3, x, y, PT_GLBL);
			if (gb < 0)
				continue;
			parts[gb].temp = parts[i].temp;
			parts[gb].vx = 0.5f * (parts[i].vx + parts[rid].vx);
			parts[gb].vy = 0.5f * (parts[i].vy + parts[rid].vy);
			parts[gb].life = 40;
			sim->kill_part(rid);
			sim->kill_part(i);
			return 1;
		}

		// Colour exchange with a nearby quark/antiquark.
		if (sm::IsAnyQuark(rt) && RNG::Ref().chance(1, 2))
		{
			bool anti = sm::IsAnti(rt);

			// This gluon carries (colour=a, anticolour=b).
			// Quark with colour=b can absorb and become colour=a.
			// Anti-quark with anticolour=a can absorb and become anticolour=b.
			if (!anti)
			{
				if (parts[rid].tmp == parts[i].tmp2)
				{
					parts[rid].tmp = parts[i].tmp;
					sim->kill_part(i);
					return 1;
				}
			}
			else
			{
				if (parts[rid].tmp == parts[i].tmp)
				{
					parts[rid].tmp = parts[i].tmp2;
					sim->kill_part(i);
					return 1;
				}
			}
		}
	}

	// End of confinement time: hadronize into a glueball.
	if (parts[i].life <= 0)
	{
		int gb = sim->create_part(-3, x, y, PT_GLBL);
		if (gb < 0)
			return 0;
		parts[gb].temp = parts[i].temp;
		parts[gb].vx = parts[i].vx;
		parts[gb].vy = parts[i].vy;
		parts[gb].life = 40;
		sim->kill_part(i);
		return 1;
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 60;
	*firer = 220;
	*fireg = 220;
	*fireb = 255;
	*pixel_mode |= FIRE_ADD;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = 20;
	sm::RandomizeGluonColourPair(sim->parts[i]);
	sm::SetRandomVelocity(sim->parts[i], 4.5f);
}
