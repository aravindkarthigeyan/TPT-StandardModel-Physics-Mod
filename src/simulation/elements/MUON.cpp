#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_MUON()
{
	Identifier = "SMOD_PT_MUON";
	Name = "MUON";
	Colour = PIXPACK(0x88FFEE);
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
	Description = "Muon (mu). tmp=charge (+1/-1). Decays: mu- -> e- + anti-nu_e + nu_mu, mu+ -> e+ + nu_e + anti-nu_mu.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 220;
	DefaultProperties.tmp = -1; // default to mu-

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
	sm::ClampSpeed(parts[i], 0.8f, 6.5f);

	int q = parts[i].tmp;
	if (q >= 0)
		q = +1;
	else
		q = -1;

	if (parts[i].life <= 0)
	{
		float temp = parts[i].temp;
		float vx = parts[i].vx;
		float vy = parts[i].vy;

		// Lepton
		if (q < 0)
		{
			int e = sim->create_part(-3, x, y, PT_ELEC);
			if (e >= 0)
			{
				parts[e].temp = temp;
				parts[e].vx = vx * 1.1f;
				parts[e].vy = vy * 1.1f;
				parts[e].life = 680;
			}
		}
		else
		{
			int e = sim->create_part(-3, x, y, PT_POSI);
			if (e >= 0)
			{
				parts[e].temp = temp;
				parts[e].vx = vx * 1.1f;
				parts[e].vy = vy * 1.1f;
				parts[e].life = 680;
			}
		}

		// Neutrinos
		int nue = sim->create_part(-3, x, y, PT_NUE);
		if (nue >= 0)
		{
			parts[nue].tmp = (q < 0) ? 1 : 0; // mu- emits anti-nu_e
			parts[nue].life = 600;
			parts[nue].temp = temp;
			parts[nue].vx = vx * 1.6f + RNG::Ref().between(-10, 10) * 0.05f;
			parts[nue].vy = vy * 1.6f + RNG::Ref().between(-10, 10) * 0.05f;
		}
		int numu = sim->create_part(-3, x, y, PT_NUMU);
		if (numu >= 0)
		{
			parts[numu].tmp = (q < 0) ? 0 : 1; // mu+ emits anti-nu_mu
			parts[numu].life = 600;
			parts[numu].temp = temp;
			parts[numu].vx = vx * 1.6f + RNG::Ref().between(-10, 10) * 0.05f;
			parts[numu].vy = vy * 1.6f + RNG::Ref().between(-10, 10) * 0.05f;
		}

		sim->kill_part(i);
		return 1;
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*firea = 60;
	*firer = 160;
	*fireg = 255;
	*fireb = 240;
	*pixel_mode |= FIRE_BLEND;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	// Default to mu- when drawn. Use PROP tool to set tmp=+1 for mu+.
	sim->parts[i].tmp = -1;
	sim->parts[i].life = 220;
	sm::SetRandomVelocity(sim->parts[i], 2.5f);
}
