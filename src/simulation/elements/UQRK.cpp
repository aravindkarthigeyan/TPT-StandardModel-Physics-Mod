#include "simulation/ElementCommon.h"
#include "simulation/SMPhysics.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_UQRK()
{
	Identifier = "SMOD_PT_UQRK";
	Name = "UQRK";
	Colour = PIXPACK(0xFF6666);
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
	Description = "Up quark (u). Not observed free: quickly hadronizes into mesons/baryons. tmp=color (0..2).";

	Properties = TYPE_ENERGY | PROP_LIFE_DEC;
	DefaultProperties.life = 30; // confinement timescale (game ticks)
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

static bool hasNearbyGluon(Simulation *sim, int x, int y)
{
	for (int rx = -1; rx <= 1; rx++)
	for (int ry = -1; ry <= 1; ry++)
	{
		if (!rx && !ry)
			continue;
		int nx = x + rx, ny = y + ry;
		if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
			continue;
		int r = sim->photons[ny][nx];
		if (r && TYP(r) == PT_GLUO)
			return true;
	}
	return false;
}

static int tryHadronizeMeson(UPDATE_FUNC_ARGS)
{
	// Try to bind with a nearby antiquark into a pion.
	int myColor = parts[i].tmp;
	for (int rx = -2; rx <= 2; rx++)
	for (int ry = -2; ry <= 2; ry++)
	{
		if (!rx && !ry)
			continue;
		int nx = x + rx, ny = y + ry;
		if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
			continue;
		int r = sim->photons[ny][nx];
		if (!r)
			continue;
		int id = ID(r);
		if (id == i)
			continue;
		int rt = TYP(r);
		if (!sm::IsAntiQuark(rt))
			continue;
		if (parts[id].type != rt)
			continue;

		// Require color/anticolor match to make a color singlet. Allow nearby gluons to relax this.
		if (parts[id].tmp != myColor && !hasNearbyGluon(sim, x, y))
			continue;

		int ni = sim->create_part(-3, x, y, PT_PION);
		if (ni < 0)
			return 0;
		parts[ni].tmp = sm::PionChargeFromPair(PT_UQRK, rt);
		parts[ni].life = (parts[ni].tmp == 0) ? 1 : 3;
		parts[ni].temp = parts[i].temp;
		parts[ni].vx = 0.5f * (parts[i].vx + parts[id].vx);
		parts[ni].vy = 0.5f * (parts[i].vy + parts[id].vy);

		sim->kill_part(id);
		sim->kill_part(i);
		return 1;
	}
	return 0;
}

static int tryHadronizeBaryon(UPDATE_FUNC_ARGS)
{
	// Try to find two nearby quarks (u/d) and make a proton/neutron.
	int qId1 = -1, qId2 = -1;
	int t1 = 0, t2 = 0;
	for (int rx = -2; rx <= 2; rx++)
	for (int ry = -2; ry <= 2; ry++)
	{
		if (!rx && !ry)
			continue;
		int nx = x + rx, ny = y + ry;
		if (nx < 0 || ny < 0 || nx >= XRES || ny >= YRES)
			continue;
		int r = sim->photons[ny][nx];
		if (!r)
			continue;
		int id = ID(r);
		if (id == i)
			continue;
		int rt = TYP(r);
		if (!sm::IsQuark(rt))
			continue;
		if (parts[id].type != rt)
			continue;

		if (qId1 < 0)
		{
			qId1 = id;
			t1 = rt;
		}
		else
		{
			qId2 = id;
			t2 = rt;
			goto foundTwo;
		}
	}
	foundTwo:
	if (qId1 < 0 || qId2 < 0)
		return 0;

	// Composition
	int upCount = 1; // self is up
	upCount += (t1 == PT_UQRK);
	upCount += (t2 == PT_UQRK);
	int downCount = 3 - upCount;

	int outType = 0;
	if (upCount == 2 && downCount == 1)
		outType = PT_HPRT;
	else if (upCount == 1 && downCount == 2)
		outType = PT_NTRN;
	else
		return 0;

	// Color neutrality: 3 distinct colors for baryons.
	int c0 = parts[i].tmp;
	int c1 = parts[qId1].tmp;
	int c2 = parts[qId2].tmp;
	bool colorOk = (c0 != c1 && c0 != c2 && c1 != c2);
	if (!colorOk && !hasNearbyGluon(sim, x, y))
		return 0;

	int ni = sim->create_part(-3, x, y, outType);
	if (ni < 0)
		return 0;
	parts[ni].temp = parts[i].temp;
	parts[ni].vx = (parts[i].vx + parts[qId1].vx + parts[qId2].vx) / 3.0f;
	parts[ni].vy = (parts[i].vy + parts[qId1].vy + parts[qId2].vy) / 3.0f;

	// Kill constituents
	sim->kill_part(qId1);
	sim->kill_part(qId2);
	sim->kill_part(i);
	return 1;
}

static int update(UPDATE_FUNC_ARGS)
{
	// Keep velocity in a reasonable "relativistic" band for visuals.
	sm::ClampSpeed(parts[i], 1.5f, 6.0f);

	// Ensure color is valid.
	if (parts[i].tmp < 0 || parts[i].tmp >= sm::COLOR_COUNT)
		parts[i].tmp = sm::RandomColor();

	// Gluon interaction: allow color change.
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
		if (TYP(r) == PT_GLUO && RNG::Ref().chance(1, 2))
		{
			parts[i].tmp = sm::RandomColor();
			sim->kill_part(ID(r));
			break;
		}
	}

	// Hadronize aggressively, especially when life runs out.
	if (parts[i].life <= 0 || RNG::Ref().chance(1, 2))
	{
		if (tryHadronizeMeson(UPDATE_FUNC_SUBCALL_ARGS))
			return 1;
		if (tryHadronizeBaryon(UPDATE_FUNC_SUBCALL_ARGS))
			return 1;
	}

	// If confinement timer ran out and we still haven't hadronized,
	// dump energy into a gluon and disappear (prevents long-lived free quarks).
	if (parts[i].life <= 0)
	{
		int gi = sim->create_part(-3, x, y, PT_GLUO);
		if (gi >= 0)
		{
			parts[gi].temp = parts[i].temp;
			parts[gi].vx = parts[i].vx;
			parts[gi].vy = parts[i].vy;
		}
		sim->kill_part(i);
		return 1;
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	// Visualize QCD color as fire glow.
	*firea = 40;
	if (cpart->tmp == sm::COLOR_RED)
	{
		*firer = 255;
		*fireg = 80;
		*fireb = 80;
	}
	else if (cpart->tmp == sm::COLOR_GREEN)
	{
		*firer = 80;
		*fireg = 255;
		*fireb = 80;
	}
	else
	{
		*firer = 80;
		*fireg = 80;
		*fireb = 255;
	}
	*pixel_mode |= FIRE_BLEND;
	return 1;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].tmp = sm::RandomColor();
	sim->parts[i].life = 30;
	sm::SetRandomVelocity(sim->parts[i], 3.0f);
}
