// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/AirTube.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/engine/CoreConstants.hpp"
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/voice/AirwayConstants.hpp"
#include "core/simd/AirKernels.h"

namespace instrument
{
	namespace
	{
		using namespace airway;
		using anatomy::SOUND_SPEED; using anatomy::AIR_VISCOSITY;
		constexpr double AIR = anatomy::AIR_DENSITY;
		constexpr int LIPS = MouthSlices::COUNT, NOSTRILS = StillSlices::COUNT, FIRST_NARROWING = 10; // the tube over the folds is always narrow

		constexpr double ANSWERS = 0.5; // how much slices answer one another within a sample: from a quarter on, sound may cross as many as it likes; twice that, for the pockets, the nose and the folds
		constexpr double WALL = 1e30; // as heavy: it does not move
		constexpr double LEANS = 0.02; // how softly what beats leaves the walls around it, of both their areas (estimate)
		constexpr double VELAR_LENGTH = anatomy::VELAR_LENGTH, ALONG[] = {0.5, 0.3, 0.2};
		double friction(double hz) { return HEAT * std::sqrt(PI * hz * AIR * AIR_VISCOSITY); }
		const double LOW_FRICTION = 2.0 * std::sqrt(PI) * friction(LOW), HIGH_FRICTION = 2.0 * std::sqrt(PI) * friction(HIGH) - LOW_FRICTION; // over a length and the root of a width
		constexpr double jet(double area) { return 0.5 * AIR / (area * area); }

		// One edge between two slices, as AirKernels works out all the others.
		struct Edge
		{
			double mass, still, shed, widening;
			Edge(double a, double b, double step, double folds, double dt)
			{
				const double mean = 0.5 * (a + b), share = step * folds * std::sqrt(mean) / (mean * mean);
				mass = 0.5 * AIR * step * (1.0 / a + 1.0 / b) / dt;
				still = 8.0 * PI * AIR_VISCOSITY * step / (std::min(a, b) * mean) + LOW_FRICTION * share;
				shed = HIGH_FRICTION * share;
				widening = jet(a) - jet(b);
			}
		};
		constexpr double SIDE_AREAS[] = {1.5e-5, 2.5e-5}, SIDE_LENGTHS[] = {1.0, 1.25}; // m^2, of the way straight ahead: of those beside a tongue (estimates)
		constexpr double CLEAR = 1.6; // of how far a tongue spreads: there it leaves the mouth open again
		constexpr double PARTED = 1e-3; // of the way: less is shut
		double lagOf(double dt) { return dt * 2.0 * PI * BETWEEN; }
	}

	int AirTube::steps(double hostRate) { return static_cast<int>(std::ceil(SOUND_SPEED / (SHORTEST * hostRate))); }

	void AirTube::start(int person, const AirwayPockets &beside, double sampleRate)
	{
		dt = 1.0 / sampleRate;
		mouth = {};
		still = {};
		lips = nostrils = {};
		fresh = true;
		out = hushed = heaped = answer = 0.0;
		sliding = 0;
		loose.start();
		edges = {};
		parts = {};
		parted = 0.0;
		hiss.reset();
		sniff.reset();

		const auto shape = Mouth::nose(person);
		noseLength = shape.step * AIRWAY_SECTIONS / NOSTRILS;
		const auto from = [](int i) { return i * AIRWAY_SECTIONS / NOSTRILS; };
		for (int i = 0; i < NOSTRILS; ++i)
		{
			const double area = 1e-4 * shape.area[from(i)], folded = 1.0 + shape.folded[from(i)];
			still.spring[i] = dt * SPRING / (area * noseLength);
			nostrilArea = area;
			if (i == 0)
				continue;
			const Edge edge(1e-4 * shape.area[from(i - 1)], area, noseLength, 0.5 * (1.0 + shape.folded[from(i - 1)] + folded), dt);
			still.inertia[i] = edge.mass;
			still.still[i] = edge.still;
			still.shed[i] = edge.shed;
			still.jet[i] = edge.widening;
		}
		// What ends in a wall, and what is not there: nothing crosses.
		std::fill(still.inertia + NOSTRILS, still.inertia + StillSlices::ROOM, WALL);
		pockets = beside.at;
		if (!beside.open())
			return;
		double before = 0.0;
		for (int j = 0; j < AirwayPockets::PARTS; ++j)
		{
			const int i = StillSlices::POCKETS + j;
			const double area = 1e-4 * beside.area[j];
			still.spring[i] = dt * SPRING / (area * beside.step);
			const Edge edge(j > 0 ? before : area, area, beside.step, std::sqrt(AirwayPockets::SIDES), dt);
			still.skin[j] = 2.0 * std::sqrt(PI * AirwayPockets::SIDES * area) * beside.step;
			still.inertia[i] = edge.mass;
			still.still[i] = edge.still;
			still.shed[i] = edge.shed;
			still.jet[i] = j > 0 ? edge.widening : 0.0;
			before = area;
		}
		still.inertia[StillSlices::POCKETS] = mouthful = AIR * (0.5 * beside.step / (1e-4 * beside.area[0]) + beside.reach / (1e-4 * beside.opening)) / dt;
	}

