// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The narrowest place of a nose, behind the nostrils. Its walls are soft: the harder the pull, the narrower it gets, and
	// past some strength pulling harder draws no more.
	class NasalValve
	{
	public:
		void tune(int person);
		double flow(double pull) const;		// m^3/s, for Pa
		double resistance(double narrowed) const { return 1.0 / (wide * wide * narrowed * narrowed); } // Pa over the square of a flow
		double narrowed(double flow) const; // share of its width left, for the air that comes in

	private:
		double wide = 1e-5, soft = 1e4; // m^3/s per root of Pa, Pa
	};
}
