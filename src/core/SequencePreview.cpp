// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SequencePreview.h"
#include "core/GestureTargets.h"
#include "core/ParameterRegistry.h"
#include "core/StepCurves.h"

namespace instrument
{
	void SequencePreview::advance()
	{
		listCurves();
		positions.clear();
		const int pattern = data.playingPattern.load();
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto index = static_cast<std::size_t>(t);
			const int step = data.stepOf(t);
			const bool plays = data.tracks[index].running.load() && data.isAudible(t);
			if (plays && data.phrasePositions[index].load() >= 0.0)
				readPhrase(t);
			if (plays && step >= 0 && pattern >= 0 && !data.phrases.enabled(pattern, t))
			{
				if (data.steps(pattern, t)[static_cast<std::size_t>(step)].gate.load())
					touches[index] = data.touch(pattern, t, step);
				readSteps(t);
			}
			else
				touches[index] = {};
		}
	}

	void SequencePreview::listCurves()
	{
		std::array<PhraseBank::Shared, SEQ_TRACKS> now;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			now[static_cast<std::size_t>(t)] = data.phrases.get(data.editedPattern.load(), t);
		if (now == listed)
			return;
		listed = std::move(now);
		curved.clear();
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto &phrase = listed[static_cast<std::size_t>(t)]; phrase != nullptr && phrase->moves())
				for (int target = LfoNone + 1; target < LfoRateBase; ++target)
					if (!phrase->curve(target).empty())
						curved.insert(ParameterRegistry::modulePrefix(t) + ParameterRegistry::lfoTargetSuffix(target));
	}

	void SequencePreview::readPhrase(int t)
	{
		const int pattern = data.phrasePattern.load();
		const auto phrase = pattern >= 0 ? data.phrases.get(pattern, t) : nullptr; // the player may stop between two reads
		if (phrase == nullptr)
			return;
		const double position = data.phrasePositions[static_cast<std::size_t>(t)].load();
		for (int target = LfoNone + 1; target < LfoRateBase; ++target)
			if (const auto &curve = phrase->curve(target); !curve.empty())
				positions[ParameterRegistry::modulePrefix(t) + ParameterRegistry::lfoTargetSuffix(target)] = Phrase::valueAt(curve, position, GestureTargets::isSwitch(target));
	}

	void SequencePreview::readSteps(int t)
	{
		for (const auto &knob : touches[static_cast<std::size_t>(t)].knobs)
		{
			if (knob.share >= SEQ_CURVE_DEFAULT || !StepCurves::offers(knob.target))
				continue;
			const auto id = ParameterRegistry::modulePrefix(t) + StepCurves::suffix(knob.target);
			if (const auto *parameter = state.getParameter(id))
			{
				// As GestureTargets::scale: a share of the travel, or of the distance from the centre when there is one.
				const auto range = parameter->getNormalisableRange();
				const float value = parameter->getValue();
				positions[id] = range.start < 0.0f && range.end > 0.0f ? parameter->convertTo0to1(parameter->convertFrom0to1(value) * knob.share) : value * knob.share;
			}
		}
	}

	std::optional<float> SequencePreview::position(const juce::String &parameterId) const
	{
		const auto found = positions.find(parameterId.toStdString());
		return found != positions.end() ? std::optional<float>(found->second) : std::nullopt;
	}
}
