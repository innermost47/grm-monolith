// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/KeyboardVoices.h"
#include "core/piano/DamperConstants.hpp"
#include "core/drums/Drums.h"
#include "core/strings/StringSetSolver.h"
#include "core/tuning/Tuning.h"
#include "core/winds/SungBreath.h"
#include <algorithm>
#include <utility>

namespace instrument
{
	KeyboardVoices::KeyboardVoices(std::shared_ptr<VoiceBank> shared, Player who) : bank(std::move(shared)), player(who), most(who == Player::Track ? TRACK_VOICES : MAX_VOICES) {}

	void KeyboardVoices::follow(const GestureSource *source)
	{
		gestures = source;
		for (int slot : *this)
			slots[slot].follow(gestures);
	}

	// The same selector assigns the wire in the GRM note map and here.
	int KeyboardVoices::wire(const Model &model, int i, int key, bool track)
	{
		const auto &module = model.modules[i];
		const int shift = track ? 0 : module.keyShift;
		const double frequency = Tuning::noteFrequency(model.temperaments[i].note(key + shift) + module.pitchOffset);
		return StringSetSolver::select(model.noteMaps[i].stringSet, frequency, module.stringCourse);
	}

	bool KeyboardVoices::canConnect(const Model &model, int i, int from, int to) const
	{
		return legato(model.modules[i].voicing) &&
			(!courses::pulledLayout(model.noteMaps[i].stringSet) || wire(model, i, from, written()) == wire(model, i, to, written()));
	}

	int KeyboardVoices::groupOf(const Model &model, int i, int key, bool track)
	{
		const auto &module = model.modules[i];
		// Both hands play the same head: a stroke changes what still rings there.
		if (Drums::playsStrokes(module) || module.voicing == Voicing::Mono || module.voicing == Voicing::MonoLegato)
			return 0;
		if (module.voicing == Voicing::Poly)
			return -1;
		return wire(model, i, key, track);
	}

	void KeyboardVoices::reset()
	{
		for (int index : *this)
		{
			slots[index].reset();
			slots.giveBack(index);
		}
		count = 0;
		for (auto &keys : held)
			keys.clear();
	}

	KeyboardVoices::Routes KeyboardVoices::route(const Model &model, int key, double velocity, unsigned struck, Stroke stroke)
	{
		Routes found;
		unsigned &routed = found.elsewhere;
		for (int i = 0; i < NUM_MODULES; ++i)
		{
			const auto &module = model.modules[i];
			const unsigned bit = 1u << i;
			const bool asked = asks(stroke);
			if (!(asked || routes(module)) || module.geom == GEOM_OFF || (struck & bit) == 0)
			{
				// In the voice a key opens, the others ring by sympathy. One opened later leaves them where they are.
				if (!opens(stroke))
					routed |= bit;
				continue;
			}
			if (!(asked || hears(module, key)) || !(stroke == Stroke::Direct || model.noteMaps[i].melodyKey(key)) || !Drums::answers(module, key))
			{
				routed |= bit;
				continue;
			}
			if (stroke != Stroke::Lift)
				held[i].press(key, velocity);
			const int lane = group(model, i, key);
			for (int slot : *this)
			{
				auto &voice = slots[slot];
				const int last = voice.assignedKey(i);
				if (voice.isFading() || !(lane >= 0 && last >= 0 ? group(model, i, last) == lane
																  : awaits(model, voice, i, key, stroke)))
					continue;
				voice.applyWheels(hands);
				voice.ask(i, asked);
				const bool connect = stroke != Stroke::Lift && last >= 0 && canConnect(model, i, last, key);
				if (!(connect && courses::pulledLayout(model.noteMaps[i].stringSet) && voice.preparePull(i, key, velocity, model)))
					voice.playKey(i, key, velocity, model, connect);
				if (stroke == Stroke::Lift)
					voice.holdStroke(i);
				routed |= bit;
				break;
			}
			found.waiting |= bit & ~routed;
		}
		return found;
	}

