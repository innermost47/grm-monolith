// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/KeyboardVoices.h"
#include "core/Drums.h"
#include "core/StringSetSolver.h"
#include "core/Tuning.h"
#include <algorithm>

namespace instrument
{
	namespace
	{
		// The same selector assigns the wire in the GRM note map and here.
		int wire(const Model &model, int i, int key)
		{
			const auto &module = model.modules[i];
			const double frequency = Tuning::noteFrequency(model.temperament.note(key + module.keyShift) + module.pitchOffset);
			return StringSetSolver::select(model.noteMaps[i].stringSet, frequency, module.stringCourse);
		}

		bool canConnect(const Model &model, int i, int from, int to)
		{
			return legato(model.modules[i].voicing) &&
				(model.noteMaps[i].stringSet != Sitar || wire(model, i, from) == wire(model, i, to));
		}

		int group(const Model &model, int i, int key)
		{
			const auto &module = model.modules[i];
			// Both hands play the same head: a stroke changes what still rings there.
			if (Drums::playsStrokes(module) || module.voicing == Voicing::Mono || module.voicing == Voicing::MonoLegato)
				return 0;
			if (module.voicing == Voicing::Poly)
				return -1;
			return wire(model, i, key);
		}
	}

	void KeyboardVoices::reset()
	{
		for (int index : *this)
			slots[index].reset();
		count = 0;
		down = 0;
	}

	void KeyboardVoices::forget(int key)
	{
		down = static_cast<int>(std::remove(pressed.begin(), pressed.begin() + down, key) - pressed.begin());
	}

