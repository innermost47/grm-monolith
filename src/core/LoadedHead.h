// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/CoreConstants.hpp"
#include "models/DrumHead.hpp"
#include "models/DrumStroke.hpp"
#include "models/ModeBuffer.hpp"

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
		double cavityRatio(double diameter) const;		 // the air of a drum built at another size
		// Every mode sounding f0 for the first one, seen from a stroke (patch: the radius of its contact over
		// the head's) and from the listening point.
		void write(double f0, double cavityRatio, const DrumStroke &stroke, double position, double patch, double pickup, double loss, ModeBuffer &out) const;
		int count() const { return used; }
		double ratio(int index) const { return modes[static_cast<std::size_t>(index)].ratio; }
		int diameters(int index) const { return modes[static_cast<std::size_t>(index)].m; }

	private:
		static constexpr int STEPS = 128, MODES = instrument::DRUM_MODE_CAPACITY;
		struct Mode
		{
			int m = 0;
			double k = 0.0, ratio = 1.0, swept = 0.0;
			std::array<double, STEPS + 1> shape{}; // mean square 1 over the head's mass
			double at(double r) const;
		};
		double integrate(int m, double k, Mode *mode) const;
		DrumHead spec;
		std::array<double, 2 * STEPS + 1> density{};
		std::array<Mode, MODES> modes;
		double mean = 1.0;
		int used = 0;
	};
}
