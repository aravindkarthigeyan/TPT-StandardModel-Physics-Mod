#include "simulation/sm/SMInternal.h"

namespace sm
{
	namespace
	{
		inline bool HasGravity(const Simulation *sim)
		{
			return sim && sim->gravmap && sim->gravx && sim->gravy;
		}

		inline int GravW()
		{
			return XRES / CELL;
		}

		inline int GravH()
		{
			return YRES / CELL;
		}

		inline int GravIndex(int gx, int gy)
		{
			return gy * GravW() + gx;
		}
	}

	// Applies a small deflection to a fast particle (PHOT, neutrinos, etc.)
	// using the already-computed gravity acceleration field.
	//
	// Strength is intentionally small (typical 0.05-0.25) to keep the simulation stable.
	void ApplyRelativisticBending(Simulation *sim, Particle &p, int x, int y, float strength)
	{
		if (!HasGravity(sim))
			return;
		if (strength == 0.0f)
			return;

		int gx = x / CELL;
		int gy = y / CELL;
		if (gx < 0 || gy < 0 || gx >= GravW() || gy >= GravH())
			return;

		int idx = GravIndex(gx, gy);
		float ax = sim->gravx[idx];
		float ay = sim->gravy[idx];

		float v0x = p.vx;
		float v0y = p.vy;
		float v0 = std::sqrt(v0x * v0x + v0y * v0y);
		if (v0 <= 0.0001f)
			return;

		// Add a small component of the gravity field and re-normalize.
		p.vx += ax * strength;
		p.vy += ay * strength;
		float v1 = std::sqrt(p.vx * p.vx + p.vy * p.vy);
		if (v1 <= 0.0001f)
			return;
		float s = v0 / v1;
		p.vx *= s;
		p.vy *= s;
	}

	// Optional helper: write a softened inverse-square kernel into gravmap.
	// Not called directly by the base game; SMAS.cpp can call this if desired.
	void InjectPotentialKernel(Simulation *sim, int x, int y, float strength, int radius, float soften)
	{
		if (!sim || !sim->gravmap)
			return;

		int gx0 = x / CELL;
		int gy0 = y / CELL;
		int w = GravW();
		int h = GravH();

		for (int dy = -radius; dy <= radius; dy++)
		for (int dx = -radius; dx <= radius; dx++)
		{
			int gx = gx0 + dx;
			int gy = gy0 + dy;
			if (gx < 0 || gy < 0 || gx >= w || gy >= h)
				continue;
			float r2 = float(dx * dx + dy * dy);
			float wgt = strength / (r2 + soften);
			sim->gravmap[GravIndex(gx, gy)] += wgt;
		}
	}
}