	// A key struck again strikes the string it already has, and all that is tied to it. Returns the modules that sound there.
	unsigned KeyboardVoices::restrike(const Model &model, int key, double velocity, unsigned waiting, unsigned struck, unsigned asked)
	{
		const unsigned strings = waiting & model.strings;
		if (strings == 0)
			return 0;
		const unsigned together = waiting & model.coupling.tiedTo(strings);
		for (int i : *this)
		{
			auto &voice = slots[i];
			if (voice.isFading() || voice.getNote() != key || !(together == waiting || voice.sounds(strings)))
				continue;
			voice.applyWheels(hands);
			voice.restrike(model, velocity, 0, struck & ~(waiting & ~together), asked);
			return together;
		}
		return 0;
	}

	// The voice the key opened for the other modules, where this one has not been struck yet.
	bool KeyboardVoices::awaits(const Model &model, const ModularVoice &voice, int module, int key, Stroke stroke) const
	{
		return !opens(stroke) && voice.isActive() && voice.getNote() == key &&
			((model.strings >> module & 1u) != 0 || voice.assignedKey(module) < 0);
	}

	bool KeyboardVoices::releaseKey(const Model &model, int key, const PedalLifts &lifts, unsigned modules)
	{
		if (key < MIDI_NOTE_MIN || key > MIDI_NOTE_MAX)
			return false;
		bool wasDown = false;
		for (int i = 0; i < NUM_MODULES; ++i)
			if (modules & (1u << i))
				wasDown |= held[i].lift(key);
		for (int slot : *this)
		{
			auto &voice = slots[slot];
			if (voice.isFading() || !voice.isActive())
				continue;
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				if ((modules & (1u << i)) == 0)
					continue;
				const bool pulls = courses::pulledLayout(model.noteMaps[i].stringSet);
				if (pulls)
					voice.releaseChordKey(i, key);
				if (voice.assignedKey(i) != key || !voice.keyHeld(i))
					continue;
				const auto &keys = held[i];
				const int lane = group(model, i, key);
				int back = -1;
				if (lane >= 0 && !Drums::playsStrokes(model.modules[i]) && !model.modules[i].onRelease) // lifting a hand strikes nothing
					for (int j = keys.size() - 1; j >= 0; --j)
						if (model.noteMaps[i].melodyKey(keys[j]) && group(model, i, keys[j]) == lane &&
							(!pulls || voice.onCurrentFret(i, keys[j])))
						{
							// Later legato notes keep last-key priority. Inside the
							// attack chord, return by pitch regardless of MIDI order.
							if (!pulls || !voice.inAttackChord(i, keys[j]))
							{
								back = keys[j];
								break;
							}
							back = std::max(back, keys[j]);
						}
				if (back >= 0)
					voice.playKey(i, back, keys.velocity(back), model, canConnect(model, i, key, back));
				else
					voice.liftKey(i, damper::holds(lifts[static_cast<std::size_t>(i)]));
			}
			voice.applyPedal(lifts);
		}
		return wasDown;
	}

	unsigned KeyboardVoices::waitingForLift(const Model &model) const
	{
		unsigned modules = 0;
		if (written()) // where it starts is where it sounds
			return modules;
		for (int i = 0; i < NUM_MODULES; ++i)
			if (model.modules[i].onRelease)
				modules |= 1u << i;
		return modules;
	}

	int KeyboardVoices::attack(const Model &model, int key, double velocity, double sampleRate, unsigned modules, Stroke stroke)
	{
		if (key < MIDI_NOTE_MIN || key > MIDI_NOTE_MAX)
			return -1;
		const unsigned waiting = asks(stroke) ? 0u : waitingForLift(model);
		for (int i = 0; i < NUM_MODULES; ++i)
			if (modules & waiting & (1u << i))
				held[i].press(key, velocity);
		return strike(model, key, velocity, sampleRate, modules & ~waiting, stroke);
	}

	void KeyboardVoices::touchKey(int module, int key, const StepTouch &touch)
	{
		for (int slot : *this)
			if (auto &voice = slots[slot]; !voice.isFading() && voice.assignedKey(module) == key)
				voice.landAs(module, touch);
	}

	bool KeyboardVoices::raise(const Model &model, int module, int from, int to, double velocity)
	{
		int found = -1;
		for (int slot : *this)
		{
			const auto &voice = slots[slot];
			// One that has just been struck has no mouth before its first sample.
			if (voice.isFading() || (from == EVERY_KEY ? voice.keyHeld(module) || voice.speaker(module) == nullptr : voice.assignedKey(module) != from || !voice.keyHeld(module)))
				continue;
			if (found < 0 || voice.getAge() < slots[found].getAge())
				found = slot;
		}
		if (found < 0)
			return false;
		slots[found].raise(module, to, velocity, model);
		return true;
	}

	void KeyboardVoices::say(int module, int key, const Syllable &words, double lead)
	{
		for (int slot : *this)
			if (auto &voice = slots[slot]; !voice.isFading() && voice.keyHeld(module) && (key == EVERY_KEY || voice.assignedKey(module) == key))
				voice.say(module, words, lead);
	}

	void KeyboardVoices::leaveMouth(int module, int key)
	{
		held[module].clear(); // its hand remembers them itself
		for (int slot : *this)
			if (auto &voice = slots[slot]; !voice.isFading() && voice.keyHeld(module) && (key == EVERY_KEY || voice.assignedKey(module) == key))
				voice.liftKey(module, false);
	}

	int KeyboardVoices::attackOnRelease(const Model &model, int key, double velocity, double sampleRate, const PedalLifts &lifts, unsigned modules)
	{
		modules &= waitingForLift(model);
		if (modules == 0)
			return -1;
		if (velocity < 0.0)
			for (int i = 0; i < NUM_MODULES; ++i)
				if (modules & (1u << i))
					velocity = held[i].velocity(key);
		const int slot = strike(model, key, velocity, sampleRate, modules, Stroke::Lift);
		if (slot >= 0)
			slots[slot].applyPedal(lifts);
		return slot;
	}

	int KeyboardVoices::strike(const Model &model, int key, double velocity, double sampleRate, unsigned struck, Stroke stroke)
	{
		collect();
		const unsigned asked = asks(stroke) ? struck : 0u;
		auto [routed, waiting] = route(model, key, velocity, struck, stroke);
		const unsigned again = restrike(model, key, velocity, waiting, struck, asked);
		if ((waiting & ~again) == 0)
			return -1;
		routed |= again;
		const int slot = open(model, key, velocity, sampleRate, routed, struck, asked);
		if (stroke == Stroke::Lift && slot >= 0)
			for (int i = 0; i < NUM_MODULES; ++i)
				if (struck & ~routed & (1u << i))
					slots[slot].holdStroke(i);
		return slot;
	}

	void KeyboardVoices::collect()
	{
		const auto last = std::remove_if(sounding.begin(), sounding.begin() + count, [this](int slot)
		{
			const bool silent = !slots[slot].isActive();
			if (silent)
				slots.giveBack(slot);
			return silent;
		});
		count = static_cast<int>(last - sounding.begin());
	}

	void KeyboardVoices::update(const Model &model, double sampleRate, unsigned replaced, unsigned turned)
	{
		collect();
		// Re-enabling a route cannot resurrect keys played while it was off.
		for (int i = 0; i < NUM_MODULES; ++i)
			if (!routes(model.modules[i]) || model.modules[i].geom == GEOM_OFF || (replaced & (1u << i)))
				held[i].clear();
		std::array<std::array<int, MIDI_KEY_COUNT>, NUM_MODULES> strings;
		for (auto &owners : strings)
			owners.fill(-1);
		for (int i : *this)
		{
			auto &voice = slots[i];
			for (int module = 0; module < NUM_MODULES; ++module)
			{
				if (replaced & (1u << module))
					voice.dropModule(module);
				// A patch that changes while its notes ring can leave two strings on one key.
				if (voice.isFading() || (model.strings >> module & 1u) == 0 || !voice.sounds(1u << module))
					continue;
				auto &owner = strings[module][voice.getNote() - MIDI_NOTE_MIN];
				if (owner >= 0)
				{
					const auto &other = slots[owner];
					const bool replace = voice.isKeyDown() != other.isKeyDown() ? voice.isKeyDown() : voice.getAge() < other.getAge();
					slots[replace ? owner : i].dropModule(module);
					if (!replace)
						continue;
				}
				owner = i;
			}
			voice.updateLiveParams(model, sampleRate, turned);
		}
	}

	// A note rings to its end as long as there is time to compute it. When there is none left, the one that is heard least gives way.
	void KeyboardVoices::makeRoom(int key, double sampleRate)
	{
		int playing = 0, same = 0, first = -1;
		for (int i : *this)
		{
			if (slots[i].isFading())
				continue;
			++playing;
			if (slots[i].getNote() != key)
				continue;
			++same;
			if (first < 0 || slots[i].getAge() > slots[first].getAge())
				first = i;
		}
		if (same >= most) // strokes of one key pile up on bodies that have no string of their own
		{
			slots[first].fadeOut(sampleRate);
			--playing;
		}
		int work = slots.work();
		for (; playing >= most && slots.isFull(work); --playing)
		{
			int least = -1;
			for (int i : *this)
				if (!slots[i].isFading() && (least < 0 || slots[i].givesWayTo(slots[least])))
					least = i;
			work -= slots[least].work();
			slots[least].fadeOut(sampleRate);
		}
	}

	void KeyboardVoices::makeRoomToSpeak(const Model &model, double sampleRate)
	{
		if (std::none_of(std::begin(model.modules), std::end(model.modules), [](const auto &module) { return SungBreath::speaks(module); }))
			return;
		for (;;)
		{
			int speakers = 0, least = -1;
			for (int i : *this)
				if (const int more = slots[i].isFading() ? 0 : slots[i].speakers(); more > 0)
				{
					speakers += more;
					if (least < 0 || slots[i].givesWayTo(slots[least]))
						least = i;
				}
			if (speakers < MAX_SPEAKERS)
				return;
			slots[least].fadeOut(sampleRate);
		}
	}

	int KeyboardVoices::open(const Model &model, int note, double velocity, double sampleRate, unsigned routed, unsigned struck, unsigned asked)
	{
		makeRoom(note, sampleRate);
		makeRoomToSpeak(model, sampleRate);
		const int slot = slots.take();
		if (slot < 0) // the others hold them all
			return -1;
		// Preserve the established summation order without scanning the full pool per sample.
		const auto last = sounding.begin() + count;
		const auto pos = std::lower_bound(sounding.begin(), last, slot);
		std::move_backward(pos, last, last + 1);
		*pos = slot;
		++count;
		for (int m = 0; m < NUM_MODULES; ++m)
			slots[slot].hand(m) = hands[static_cast<std::size_t>(m)];
		slots[slot].follow(gestures);
		slots[slot].readWritten(written());
		slots[slot].start(model, note, velocity, sampleRate, routed, struck, asked);
		return slot;
	}

	void KeyboardVoices::setHand(double HandControls::*control, double value, unsigned modules, int key)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			if ((modules >> m & 1u) == 0)
				continue;
			if (key == EVERY_KEY)
				hands[static_cast<std::size_t>(m)].*control = value;
			for (int i : *this)
				if (slots[i].isKeyDown() && !slots[i].isFading() && (key == EVERY_KEY || slots[i].getNote() == key))
					slots[i].hand(m).*control = value;
		}
	}

	void KeyboardVoices::applyWheel(double travel, unsigned modules) { setHand(&HandControls::wheel, travel, modules, EVERY_KEY); }
	void KeyboardVoices::applyVibrato(double depth, unsigned modules) { setHand(&HandControls::vibrato, depth, modules, EVERY_KEY); }
	void KeyboardVoices::applyBreath(double blown, unsigned modules) { setHand(&HandControls::blown, blown, modules, EVERY_KEY); }
	void KeyboardVoices::applyPressure(double amount, unsigned modules) { setHand(&HandControls::pressure, amount, modules, EVERY_KEY); }
	void KeyboardVoices::applyKeyPressure(int key, double amount, unsigned modules) { setHand(&HandControls::pressure, amount, modules, key); }
}
