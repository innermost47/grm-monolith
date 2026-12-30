// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/drums/DrumHead.hpp"
#include "models/drums/DrumStroke.hpp"
#include "models/engine/ModeBuffer.hpp"

namespace instrument
{
	// The modes of a circular head with a load at its centre, from its radial equation
	// (r R')' / r - m^2 R / r^2 + k^2 sigma(r) R = 0, R(1) = 0. Solved once per drum, read by the audio thread.
	class LoadedHead
	{
	public:
		explicit LoadedHead(const DrumHead &head);
		// The solved head of a drum (DrumId), nullptr for a free one. Solve ahead from a non-realtime thread.
		static const LoadedHead *of(int drum);

		double lowest() const { return modes[0].k; }	 // k of the first mode (2.4048 without a load)
		double meanDensity() const { return mean; }		 // of the head, against the bare skin
		// Every mode sounding f0 for the first one of the head alone, seen from a stroke (patch: the radius of its contact
		// over the head's) and from a listener far away (pickup: the sine of the angle from the axis). A goblet's circles move with its air (DrumAir).
		void write(double f0, double diameter, double mass, const DrumStroke &stroke, double position, double patch, double pickup, double loss, ModeBuffer &out) const;
		int count() const { return used; }
		double ratio(int index) const { return modes[static_cast<std::size_t>(index)].ratio; }
		int diameters(int index) const { return modes[static_cast<std::size_t>(index)].m; }

	private:
		static constexpr int AIM_STEPS = 160;
		static constexpr double AIM_END = 40.0;
		static constexpr int STEPS = 128, MODES = instrument::DRUM_MODE_CAPACITY;
		struct Mode
		{
			int m = 0;
			double k = 0.0, ratio = 1.0, swept = 0.0;
			std::array<double, STEPS + 1> shape{}; // mean square 1 over the head's mass
			std::array<float, AIM_STEPS + 1> aimed{}; // int shape(r) J_m(q r) 2 r dr, q from 0 to AIM_END
			double at(double r) const;
			double spread(double patch) const;
		};
		// What the hand left on the head takes from a motion of this height under its finger.
		static double resting(const DrumStroke &stroke, double underFinger, double skin);
		void writeAir(double f0, double diameter, double mass, const DrumStroke &stroke, double position, double patch, double pickup, double loss, ModeBuffer &out) const;
		// The volume a mode sends towards a listener at this angle from the axis, over the head's area.
		double sent(const Mode &mode, double hz, double diameter, double sine) const;
		void aim();
		double integrate(int m, double k, Mode *mode) const;
		DrumHead spec;
		std::array<double, 2 * STEPS + 1> density{};
		std::array<Mode, MODES> modes;
		double mean = 1.0;
		int used = 0;
	};
}
