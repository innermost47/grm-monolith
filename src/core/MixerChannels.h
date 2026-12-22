// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstddef>
#include "CoreConstants.hpp"
#include "ParameterSource.h"

namespace instrument
{
	// What the mutes and the solos of the mixer leave heard, read at each block.
	class MixerChannels
	{
	public:
		explicit MixerChannels(const ParameterSource &source);
		// One bit a module: those not muted, among those in solo when there is one.
		unsigned heard() const;

		static constexpr unsigned ALL = (1u << NUM_MODULES) - 1u;

	private:
		const ParameterSource &values;
		std::array<std::size_t, NUM_MODULES> mutes{}, solos{};
	};
}