	void AirTube::shape(const AirwayShape &m, double velum, double obstacle, double piston)
	{
		const double share = dt / ORDERS;
		narrowest = FIRST_NARROWING;
		for (int i = 0; i < LIPS; ++i)
		{
			const double next = std::max(SHUT, 1e-4 * m.area[i]);
			if (fresh)
			{
				mouth.area[i] = mouth.goal[i] = next;
				mouth.narrow[i] = 1.0 / next;
			}
			mouth.toward[i] = (next - mouth.goal[i]) * share;
			if (i > FIRST_NARROWING && mouth.area[i] <= mouth.area[narrowest])
				narrowest = i;
		}
		const double way = std::max(SHUT, velum);
		if (fresh)
		{
			std::fill(mouth.area + LIPS, mouth.area + MouthSlices::ROOM, 1e-4); // no slice: the flow there is that of the lips
			std::fill(mouth.narrow + LIPS, mouth.narrow + MouthSlices::ROOM, 1e4);
			length = lengthens.now = m.step;
			door = opens.now = way;
			obstructs.now = obstacle;
			pushes.now = piston;
			softPalate = std::clamp(static_cast<int>(m.velum / m.step), 1, LIPS - 2); // it is flesh: it stays on its slice when the larynx moves
			fresh = false;
		}
		lengthens.aim(m.step, share);
		opens.aim(way, share);
		obstructs.aim(obstacle, share);
		pushes.aim(piston, share);
		sliding = static_cast<int>(std::lround(ORDERS / dt));
		// The jet of the narrowest place strikes what stands in front of it: the teeth if they are near, else the walls just after.
		struck = std::min(LIPS, narrowest >= FRONT ? std::max(TEETH + 1, narrowest + 1) : narrowest + 2);
		std::fill(mouth.drive, mouth.drive + MouthSlices::ROOM, 0.0);
		answer = dt * SPRING / (mouth.area[0] * length);
	}

	double AirTube::above() const
	{
		const double swelling = (mouth.growth[0] - heaped * mouth.area[0]) * length * mouth.area[0] / (mouth.area[0] + SLIPS);
		return mouth.pressure[0] - answer * (mouth.flow[1] + swelling + mouth.given[0] - pushes.now);
	}

	// A piston in a sphere (Flanagan 1972).
	double AirTube::Outlet::push(double u, double drive, double a, double step, double dt, double exact)
	{
		const double mass = 0.5 * AIR * step / a, sound = 128.0 * AIR * SOUND_SPEED / (9.0 * PI * PI * a), load = 8.0 * AIR / (3.0 * PI * std::sqrt(PI * a));
		const double still = 4.0 * PI * AIR_VISCOSITY * step / (a * a), lost = u > 0.0 ? jet(a) * u : 0.0;
		way = dt * sound / load;
		const double answers = sound / (1.0 + exact * way);
		opposed = mass / dt + still + lost + answers;
		return (u * mass / dt + drive + answers * air) / opposed;
	}

	double AirTube::Outlet::release(double u)
	{
		air = (air + way * u) / (1.0 + way);
		return u;
	}

	// In a mouth so short that sound may cross more than a slice in one sample, each slice has to answer its neighbours within that sample: the
	// pressures of this one and of the one before, whose flows were `before`, are weighed in (the theta scheme of the wave equation), which adds no
	// loss. A line of unknowns, each tied to the next: solved in one way there and one way back (Thomas).
	void AirTube::join(double push, const double *before)
	{
		double tied[LIPS + 1], rest[LIPS + 1], stiff[LIPS];
		for (int i = 0; i < LIPS; ++i)
			stiff[i] = ANSWERS * push * mouth.narrow[i];
		stiff[softPalate] = ANSWERS * push / (mouth.area[softPalate] + door);
		tied[0] = 0.0;
		rest[0] = mouth.flow[0];
		for (int i = 1; i <= LIPS; ++i)
		{
			const double inner = stiff[i - 1], outer = i < LIPS ? stiff[i] : 0.0; // the slices on its two sides, or the room
			const double swung = inner * (before[i - 1] - before[i]) - (i < LIPS ? outer * (before[i] - before[i + 1]) : 0.0);
			const double one = 1.0 / (mouth.opposed[i] + inner * (1.0 - tied[i - 1]) + outer);
			tied[i] = outer * one;
			rest[i] = (mouth.opposed[i] * mouth.flow[i] - swung + inner * rest[i - 1]) * one;
		}
		double next = 0.0;
		for (int i = LIPS; i > 0; --i)
		{
			const double now = rest[i] + tied[i] * next;
			mouth.slow[i] += lagOf(dt) * (now - mouth.flow[i]);
			next = mouth.flow[i] = now;
		}
	}

