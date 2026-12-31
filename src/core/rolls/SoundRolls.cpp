// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/SoundRolls.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/RollSwitch.h"
#include "core/sequencer/PatternBank.h"

namespace instrument
{
	namespace
	{
		constexpr double SAME = 1e-3; // quarters, and share of a velocity

		juce::String key(int module) { return juce::String(ParameterRegistry::modulePrefix(module)) + "roll"; }
	}

	void SoundRolls::write(juce::XmlElement &sound, int module, RollKind kind) { sound.setAttribute(key(module), rollInfo(kind).id); }

	std::optional<RollKind> SoundRolls::read(const juce::XmlElement &sound, int module)
	{
		const auto said = sound.getStringAttribute(key(module));
		for (int kind = 0; kind < ROLL_KINDS; ++kind)
			if (said == rollInfo(static_cast<RollKind>(kind)).id)
				return static_cast<RollKind>(kind);
		return std::nullopt;
	}

	SoundRolls::Rolls SoundRolls::take(juce::XmlElement &sound)
	{
		Rolls rolls;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			rolls[static_cast<std::size_t>(m)] = read(sound, m);
			sound.removeAttribute(key(m));
		}
		return rolls;
	}

	std::optional<RollKind> SoundRolls::of(const SequencerData &data, int track)
	{
		const auto pattern = data.shown(track);
		return data.choseRoll(pattern) ? std::make_optional(data.rollOf(pattern)) : std::nullopt;
	}

	void SoundRolls::bring(SequencerData &data, int track, std::optional<RollKind> kind)
	{
		const auto pattern = data.shown(track);
		if (!kind || *kind == RollKind::Strings || (data.choseRoll(pattern) && data.rollOf(pattern) == *kind)) // the strings are a knob of the tanpura
			return;
		if (!data.isEdited(pattern))
			return data.lendRoll(pattern, *kind);

		const auto current = data.phrases.get(pattern);
		const auto grid = data.trackGrid(pattern);
		const auto aside = std::make_unique<TrackPattern>();
		auto &written = data.steps(pattern);
		for (std::size_t s = 0; s < written.size(); ++s)
			PatternBank::write(PatternBank::read(written[s]), aside->steps[s]);
		const bool steps = current == nullptr || !current->enabled;
		auto phrase = RollSwitch::to(*kind, current.get(), aside->steps, grid);
		if (steps && phrase.enabled)
			PhraseEdit::resize(phrase, grid.sceneQuarters()); // it goes round as before
		const auto heard = [&](const Phrase *one) { return one != nullptr && one->enabled ? one->notes : PhraseEdit::notesOf(aside->steps, grid, phrase.length); };
		const bool drawn = !steps && current->drawnRoll();
		const auto before = !steps ? current->notes : PhraseEdit::notesOf(written, grid, phrase.length);
		if (*kind == RollKind::Paint && !before.empty()) // which would tune them to its scale
			return;
		if (!saysTheSame(before, heard(&phrase)))
			return;
		if (*kind == RollKind::Steps)
			for (std::size_t s = 0; s < written.size(); ++s)
				PatternBank::write(PatternBank::read(aside->steps[s]), written[s]);
		if (*kind == RollKind::Piano && drawn)
			phrase.chords = true; // they rang together
		data.phrases.set(pattern, std::move(phrase));
	}

	bool SoundRolls::saysTheSame(const Phrase::Notes &written, const Phrase::Notes &now)
	{
		const auto near = [](double a, double b) { return std::abs(a - b) < SAME; };
		return std::is_permutation(written.begin(), written.end(), now.begin(), now.end(), [&](const PhraseNote &a, const PhraseNote &b)
		{
			return a.note == b.note && near(a.start, b.start) && near(a.length, b.length) && near(a.velocity, b.velocity) && a.contour.empty() && b.contour.empty();
		});
	}
}
