// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstddef>
#include "core/modules/PlaceConstants.hpp"
#include "core/modules/ParameterSource.h"

namespace instrument
{
	// What the mutes and the solos of the mixer leave heard, read at each block.
	class MixerChannels
	{
	public:
		explicit MixerChannels(const ParameterSource &source);
		// One bit a place: those not muted, among those in solo when there is one.
		unsigned heard() const;

		static constexpr unsigned ALL = place::EVERY;

	private:
		const ParameterSource &values;
		static constexpr std::size_t NOWHERE = ~std::size_t{0}; // a place that has no strip of its own yet is always heard
		bool isOn(std::size_t parameter) const { return parameter != NOWHERE && values.valueAt(parameter) >= 0.5f; }
		std::array<std::size_t, place::COUNT> mutes, solos;
	};
}
