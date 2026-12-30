// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/mix/MixerChannels.h"
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	MixerChannels::MixerChannels(const ParameterSource &source) : values(source)
	{
		mutes.fill(NOWHERE);
		solos.fill(NOWHERE);
		const auto &defs = ParameterRegistry::definitions();
		for (std::size_t i = 0; i < defs.size(); ++i)
			for (std::size_t m = 0; m < mutes.size(); ++m)
			{
				const auto prefix = ParameterRegistry::modulePrefix(static_cast<int>(m));
				if (defs[i].id == prefix + mixer::MUTE_ID)
					mutes[m] = i;
				else if (defs[i].id == prefix + mixer::SOLO_ID)
					solos[m] = i;
			}
	}

	unsigned MixerChannels::heard() const
	{
		unsigned muted = 0, alone = 0;
		for (std::size_t m = 0; m < mutes.size(); ++m)
		{
			muted |= (isOn(mutes[m]) ? 1u : 0u) << m;
			alone |= (isOn(solos[m]) ? 1u : 0u) << m;
		}
		return (alone != 0 ? alone : ALL) & ~muted;
	}
}