	// The noise of the narrowest place; returns what of it is made in front of the lips.
	double AirTube::hissing()
	{
		const double *area = mouth.area, *flow = mouth.flow;
		const double pushed = mouth.pressure[narrowest - 3] - (narrowest + 3 < LIPS ? mouth.pressure[narrowest + 3] : 0.0);
		const double through = std::min({std::abs(flow[narrowest]), std::abs(flow[narrowest + 1]), area[narrowest] * std::sqrt(2.0 * std::abs(pushed) / AIR)}); // a jet is no faster than what pushes it
		// What a jet strikes in front is an edge, not a tube: its eddies are as thin as the slit between the teeth, or between a lip and them (Shadle 1990; how thin, an estimate).
		const double slit = (narrowest < TEETH + 2 ? std::min(area[TEETH], area[TEETH + 1]) : area[narrowest]) / (0.01 * TEETH_ROW);
		const double thin = narrowest >= FRONT ? std::clamp(std::sqrt(area[narrowest]) / slit, 1.0, THINNEST) : 1.0;
		const double follows = 2.0 * PI * EDDIES * dt / (1.0 + 2.0 * PI * EDDIES * dt);
		hushed += follows * (obstructs.now * hiss.next(through, area[narrowest], dt, 1.0, thin) - hushed);
		// It is made over some way; what the lips cut short is made in front of them.
		double rest = 1.0;
		for (int k = 0; k < 3 && struck + k < LIPS; ++k)
		{
			mouth.drive[struck + k] = ALONG[k] * hushed;
			rest -= ALONG[k];
		}
		return rest * hushed;
	}

	void AirTube::flutter(const MouthFlutter &asked)
	{
		if (const int at = static_cast<int>(asked.place); !loose.moves())
			around = {Flesh{mouth.area[at], mouth.growth[at]}, Flesh{mouth.area[at + 1], mouth.growth[at + 1]}};
		loose.hold(asked);
	}

	void AirTube::sides(const SideWays &asked)
	{
		if (parted < PARTED)
		{
			parting = std::clamp(static_cast<int>(asked.place - CLEAR * asked.behind), FIRST_NARROWING, LIPS - 3);
			meeting = std::clamp(static_cast<int>(std::ceil(asked.place + CLEAR * asked.ahead)), parting + 2, LIPS - 1);
		}
		parts.aim(asked.open, dt / ORDERS);
	}

	void AirTube::slip(double push, double hurried)
	{
		const int from = parting, to = meeting;
		const double least = AIR * length * hurried * std::max(mouth.narrow[from], mouth.narrow[to]) / dt;
		for (std::size_t k = 0; k < edges.size(); ++k)
		{
			auto &way = edges[k];
			const double area = std::max(SHUT, parted * SIDE_AREAS[k]), half = 0.5 * SIDE_LENGTHS[k] * (to - from) * length;
			const double mass = std::max(AIR * half / (area * dt), least), still = 8.0 * PI * AIR_VISCOSITY * half / (area * area) + LOW_FRICTION * half * std::sqrt(area) / (area * area);
			// Each flow answers within the sample for what it takes from one side and leaves on the other, or a small mouth would swing wider and wider.
			const double stiff = dt * SPRING / (area * 2.0 * half);
			way.in = (way.in * mass + mouth.pressure[from] - way.held) / (mass + push * mouth.narrow[from] + stiff + still + (way.in < 0.0 ? -jet(area) * way.in : 0.0));
			way.out = (way.out * mass + way.held - mouth.pressure[to]) / (mass + push * mouth.narrow[to] + stiff + still + (way.out > 0.0 ? jet(area) * way.out : 0.0));
			way.held += stiff * (way.in - way.out);
			mouth.pressure[from] -= push * mouth.narrow[from] * way.in;
			mouth.pressure[to] += push * mouth.narrow[to] * way.out;
		}
	}

