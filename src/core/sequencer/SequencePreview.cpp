// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/SequencePreview.h"
#include "core/gestures/GestureTargets.h"
#include "core/modules/ParameterRegistry.h"
#include "core/gestures/PhraseLane.h"
#include "core/gestures/StepCurves.h"

namespace instrument
{
	void SequencePreview::advance()
	{
		listCurves();
		positions.clear();
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto index = static_cast<std::size_t>(t);
			const int step = data.stepOf(t);
			const auto pattern = data.heardOn(t);
			const auto *route = state.getRawParameterValue(ParameterRegistry::modulePrefix(t) + SEQ_ROUTE_ID); // the seats of Feel have none
			const bool plays = data.tracks[index].running.load() && data.isAudible(t) && (route == nullptr || route->load() >= 0.5f);
			if (plays && data.phrasePositions[index].load() >= 0.0)
				readPhrase(t);
			if (plays && step >= 0 && pattern.valid() && !data.phrases.enabled(pattern))
			{
				if (data.steps(pattern)[static_cast<std::size_t>(step)].gate.load())
					touches[index] = data.touch(pattern, step);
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
			now[static_cast<std::size_t>(t)] = data.phrases.get(data.shown(t));
		if (now == listed)
			return;
		listed = std::move(now);
		curved.clear();
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto &phrase = listed[static_cast<std::size_t>(t)]; phrase != nullptr && phrase->moves())
				for (int target = LfoNone + 1; target < PHRASE_LANES; ++target)
					if (!phrase->curve(target).empty())
						curved.insert(ParameterRegistry::modulePrefix(t) + PhraseLane::id(target));
	}

	void SequencePreview::readPhrase(int t)
	{
		const auto pattern = data.heardOn(t);
		const auto phrase = pattern.valid() ? data.phrases.get(pattern) : nullptr; // the player may stop between two reads
		if (phrase == nullptr)
			return;
		const double position = data.phrasePositions[static_cast<std::size_t>(t)].load();
		for (int target = LfoNone + 1; target < PHRASE_LANES; ++target)
			if (const auto &curve = phrase->curve(target); !curve.empty())
				positions[ParameterRegistry::modulePrefix(t) + PhraseLane::id(target)] = Phrase::valueAt(curve, position, GestureTargets::isSwitch(target));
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
