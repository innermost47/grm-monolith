// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/mix/MixerConstants.hpp"
#include "core/mix/InputConstants.hpp"

namespace instrument
{
	// What a strip of the mixer carries: a module, nothing yet, or the sum of all.
	struct MixerChannel
	{
		enum class Kind { Module, Free, Master, Input };
		Kind kind = Kind::Free;
		int index = 0; // of the module, or of the strip

		static constexpr MixerChannel at(int strip)
		{
			if (input::external(strip))
				return {Kind::Input, strip};
			return strip >= mixer::CHANNELS ? MixerChannel{Kind::Master, strip} : strip < NUM_MODULES ? MixerChannel{Kind::Module, strip} : MixerChannel{Kind::Free, strip};
		}
	};
}
