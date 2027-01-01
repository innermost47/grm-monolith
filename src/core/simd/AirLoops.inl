// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The loops of AirKernels.h, written once over `Four`: included by one file for each kind of processor, inside its own anonymous namespace.

// How the air is pushed across the edge of a slice: its mass, the friction on the walls, the jet lost where the way widens again.
void crossMouth(MouthSlices &m, const MouthStep &s)
{
	const Four half = Four::of(0.5), one = Four::of(1.0), none = Four::of(0.0), inertia = Four::of(s.inertia), laminar = Four::of(s.laminar),
			   friction = Four::of(s.friction), shedding = Four::of(s.shedding), jet = Four::of(s.jet), lag = Four::of(s.lag);
	for (int i = 1; i <= MouthSlices::COUNT; i += 4)
	{
		const Four a = Four::load(m.narrow + i - 1), b = Four::load(m.narrow + i), u = Four::load(m.flow + i), lazy = Four::load(m.slow + i);
		const Four mean = half * (Four::load(m.area + i - 1) + Four::load(m.area + i)), thin = one / mean;
		const Four mass = inertia * (a + b), share = root(mean) * thin * thin, shed = shedding * share;
		const Four still = laminar * larger(a, b) * thin + friction * share, lost = larger(none, jet * (a * a - b * b) * u);
		const Four drive = Four::load(m.pressure + i - 1) - Four::load(m.pressure + i) + Four::load(m.drive + i);
		const Four all = mass + still + lost + shed, now = (u * mass + drive + shed * lazy) / all;
		now.store(m.flow + i);
		all.store(m.opposed + i);
		(lazy + lag * (now - lazy)).store(m.slow + i);
	}
}

void crossStill(StillSlices &n, double slower)
{
	const Four none = Four::of(0.0), lag = Four::of(slower);
	for (int i = 1; i <= StillSlices::LANES; i += 4)
	{
		const Four u = Four::load(n.flow + i), lazy = Four::load(n.slow + i), mass = Four::load(n.inertia + i), shed = Four::load(n.shed + i);
		const Four drive = Four::load(n.pressure + i - 1) - Four::load(n.pressure + i), lost = larger(none, Four::load(n.jet + i) * u);
		const Four now = (u * mass + drive + shed * lazy) / (mass + Four::load(n.still + i) + lost + shed);
		now.store(n.flow + i);
		(lazy + lag * (now - lazy)).store(n.slow + i);
	}
}

MouthSums yieldMouth(MouthSlices &m, const MouthStep &s)
{
	using namespace airway;
	const Four dt = Four::of(s.dt), push = Four::of(s.dt / anatomy::WALL_MASS), resistance = Four::of(anatomy::WALL_RESISTANCE), stiffness = Four::of(WALL_STIFFNESS), yields = Four::of(s.yields),
			   around = Four::of(s.around), length = Four::of(s.length), heaped = Four::of(s.heaped), slips = Four::of(SLIPS), spring = Four::of(s.spring),
			   sliding = Four::of(s.sliding), soft = Four::of(s.soft), quick = Four::of(1.0 / FLESH), contact = Four::of(-1.0 / CONTACT), shut = Four::of(SHUT), one = Four::of(1.0);
	Four given = Four::of(0.0), growths = given, areas = given;
	for (int i = 0; i < MouthSlices::COUNT; i += 4)
	{
		const Four area = Four::load(m.area + i), pressure = Four::load(m.pressure + i);
		Four wall = Four::load(m.wall + i), moved = Four::load(m.moved + i), growth = Four::load(m.growth + i);
		const Four swelling = (growth - heaped * area) * length * area / (area + slips);
		wall = wall + push * (yields * pressure - resistance * wall - stiffness * moved);
		moved = moved + dt * wall;
		const Four takes = around * root(area) * wall;
		wall.store(m.wall + i);
		moved.store(m.moved + i);
		takes.store(m.given + i);
		(pressure + spring * Four::load(m.narrow + i) * (Four::load(m.flow + i) - Four::load(m.flow + i + 1) - swelling - takes)).store(m.pressure + i);
		given = given + takes;
		growths = growths + growth;
		areas = areas + area;
		const Four goal = Four::load(m.goal + i) + sliding * Four::load(m.toward + i);
		goal.store(m.goal + i);
		growth = larger(growth + soft * ((goal - area) * quick - growth), area * contact);
		growth.store(m.growth + i);
		const Four next = larger(shut, area + growth * dt);
		next.store(m.area + i);
		(one / next).store(m.narrow + i);
	}
	return {given.gather(), growths.gather(), areas.gather()};
}

void fillStill(StillSlices &n, double step)
{
	for (int i = 0; i < StillSlices::POCKETS; i += 4)
		(Four::load(n.pressure + i) + Four::load(n.spring + i) * (Four::load(n.flow + i) - Four::load(n.flow + i + 1))).store(n.pressure + i);
	const Four dt = Four::of(step), push = Four::of(step / anatomy::WALL_MASS), resistance = Four::of(anatomy::WALL_RESISTANCE), stiffness = Four::of(airway::WALL_STIFFNESS);
	for (int i = StillSlices::POCKETS, k = 0; i < StillSlices::LANES; i += 4, k += 4)
	{
		const Four pressure = Four::load(n.pressure + i);
		Four wall = Four::load(n.wall + k), moved = Four::load(n.moved + k);
		wall = wall + push * (pressure - resistance * wall - stiffness * moved);
		moved = moved + dt * wall;
		wall.store(n.wall + k);
		moved.store(n.moved + k);
		(pressure + Four::load(n.spring + i) * (Four::load(n.flow + i) - Four::load(n.flow + i + 1) - Four::load(n.skin + k) * wall)).store(n.pressure + i);
	}
}

constexpr AirKernels KERNELS{crossMouth, crossStill, yieldMouth, fillStill};
