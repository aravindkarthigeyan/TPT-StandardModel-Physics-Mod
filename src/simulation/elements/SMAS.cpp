#include "simulation/ElementCommon.h"

static int update(UPDATE_FUNC_ARGS);
static int graphics(GRAPHICS_FUNC_ARGS);
static void create(ELEMENT_CREATE_FUNC_ARGS);

void Element::Element_SMAS()
{
	Identifier = "SMOD_PT_SMAS";
	Name = "SMAS";
	Colour = PIXPACK(0x333333);
	MenuVisible = 1;
	MenuSection = SC_NUCLEAR;
	Enabled = 1;

	Advection = 0.0f;
	AirDrag = 0.00f * CFDS;
	AirLoss = 1.00f;
	Loss = 1.00f;
	Collision = 0.0f;
	Gravity = 0.0f;
	NewtonianGravity = 0.0f;
	Diffusion = 0.00f;
	HotAir = 0.000f * CFDS;
	Falldown = 0;

	Flammable = 0;
	Explosive = 0;
	Meltable = 0;
	Hardness = 255;
	Weight = 100;

	HeatConduct = 0;
	Description = "Static mass source for Newtonian gravity. Writes into gravmap. tmp=strength (-100..100). tmp2!=0 enables a wider softened inverse-square kernel.";

	Properties = TYPE_SOLID;
	DefaultProperties.tmp = 25;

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
	// Clamp strength.
	if (parts[i].tmp > 100)
		parts[i].tmp = 100;
	if (parts[i].tmp < -100)
		parts[i].tmp = -100;

	// Map strength into a usable gravmap value.
	// Keep it modest so it doesn't instantly shred worlds.
	float s = 0.05f * parts[i].tmp;

	int cx = x / CELL;
	int cy = y / CELL;
	int w = XRES / CELL;
	int h = YRES / CELL;

	if (parts[i].tmp2 != 0)
	{
		// Physics-ish mode: softened inverse-square kernel.
		// Still local (bounded radius) so it won't tank FPS.
		const int radius = 6;
		const float soften = 1.5f;
		for (int oy = -radius; oy <= radius; oy++)
		for (int ox = -radius; ox <= radius; ox++)
		{
			int nx = cx + ox;
			int ny = cy + oy;
			if (nx < 0 || ny < 0 || nx >= w || ny >= h)
				continue;
			int r2i = ox * ox + oy * oy;
			if (r2i > radius * radius)
				continue;
			float k = 1.0f / (float(r2i) + soften);
			sim->gravmap[ny * w + nx] += s * k;
		}
	}
	else
	{
		// Fun mode: compact smooth 3x3 kernel (cheap, strong local curvature).
		static const float k[3][3] = {
			{0.25f, 0.50f, 0.25f},
			{0.50f, 1.00f, 0.50f},
			{0.25f, 0.50f, 0.25f}
		};
		for (int oy = -1; oy <= 1; oy++)
		for (int ox = -1; ox <= 1; ox++)
		{
			int nx = cx + ox;
			int ny = cy + oy;
			if (nx < 0 || ny < 0 || nx >= w || ny >= h)
				continue;
			sim->gravmap[ny * w + nx] += s * k[oy + 1][ox + 1];
		}
	}

	return 0;
}

static int graphics(GRAPHICS_FUNC_ARGS)
{
	*colr = 0x33;
	*colg = 0x33;
	*colb = 0x33;
	*cola = 255;
	return 0;
}

static void create(ELEMENT_CREATE_FUNC_ARGS)
{
	sim->parts[i].tmp = 25;
}
