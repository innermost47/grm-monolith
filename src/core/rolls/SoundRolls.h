// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include <juce_core/juce_core.h>
#include "core/engine/CoreConstants.hpp"
#include "models/rolls/RollKind.hpp"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// A sound comes with the roll its track is written in: what it says of it, and what its track makes of that. Nothing that is written
	// changes: a roll that could not say the same notes stays out.
	class SoundRolls
	{
	public:
		using Rolls = std::array<std::optional<RollKind>, NUM_MODULES>; // none: the sound says nothing of this one

		static void write(juce::XmlElement &sound, int module, RollKind kind);
		static std::optional<RollKind> read(const juce::XmlElement &sound, int module);
		static Rolls take(juce::XmlElement &sound); // out of it

		static std::optional<RollKind> of(const SequencerData &data, int track); // none until it has one
		static void bring(SequencerData &data, int track, std::optional<RollKind> kind);

	private:
		static bool saysTheSame(const Phrase::Notes &written, const Phrase::Notes &now);
	};
}
