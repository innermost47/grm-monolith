// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/player/voice/Flutter.h"
#include "core/player/voice/Turbulence.h"
#include "models/speech/MouthOrder.hpp"
#include "models/winds/AirSlices.hpp"

namespace instrument
{
	// The air of a mouth, of its nose and of the pockets beside its larynx, slice after slice from the folds to the lips: how it is pushed from one to the next, what the
	// flesh around it gives way, the noise it makes where it is squeezed. Nothing here knows what a consonant is: shut the
	// mouth somewhere and the pressure climbs behind, open it and it bursts.
	class AirTube
	{
	public:
		explicit AirTube(unsigned seed) : hiss(seed), sniff(seed + 1), loose(seed + 2) {}
		void start(int person, const AirwayPockets &beside, double sampleRate);
		// Where the walls go, once a millisecond; `velum` in m^2; `obstacle` is how much louder a jet is there than a free one;
		// `piston` the flow a moving larynx pushes (m^3/s).
		void shape(const AirwayShape &mouth, double velum, double obstacle, double piston);
		void flutter(const MouthFlutter &asked); // as often, after the walls
		void soften(double walls) { softer = walls; } // than a relaxed cheek
		void sides(const SideWays &asked); // as often
		double above() const; // Pa over the glottis, for no flow out of it
		double impedance() const { return answer; }
		double next(double glottis); // m^3/s in; Pa, a metre away, out
		double behind() const { return mouth.pressure[THROAT]; } // Pa, under whatever shuts the mouth
		// How many samples it needs for one of a host: sound must not cross a slice in one of them.
		static int steps(double hostRate);

	private:
		static constexpr int THROAT = 8;
		// Something that slides from one order to the next.
		struct Muscle
		{
			double now = 0.0, toward = 0.0;
			void aim(double goal, double share) { toward = (goal - now) * share; }
		};
		// Air let go into the room, by the lips or by the nostrils.
		struct Outlet
		{
			double air = 0.0, way = 0.0, opposed = 0.0;
			// What leaves, pushed so. `exact`: how much the room answers within the sample; without it, it adds the way of a sample to the tube.
			double push(double flow, double drive, double area, double step, double dt, double exact = 0.0);
			double release(double flow); // and the air of the room, that it moves
		};
		// A way along one edge of the tongue: air that goes in, a little that is squeezed half way, air that goes out. The two are not as long, and
		// what stands still over the tongue between them takes its own notes from the sound (Zhang & Espy-Wilson, JASA 115, 2004).
		struct SideWay { double in = 0.0, held = 0.0, out = 0.0; };
		void slip(double push, double hurried);
		double hissing();
		void beat();
		void join(double push, const double *before);

		MouthSlices mouth;
		StillSlices still;
		Outlet lips, nostrils;
		Muscle lengthens, opens, obstructs, pushes;
		double dt = 1.0 / 192000.0, length = 0.0039, door = 0.0, answer = 0.0, heaped = 0.0;
		double noseLength = 0.005, mouthful = 0.0, nostrilArea = 1e-4, out = 0.0, hushed = 0.0;
		int sliding = 0, narrowest = 30, softPalate = 22, struck = 0, pockets = 0;
		bool fresh = true;
		Turbulence hiss, sniff;
		struct Flesh { double area = 1e-4, growth = 0.0; }; // of the mouth, m^2, m^2/s
		std::array<Flesh, 2> around;						 // what beats, as it would be without it
		Flutter loose;
		std::array<SideWay, 2> edges;
		Muscle parts;
		double softer = 1.0, yields = 1.0;
		double parted = 0.0;
		int parting = 26, meeting = 33; // slices
	};
}
