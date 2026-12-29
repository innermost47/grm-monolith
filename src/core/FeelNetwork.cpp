// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/FeelNetwork.h"
#include "core/FeelConstants.hpp"
#include "grm.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace instrument
{
	namespace
	{
		constexpr int octave = OCTAVE_SEMITONES;
		int wrap(int pitch) { return (pitch % octave + octave) % octave; }
		double square(double x) { return x * x; }
	}

	FeelNetwork::FeelNetwork()
	{
		// In log coordinates this is a linear network. One unit of excitation at the
		// origin, elastic links at partial ratios and a rest relation at every pitch.
		grm::Network field;
		const auto id = [](int degree) { return "pitch" + std::to_string(wrap(degree)); };
		for (int i = 0; i < octave; ++i)
		{
			field.add_node(id(i), 1.0);
			field.add_log("rest" + id(i), {{id(i), 1.0}}, i == 0 ? 1.0 : 0.0, 1.0);
		}
		for (int h = 2; h <= feel::PARTIALS; ++h)
		{
			const int step = wrap(static_cast<int>(std::lround(octave * std::log2(h))));
			if (!step)
				continue;
			for (int i = 0; i < octave; ++i)
				field.add_log(id(i) + "partial" + std::to_string(h), {{id(i), 1.0}, {id(i + step), -1.0}}, 0.0, std::sqrt(static_cast<double>(h)));
		}
		// Unit tension on the interpreter. Solve the sharing of an impulse
		// between preparation and discharge, with an elastic return to rest.
		field.add_node("preparation", 1.0);
		field.add_node("discharge", 1.0);
		field.add_log("gesture", {{"preparation", 1.0}}, 1.0, 1.0);
		field.add_log("exchange", {{"preparation", 1.0}, {"discharge", -1.0}}, 0.0, 1.0);
		field.add_log("ease", {{"discharge", 1.0}}, 0.0, 1.0);
		const auto result = field.solve();
		if (!result.converged)
			throw std::domain_error("Unresolved Feel pitch network");
		const auto response = [&](int i) { return std::log10(result[id(i)]); };
		compliance = response(0);
		recovery = std::log10(result["discharge"]) / std::log10(result["preparation"]);
		// A displaced peak is in tension with its neighbours. Coinciding peaks are at rest.
		for (int i = 0; i < octave; ++i)
			strain[i] = std::max(0.0, std::max(response(i + 1), response(i - 1)) - response(i)) / compliance;
	}

	void FeelNetwork::reset()
	{
		voices.fill({});
		notes.fill({});
		fingers.fill(0);
	}

	void FeelNetwork::excite(int key, float strength, double now)
	{
		auto &note = notes[key];
		note = {now, -1.0, -1.0, note.start == now ? std::max(strength, note.strength) : strength, key};
	}

	void FeelNetwork::hold(int key, unsigned mask, bool down)
	{
		auto &held = fingers[key];
		held = down ? held | mask : held & ~mask;
	}

	void FeelNetwork::release(unsigned mask)
	{
		for (auto &held : fingers)
			held &= ~mask;
	}

	int FeelNetwork::resolve(int track, int written, unsigned allowed, double now, double memory)
	{
		std::array<double, octave> tension{};
		double contact = 0.0;
		double mass = 0.0, moment = 0.0, ageMoment = 0.0, cross = 0.0;
		const auto couple = [&](int pitch, double weight)
		{
			for (int i = 0; i < octave; ++i)
				tension[i] += weight * strain[wrap(i - pitch)];
		};
		for (const auto &note : notes)
		{
			if (note.start < 0.0 || now <= note.start)
				continue;
			const double age = (now - note.start) / memory;
			const double weight = note.strength * (fingers[note.key] ? 1.0 : square(std::max(0.0, 1.0 - age)));
			if (weight == 0.0)
				continue;
			const double proximity = 1.0 / (1.0 + square((written - note.key) / static_cast<double>(octave)));
			contact = std::max(contact, weight);
			couple(note.key, weight * proximity);
			const double influence = weight * proximity;
			const double recent = 1.0 / (1.0 + age);
			mass += influence;
			moment += influence * note.key;
			ageMoment += influence * recent;
			cross += influence * note.key * recent;
		}
		auto &voice = voices[track];
		int best = written;
		if (contact > 0.0)
		{
			for (const auto &other : voices)
			{
				if (&other == &voice)
					continue;
				const bool concurrent = other.onset == now;
				const double onset = concurrent ? other.prior : other.onset;
				if (onset >= 0.0)
					couple(concurrent ? other.previous : other.pitch, contact * compliance * std::max(0.0, 1.0 - (now - onset) / memory));
			}
			// A chord has no direction. The covariance of recency with pitch
			// gives two otherwise similar resolutions a gentle sense of travel.
			const double motion = std::tanh((cross - moment * ageMoment / mass) / mass);
			const auto cost = [&](int key)
			{
				return tension[wrap(key)] + feel::WRITING * square(key - written - compliance * contact * motion);
			};
			for (int key = written - feel::REACH; key <= written + feel::REACH; ++key)
				if (key >= MIDI_NOTE_MIN && key <= MIDI_NOTE_MAX && (allowed & (1u << wrap(key))) && cost(key) < cost(best))
					best = key;
		}
		if (voice.onset != now)
		{
			voice.previous = voice.pitch;
			voice.prior = voice.onset;
			voice.onset = now;
			voice.pitch = best;
		}
		else
			voice.pitch = std::min(best, voice.pitch);
		return best;
	}

	float FeelNetwork::breathe(int track, float strength, float ratio, double now, double memory, double contact)
	{
		auto &v = voices[track];
		if (v.time != now)
		{
			const double decay = std::exp(-(now - v.time) / memory);
			v.effort = (v.effort + v.cost) * decay;
			v.reserve = (v.reserve + v.withheld) * decay;
			v.time = now;
			v.cost = v.withheld = 0.0;
		}
		// Effort is spent only by a real gesture. Energy left unused can carry a
		// later accent. Compare rest and excitation in the same units as the score.
		const double available = v.reserve / (1.0 + v.reserve);
		const double drive = contact * available;
		const double resistance = contact * v.effort / (1.0 + v.effort);
		const double free = (1.0 - contact) * (1.0 - resistance);
		const double lift = std::sqrt(contact) * free * available;
		const double onset = strength * (ratio + recovery * drive) + recovery * lift * (1.0 - strength);
		const double load = resistance * (1.0 - ratio);
		const double output = std::clamp(onset - load, 0.0, 1.0);
		v.reserve = std::max(0.0, v.reserve - std::max(0.0, output - strength));
		v.cost = std::max(v.cost, square(output));
		v.withheld = std::max(v.withheld, std::max(0.0, strength - output));
		return static_cast<float>(output);
	}
}
