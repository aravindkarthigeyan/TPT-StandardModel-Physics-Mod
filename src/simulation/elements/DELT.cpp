#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS)
{
	// Clamp charge state: -1,0,+1,+2
	if (parts[i].tmp > 2) parts[i].tmp = 2;
	if (parts[i].tmp < -1) parts[i].tmp = -1;

	sm::TryDecay(sim, i, x, y, parts);
	return 0;
}

void Element::Element_DELT()
{
	Identifier = "DEFAULT_PT_DELT";
	Name = "DELT";
	Colour = PIXPACK(0xFFB060);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f;
	AirLoss = 1.00f;
	Loss = 0.00f;
	Collision = 0.00f;
	Gravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.00f;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 0;

	Weight = 1;
	HeatConduct = 0;
	Description = "Delta baryon resonance. Short-lived; decays to nucleon + pion.";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;

	DefaultProperties.life = sm::DefaultLifeTicks(PT_DELT, 1);
	DefaultProperties.tmp = 1; // Delta+

	Update = &update;
}
