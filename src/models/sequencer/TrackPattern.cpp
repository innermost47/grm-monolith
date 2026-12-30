// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/sequencer/TrackPattern.hpp"
#include <algorithm>
#include "core/gestures/StepCurves.h"

namespace instrument
{
	void TrackPattern::straightenCurves(StepState &step)
	{
		for (auto &curve : step.curves)
			curve.store(SEQ_CURVE_DEFAULT);
	}

	void TrackPattern::resetStep(StepState &step, int track)
	{
		step.gate.store(false);
		step.slide.store(false);
		step.hold.store(false);
		step.velocity.store(SEQ_DEFAULT_VELOCITY);
		step.note.store(SEQ_DEFAULT_NOTES[track]);
		step.strikeZone.store(SEQ_ARTICULATION_INHERIT);
		step.hardness.store(SEQ_ARTICULATION_INHERIT);
		straightenCurves(step);
	}

	bool TrackPattern::isUntouched(const StepState &step, int track)
	{
		return !step.gate.load() && !step.slide.load() && !step.hold.load() && step.velocity.load() == SEQ_DEFAULT_VELOCITY &&
			   step.note.load() == SEQ_DEFAULT_NOTES[track] &&
			   step.strikeZone.load() == SEQ_ARTICULATION_INHERIT &&
			   step.hardness.load() == SEQ_ARTICULATION_INHERIT &&
			   std::all_of(step.curves.begin(), step.curves.end(), [](const auto &curve) { return curve.load() == SEQ_CURVE_DEFAULT; });
	}

	void TrackPattern::reset(int track)
	{
		for (auto &step : steps)
			resetStep(step, track);
		for (std::size_t c = 0; c < SEQ_CURVES; ++c)
			curveTargets[c].store(StepCurves::DEFAULTS[c]);
		bars.store(1);
		lentBars.store(0);
		configured.store(false);
	}

	void TrackPattern::borrow(const DrawRules &rules)
	{
		lentDraw = rules;
		for (std::size_t c = 0; c < SEQ_CURVES; ++c)
			lentTargets[c].store(curveTargets[c].load());
		lentBars.store(bars.load());
	}

	bool TrackPattern::isUntouched(int track) const
	{
		const auto lent = lentBars.load();
		for (std::size_t c = 0; c < SEQ_CURVES; ++c)
			if (curveTargets[c].load() != (lent ? lentTargets[c].load() : StepCurves::DEFAULTS[c]))
				return false;
		if (bars.load() != (lent ? lent : 1))
			return false;
		for (const auto &step : steps)
			if (!isUntouched(step, track))
				return false;
		return true;
	}

	void TrackPattern::write(Steps &steps, const std::vector<DrawnStep> &drawn)
	{
		for (std::size_t i = 0; i < std::min(drawn.size(), steps.size()); ++i)
		{
			auto &s = steps[i];
			s.gate.store(drawn[i].gate);
			s.hold.store(drawn[i].hold);
			s.slide.store(drawn[i].slide);
			s.velocity.store(drawn[i].velocity);
			s.note.store(drawn[i].note);
			straightenCurves(s);
			s.strikeZone.store(SEQ_ARTICULATION_INHERIT);
			s.hardness.store(SEQ_ARTICULATION_INHERIT);
		}
	}

	std::vector<DrawnStep> TrackPattern::read(const Steps &steps, int count, int track)
	{
		std::vector<DrawnStep> now;
		const auto last = std::min(steps.begin() + count, steps.end());
		const auto first = std::find_if(steps.begin(), last, [](const StepState &s) { return s.gate.load(); });
		int before = first != last ? first->note.load() : SEQ_DEFAULT_NOTES[track];
		for (auto s = steps.begin(); s != last; ++s)
		{
			if (s->gate.load() || s->note.load() != SEQ_DEFAULT_NOTES[track])
				before = s->note.load();
			now.push_back({s->gate.load(), s->hold.load(), s->slide.load(), before, s->velocity.load()});
		}
		return now;
	}
}
