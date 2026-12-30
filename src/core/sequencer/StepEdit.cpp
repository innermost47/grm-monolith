// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/StepEdit.h"
#include "core/sequencer/PatternBank.h"
#include "core/sequencer/tracks/TrackBars.h"

namespace instrument
{
	namespace
	{
		std::array<int, SEQ_CURVES> targetsOf(const SequencerData &data, int track)
		{
			std::array<int, SEQ_CURVES> targets{};
			const auto &all = data.patterns.read(data.shown(track)).curveTargets;
			for (size_t c = 0; c < targets.size(); ++c)
				targets[c] = all[c].load();
			return targets;
		}
	}

	StepClip StepEdit::copy(const SequencerData &data, int track, Stretch stretch)
	{
		StepClip clip;
		clip.targets = targetsOf(data, track);
		const auto &all = data.steps(track);
		for (int s = stretch.first; s < stretch.second; ++s)
			clip.steps.push_back(PatternBank::read(all[static_cast<size_t>(s)]));
		return clip;
	}

	StepEdit::Stretch StepEdit::paste(SequencerData &data, int track, int at, const StepClip &clip)
	{
		const int bar = data.grid().barSteps();
		const int end = juce::jmin(at + static_cast<int>(clip.steps.size()), TrackBars::most(data) * bar);
		if (end <= at)
			return {at, at};
		if (const int bars = (end + bar - 1) / bar; bars > TrackBars::count(data, track))
			TrackBars::set(data, track, bars);
		const auto targets = targetsOf(data, track);
		auto &all = data.steps(track);
		for (int s = at; s < end; ++s)
		{
			auto &step = all[static_cast<size_t>(s)];
			const auto &from = clip.steps[static_cast<size_t>(s - at)];
			auto values = from;
			values.curves = PatternBank::read(step).curves;
			for (size_t c = 0; c < targets.size(); ++c)
				for (size_t o = 0; o < targets.size(); ++o)
					if (clip.targets[o] == targets[c])
						values.curves[c] = from.curves[o];
			PatternBank::write(values, step);
		}
		return {at, end};
	}

	void StepEdit::silence(SequencerData &data, int track, Stretch stretch)
	{
		for (int s = stretch.first; s < stretch.second; ++s)
			SequencerData::silence(data.steps(track)[static_cast<size_t>(s)]);
	}

	bool StepEdit::written(const SequencerData &data, int track, Stretch stretch)
	{
		const auto &all = data.steps(track);
		for (int s = stretch.first; s < stretch.second; ++s)
			if (all[static_cast<size_t>(s)].gate.load())
				return true;
		return false;
	}
}
