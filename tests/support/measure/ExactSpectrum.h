// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>

namespace grmtest
{
	// Power of a signal at every multiple of its own length, whatever that length: Bluestein's transform, which turns a
	// length no power of two divides into a fast convolution.
	class ExactSpectrum
	{
	public:
		// |X(k)|^2, k from 0 to half the length.
		static std::vector<double> power(const std::vector<double> &signal);
	};
}
