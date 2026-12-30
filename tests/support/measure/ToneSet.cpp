// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/measure/ToneSet.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include "core/tuning/Tuning.h"

namespace grmtest
{
	void ToneSet::prepare(double sampleRate)
	{
		rate = sampleRate;
		asked.reserve(256); // the audio thread writes there
	}

	void ToneSet::reset()
	{
		tones = {};
		broken = false;
	}

	void ToneSet::press(int piece, int note, double strength, const instrument::StepTouch &)
	{
		tell(piece, note, true);
		tones[static_cast<std::size_t>(piece)] = {note, 0.0, strength, 1.0, false};
	}

	void ToneSet::lift(int piece, int note, double)
	{
		tell(piece, note, false);
		if (auto &tone = tones[static_cast<std::size_t>(piece)]; tone.note == note)
			tone.lifted = !rings;
	}

	bool ToneSet::slide(int piece, int, int to)
	{
		if (slides)
			tones[static_cast<std::size_t>(piece)].note = to;
		return slides;
	}

	void ToneSet::render(const instrument::TransportState &, double *const *out, int count)
	{
		for (std::size_t k = 0; k < tones.size(); ++k)
			if (auto &tone = tones[k]; tone.note >= 0)
				for (int i = 0; i < count; ++i)
				{
					out[k][i] += broken ? std::numeric_limits<double>::quiet_NaN() : LEVEL * tone.strength * tone.left * std::cos(tone.phase);
					tone.phase += 2.0 * instrument::PI * instrument::Tuning::noteFrequency(tone.note) / rate;
					if (tone.lifted && (tone.left -= 1.0 / (RELEASE * rate)) <= 0.0)
					{
						tone = {};
						break;
					}
				}
		rendered += count;
	}

	bool ToneSet::resting() const
	{
		return std::all_of(tones.begin(), tones.end(), [](const Tone &tone) { return tone.note < 0; });
	}
}
