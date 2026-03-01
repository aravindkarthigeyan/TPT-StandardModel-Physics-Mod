#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_ANTR()
{
	Identifier = "SMOD_PT_ANTR";
	Name = "ANTR";
	Colour = PIXPACK(0x99CCFF);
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
	Description = "Anti-neutron (u-bar d-bar d-bar). Beta-decay: nbar -> pbar + e+ + nu_e. Annihilates with nucleons.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 53000;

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

	// Annihilation with matter nucleons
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
		int rid = ID(r);
		if (rid == i)
			continue;
		if ((rt == PT_HPRT || rt == PT_NTRN) && parts[rid].type == rt)
		{
			for (int k = 0; k < 3; k++)
			{
				int pi = sim->create_part(-3, x, y, PT_PION);
				if (pi >= 0)
				{
					parts[pi].tmp = RNG::Ref().between(-1, 1);
					parts[pi].life = (parts[pi].tmp == 0) ? 1 : 3;
					parts[pi].temp = parts[i].temp;
					sm::SetRandomVelocity(parts[pi], 5.0f);
				}
			}
			sim->kill_part(rid);
			sim->kill_part(i);
			return 1;
		}
	}

	// Beta decay (anti-neutron)
	if (parts[i].life <= 0)
	{
		float temp = parts[i].temp;
		float vx = parts[i].vx;
		float vy = parts[i].vy;

		int p = sim->create_part(-3, x, y, PT_APRT);
		if (p >= 0)
		{
			parts[p].temp = temp;
			parts[p].vx = vx * 0.9f;
			parts[p].vy = vy * 0.9f;
		}
		int e = sim->create_part(-3, x, y, PT_POSI);
		if (e >= 0)
		{
			parts[e].temp = temp;
			parts[e].vx = vx * 1.2f + RNG::Ref().between(-10, 10) * 0.05f;
			parts[e].vy = vy * 1.2f + RNG::Ref().between(-10, 10) * 0.05f;
			parts[e].life = 680;
		}
		int nu = sim->create_part(-3, x, y, PT_NUE);
		if (nu >= 0)
		{
			parts[nu].tmp = 0; // nu_e
			parts[nu].temp = temp;
			parts[nu].vx = vx * 1.6f + RNG::Ref().between(-10, 10) * 0.05f;
			parts[nu].vy = vy * 1.6f + RNG::Ref().between(-10, 10) * 0.05f;
			parts[nu].life = 600;
		}

		sim->kill_part(i);
		return 1;
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 50;
	*firer = 130;
	*fireg = 200;
	*fireb = 255;
	*pixel_mode |= FIRE_BLEND;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].life = 53000;
	sm::SetRandomVelocity(sim->parts[i], 1.8f);
}