	// What the breath beats is narrower than the mouth around it, by itself.
	void AirTube::beat()
	{
		const int at = loose.slice();
		const double left = std::max(SHUT, loose.next(mouth.pressure[at - 2], mouth.pressure[at + 2], dt));
		const double near = loose.holds(), share = near * near * (3.0 - 2.0 * near);
		for (int i = at; i <= at + 1; ++i)
		{
			auto &own = around[static_cast<std::size_t>(i - at)];
			own.growth += dt / FLESH * ((mouth.goal[i] - own.area) / FLESH - own.growth);
			own.area = std::max(SHUT, own.area + own.growth * dt);
			// The narrower of the two, and flesh that leans on flesh never meets it at once.
			const double before = mouth.area[i] - mouth.growth[i] * dt, walls = own.area, apart = left - walls;
			const double between = 0.5 * (left + walls - std::sqrt(apart * apart + 4.0 * LEANS * left * walls));
			const double now = std::max(SHUT, walls + share * (between - walls));
			mouth.growth[i] = (now - before) / dt;
			mouth.area[i] = now;
			mouth.narrow[i] = 1.0 / now;
		}
	}

	double AirTube::next(double glottis)
	{
		const double entered = std::exchange(mouth.flow[0], glottis + pushes.now);
		const double onTheWay = sliding > 0 ? 1.0 : 0.0;
		if (sliding > 0)
		{
			--sliding;
			for (Muscle *muscle : {&lengthens, &opens, &obstructs, &pushes, &parts})
				muscle->now += muscle->toward;
		}
		const double soft = dt / FLESH;
		length += soft * (lengthens.now - length);
		door += soft * (opens.now - door);
		parted += soft * (parts.now - parted);
		yields += soft * (softer - yields);
		const double before = hissing();

		const auto &kernels = AirKernels::get();
		const double crossed = mouth.flow[LIPS], breathed = still.flow[NOSTRILS], push = dt * SPRING / length;
		const MouthStep step{0.5 * AIR * length / dt, 8.0 * PI * AIR_VISCOSITY * length, LOW_FRICTION * length, HIGH_FRICTION * length, 0.5 * AIR, lagOf(dt),
							 push, 2.0 * std::sqrt(PI) * length, length, heaped, dt, soft, onTheWay, yields};
		const double crosses = SOUND_SPEED * dt / length, hurried = std::max(1.0, crosses * crosses); // slices that sound crosses in one sample
		double flows[LIPS + 1];
		const bool tiny = length < SHORTEST; // no one was born with such a mouth
		if (tiny)
		{
			std::copy(mouth.flow, mouth.flow + LIPS + 1, flows);
			flows[0] = entered;
		}
		kernels.crossMouth(mouth, step);
		mouth.flow[LIPS] = lips.push(crossed, mouth.pressure[LIPS - 1] + before, mouth.area[LIPS - 1], length, dt, tiny ? std::min(1.0, 4.0 - 4.0 * length / SHORTEST) : 0.0);
		mouth.opposed[LIPS] = lips.opposed;
		if (tiny)
			join(push, flows);
		lips.release(mouth.flow[LIPS]);

		const Edge way(door, door, VELAR_LENGTH, 1.0, dt);
		double &entering = still.flow[0], &lazy = still.slow[0];
		entering = (entering * way.mass + mouth.pressure[softPalate] - still.pressure[0] + way.shed * lazy) / (way.mass + way.still + way.shed);
		lazy += lagOf(dt) * (entering - lazy);
		if (pockets >= 0)
		{
			// They open into that slice: squeezed, it is as thin a way for them as for the rest.
			still.pressure[StillSlices::POCKETS - 1] = mouth.pressure[pockets];
			still.inertia[StillSlices::POCKETS] = std::max(mouthful, AIR * length * hurried * mouth.narrow[pockets] / dt);
		}
		kernels.crossStill(still, lagOf(dt));
		still.flow[NOSTRILS] = nostrils.release(nostrils.push(breathed, still.pressure[NOSTRILS - 1] + sniff.next(breathed, nostrilArea, dt), nostrilArea, noseLength, dt));

		const double held = mouth.pressure[softPalate], wide = mouth.area[softPalate], open = 1.0 / (wide + door);
		const auto sums = kernels.yieldMouth(mouth, step);
		double &palate = mouth.pressure[softPalate]; // that slice opens into the nose too
		palate = held + ((palate - held) * wide - push * entering) * open;
		if (pockets >= 0)
			mouth.pressure[pockets] -= push * mouth.narrow[pockets] * still.flow[StillSlices::POCKETS];
		kernels.fillStill(still, dt);
		if (parted > PARTED)
			slip(push, hurried);
		else
			edges = {};
		if (loose.moves())
			beat();
		heaped = sums.growth / sums.area; // flesh is water: what it takes here, it leaves elsewhere
		answer = push * mouth.narrow[0];
		// What leaves, by the lips, the nostrils, or the skin the air pushes out.
		const double now = mouth.flow[LIPS] + still.flow[NOSTRILS] + sums.given, heard = AIR / (4.0 * PI) * (now - out) / dt;
		out = now;
		return heard;
	}
}