	unsigned KeyboardVoices::route(const Model &model, int key, double velocity)
	{
		forget(key);
		pressed[down++] = key;
		velocities[key] = velocity;
		destinations[key] = 0;
		unsigned routed = 0;
		bool needsSlot = false;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const auto &module = model.modules[i];
			if (!module.keyboardEnabled || module.geom == GEOM_OFF)
				continue;
			if (module.onRelease) // rings by sympathy until the key comes back up
				continue;
			if (!module.hearsKey(key) || !model.noteMaps[i].melodyKey(key) || !Drums::answers(module, key))
			{
				routed |= 1u << i;
				continue;
			}
			destinations[key] |= 1u << i;
			const int lane = group(model, i, key);
			if (lane >= 0)
				for (int slot : *this)
				{
					auto &voice = slots[slot];
					const int last = voice.assignedKey(i);
					if (last < 0 || voice.isFading() || group(model, i, last) != lane)
						continue;
					voice.applyWheel(wheel);
					const bool connect = canConnect(model, i, last, key);
					if (!(connect && model.noteMaps[i].stringSet == Sitar && voice.preparePull(i, key, velocity, model)))
						voice.playKey(i, key, velocity, model, connect);
					routed |= 1u << i;
					break;
				}
			needsSlot |= (routed & (1u << i)) == 0;
		}
		return needsSlot ? routed : (1u << NUM_MODULES) - 1;
	}

	unsigned KeyboardVoices::routeRelease(const Model &model, int key, double velocity)
	{
		unsigned routed = 0;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const auto &module = model.modules[i];
			const unsigned bit = 1u << i;
			routed |= bit;
			if (!module.onRelease || module.geom == GEOM_OFF || !module.hearsKey(key) || !model.noteMaps[i].melodyKey(key) ||
				!Drums::answers(module, key))
				continue;
			const int lane = group(model, i, key);
			const auto carries = [&](const ModularVoice &voice)
			{
				const int last = voice.assignedKey(i);
				return !voice.isFading() && voice.isActive() &&
					(lane < 0 ? voice.getNote() == key : last >= 0 && group(model, i, last) == lane);
			};
			const auto slot = std::find_if(begin(), end(), [&](int index) { return carries(slots[index]); });
			if (slot != end())
				slots[*slot].strikeOnRelease(i, key, velocity, model);
			else
				routed &= ~bit;
		}
		return routed;
	}

	int KeyboardVoices::attackOnRelease(const Model &model, int key, double velocity, double sampleRate, double lift)
	{
		if (velocity < 0.0)
			velocity = velocities[key];
		const unsigned routed = routeRelease(model, key, velocity);
		if (routed == (1u << NUM_MODULES) - 1)
			return -1;
		const int slot = open(model, key, velocity, sampleRate, routed, true);
		slots[slot].applyPedal(lift);
		return slot;
	}

	bool KeyboardVoices::releaseKey(const Model &model, int key, bool pedal, double lift)
	{
		if (key < MIDI_NOTE_MIN || key > MIDI_NOTE_MAX)
			return false;
		const int before = down;
		forget(key);
		for (int slot : *this)
		{
			auto &voice = slots[slot];
			if (voice.isFading() || !voice.isActive())
				continue;
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				const bool sitar = model.noteMaps[i].stringSet == Sitar;
				if (sitar)
					voice.releaseChordKey(i, key);
				if (voice.assignedKey(i) != key || !voice.keyHeld(i))
					continue;
				const int lane = group(model, i, key);
				int back = -1;
				if (lane >= 0 && !Drums::playsStrokes(model.modules[i])) // lifting a hand strikes nothing
					for (int j = down - 1; j >= 0; --j)
						if ((destinations[pressed[j]] & (1u << i)) && model.noteMaps[i].melodyKey(pressed[j]) &&
							group(model, i, pressed[j]) == lane &&
							(!sitar || voice.onCurrentFret(i, pressed[j])))
						{
							// Later legato notes keep last-key priority. Inside the
							// attack chord, return by pitch regardless of MIDI order.
							if (!sitar || !voice.inAttackChord(i, pressed[j]))
							{
								back = pressed[j];
								break;
							}
							back = std::max(back, pressed[j]);
						}
				if (back >= 0)
					voice.playKey(i, back, velocities[back], model, canConnect(model, i, key, back));
				else
					voice.liftKey(i, pedal);
			}
			voice.applyPedal(lift);
		}
		return down < before;
	}

	void KeyboardVoices::collect()
	{
		const auto last = std::remove_if(sounding.begin(), sounding.begin() + count,
										 [this](int i) { return !slots[i].isActive(); });
		count = static_cast<int>(last - sounding.begin());
	}

	void KeyboardVoices::update(const Model &model, double sampleRate, unsigned replaced)
	{
		collect();
		// Re-enabling a route cannot resurrect keys played while it was off.
		for (int i = 0; i < NUM_MODULES; ++i)
			if (!model.modules[i].keyboardEnabled || model.modules[i].geom == GEOM_OFF || (replaced & (1u << i)))
				for (int j = 0; j < down; ++j)
					destinations[pressed[j]] &= ~(1u << i);
		std::array<int, MIDI_KEY_COUNT> assigned{};
		assigned.fill(-1);
		int retained = 0;
		for (int i : *this)
		{
			auto &voice = slots[i];
			for (int module = 0; module < NUM_MODULES; ++module)
				if (replaced & (1u << module))
					voice.dropModule(module);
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
		const unsigned routed = route(model, note, velocity);
		if (routed == (1u << NUM_MODULES) - 1)
			return -1;
		if (model.persistentStrings)
			for (int i : *this)
			{
				auto &voice = slots[i];
				if (voice.isFading() || voice.getNote() != note)
					continue;
				voice.applyWheel(wheel);
				voice.restrike(model, velocity);
				return -1;
			}
		return open(model, note, velocity, sampleRate, routed, false);
	}

	int KeyboardVoices::open(const Model &model, int note, double velocity, double sampleRate, unsigned routed, bool lifting)
	{
		const int limit = model.persistentStrings ? MIDI_KEY_COUNT : MAX_VOICES;
		int playing = 0, released = -1, held = -1, fading = -1, free = 0;
		for (int i : *this)
		{
			if (i >= limit + FADE_VOICES)
				break;
			if (i == free)
				++free;
			auto &voice = slots[i];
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
		slots[free].applyWheel(wheel);
		slots[free].applyVibrato(vibrato);
		slots[free].applyPressure(pressure);
		slots[free].start(model, note, velocity, sampleRate, routed, lifting);
		return free;
	}

	void KeyboardVoices::applyWheel(double travel)
	{
		wheel = travel;
		for (int i : *this)
			if (slots[i].isKeyDown() && !slots[i].isFading())
				slots[i].applyWheel(travel);
	}

	void KeyboardVoices::applyVibrato(double depth)
	{
		vibrato = depth;
		for (int i : *this)
			if (slots[i].isKeyDown() && !slots[i].isFading())
				slots[i].applyVibrato(depth);
	}

	void KeyboardVoices::applyPressure(double amount)
	{
		pressure = amount;
		for (int i : *this)
			if (slots[i].isKeyDown() && !slots[i].isFading())
				slots[i].applyPressure(amount);
	}

	void KeyboardVoices::applyKeyPressure(int key, double amount)
	{
		for (int i : *this)
			if (slots[i].isKeyDown() && !slots[i].isFading() && slots[i].getNote() == key)
				slots[i].applyPressure(amount);
	}
}
