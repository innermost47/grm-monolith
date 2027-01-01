// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/SungKeys.h"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ParameterRegistry.h"
#include "core/winds/VocalConstants.hpp"
#include "models/bodies/ExciterType.hpp"

namespace instrument
{
	namespace
	{
		using Keys = ViewState::SungKeys;

		struct Asked
		{
			explicit Asked(const KnobWriter &knobs)
			{
				if (juce::roundToInt(knobs.get("exciter")) != ExciterVoice)
					return;
				says = juce::roundToInt(knobs.get(vocal::STYLE_ID)) == vocal::Words;
				keys = knobs.get(vocal::MOUTH_KEYS_ID) >= 0.5 ? Keys::Mouth : knobs.get(vocal::WORD_KEYS_ID) >= 0.5 ? Keys::Words : Keys::Notes;
			}
			bool says = false;
			Keys keys = Keys::Notes;
		};
	}

	SungKeys::SungKeys(State &s, KnobRests &r, ViewState &v) : state(s), rests(r), view(v)
	{
		for (std::size_t m = 0; m < NUM_MODULES; ++m)
		{
			const Asked now(KnobWriter(state, ParameterRegistry::modulePrefix(static_cast<int>(m))));
			const auto given = static_cast<Keys>(view.givenKeys[m].load());
			if (!now.says && now.keys == Keys::Notes)
				continue;
			// A voice may come with the keys of a mouth: that is its own, and no choice of the artist.
			if (given == Keys::Never ? now.keys != Keys::Mouth : now.keys != given)
				view.sungKeys[m].store(static_cast<int>(now.keys));
		}
	}

	void SungKeys::settle(bool restores, unsigned modules) const
	{
		for (std::size_t m = 0; m < NUM_MODULES; ++m)
		{
			if ((modules >> m & 1u) == 0)
				continue;
			const KnobWriter knobs(state, ParameterRegistry::modulePrefix(static_cast<int>(m)), &rests);
			const Asked now(knobs);
			const auto kept = static_cast<Keys>(view.sungKeys[m].load());
			const bool again = restores && now.says && now.keys == Keys::Notes && (kept == Keys::Mouth || kept == Keys::Words);
			if (again)
				knobs.place(kept == Keys::Mouth ? vocal::MOUTH_KEYS_ID : vocal::WORD_KEYS_ID, 1.0);
			view.givenKeys[m].store(static_cast<int>(again ? kept : now.keys));
		}
	}
}
