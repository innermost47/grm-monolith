// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/KeyboardVoices.h"
#include <algorithm>

namespace instrument
{
	void KeyboardVoices::reset()
	{
		for (int index : *this)
			slots[index].reset();
		count = 0;
		latest = -1;
	}

	void KeyboardVoices::collect()
	{
		const auto last = std::remove_if(sounding.begin(), sounding.begin() + count,
										 [this](int i) { return !slots[i].isActive(); });
		count = static_cast<int>(last - sounding.begin());
	}

	void KeyboardVoices::update(const Model &model, double sampleRate)
	{
		collect();
		std::array<int, MIDI_KEY_COUNT> assigned{};
		assigned.fill(-1);
		int retained = 0;
		for (int i : *this)
		{
			auto &voice = slots[i];
			// Live patch changes can leave duplicate pitches or extra keys from the previous layout.
			if (!voice.isFading())
			{
				if (model.persistentStrings)
				{
					auto &owner = assigned[voice.getNote() - MIDI_NOTE_MIN];
					if (owner < 0)
						owner = i;
					else
					{
						const auto &other = slots[owner];
						const bool replace = voice.isKeyDown() != other.isKeyDown() ? voice.isKeyDown() : voice.getAge() < other.getAge();
						slots[replace ? owner : i].fadeOut(sampleRate);
						if (replace)
							owner = i;
					}
				}
				else if (i >= MAX_VOICES + FADE_VOICES || retained >= MAX_VOICES)
					voice.fadeOut(sampleRate);
				else
					++retained;
			}
			voice.updateLiveParams(model, sampleRate);
		}
	}

	int KeyboardVoices::attack(const Model &model, int note, double velocity, double sampleRate)
	{
		if (note < MIDI_NOTE_MIN || note > MIDI_NOTE_MAX)
			return -1;
		collect();
		const int limit = model.persistentStrings ? MIDI_KEY_COUNT : MAX_VOICES;
		int playing = 0, released = -1, held = -1, fading = -1, free = 0;
		for (int i : *this)
		{
			if (i >= limit + FADE_VOICES)
				break;
			if (i == free)
				++free;
			auto &voice = slots[i];
			if (model.persistentStrings && !voice.isFading() && voice.getNote() == note)
			{
				voice.applyMeend(meendPull);
				voice.restrike(model, velocity);
				latest = i;
				return -1;
			}
			int &candidate = voice.isFading() ? fading : (voice.isKeyDown() ? held : released);
			if (candidate < 0 || voice.getAge() > slots[candidate].getAge())
				candidate = i;
			if (!voice.isFading())
				++playing;
		}

		const int oldest = released >= 0 ? released : held;
		if (playing >= limit && oldest >= 0)
			slots[oldest].fadeOut(sampleRate);
		if (free == limit + FADE_VOICES)
			free = fading >= 0 ? fading : oldest;
		else
		{
			// Preserve the established summation order without scanning the full pool per sample.
			auto last = sounding.begin() + count;
			auto pos = std::lower_bound(sounding.begin(), last, free);
			std::move_backward(pos, last, last + 1);
			*pos = free;
			++count;
		}
		slots[free].applyMeend(meendPull);
		slots[free].start(model, note, velocity, sampleRate);
		latest = free;
		return free;
	}

	void KeyboardVoices::applyMeend(double pull)
	{
		meendPull = pull;
		if (latest >= 0 && slots[latest].isActive())
			slots[latest].applyMeend(pull);
	}
}
