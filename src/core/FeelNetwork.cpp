// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/FeelNetwork.h"
#include "core/FeelConstants.hpp"
#include "grm.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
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
		reset();
		recovery = std::log10(result["discharge"]) / std::log10(result["preparation"]);
		// A displaced peak is in tension with its neighbours. Coinciding peaks are at rest.
		for (int i = 0; i < octave; ++i)
		{
			resonance[i] = response(i) / compliance;
			strain[i] = std::max(0.0, std::max(response(i + 1), response(i - 1)) - response(i)) / compliance;
		}
	}

	unsigned FeelNetwork::heldChord() const
	{
		unsigned result = 0;
		for (std::size_t k = 0; k < fingers.size(); ++k)
			if (fingers[k] | sustained[k])
				result |= 1u << (k % octave);
		return result;
	}

	double FeelNetwork::relation(int key, int hand, int centre, unsigned occupied, unsigned chord) const
	{
		const double reach = square((key - centre) / static_cast<double>(octave));
		const double crowd = (occupied & (1u << wrap(key))) ? 1.0 + compliance : 0.0;
		if (!chord)
			chord = 1u << wrap(hand);
		double energy = 0.0;
		for (int k = 0; k < octave; ++k)
			if (chord & (1u << k))
			{
				const auto degree = wrap(key - k);
				energy += strain[degree] - resonance[degree];
			}
		return reach + crowd + energy;
	}

	void FeelNetwork::reset()
	{
		voices.fill({});
		notes.fill({});
		fingers.fill(0);
		sustained.fill(0);
		pedals = 0;
		displacement.fill(0.0);
		speed.fill(0.0);
		for (auto &point : shape)
			point.store(0.0f, std::memory_order_relaxed);
		player = score = 0.0;
		moving = false;
	}

	void FeelNetwork::impulse(double effort, bool written)
	{
		// Fingers of a chord push together. Never feed a resulting bend or
		// a rendered velocity back in as a fresh gesture.
		auto &push = written ? score : player;
		push = std::max(push, effort);
	}

	void FeelNetwork::travel(double memory)
	{
		if (!moving && !player && !score)
			return;
		constexpr auto end = feel::SEGMENTS;
		// Pinned chain, with the time of flight and losses set by the GRM
		// compliance and recovery. Symplectic integration at fixed audio time.
		const double step = end / (feel::WAVE_RATE * memory * compliance);
		const double drag = std::exp(-step / (end * recovery));
		speed[1] += player;
		speed[end - 1] += score * compliance;
		player = score = 0.0;
		for (int i = 1; i < end; ++i)
			speed[i] = drag * (speed[i] + step * (displacement[i - 1] + displacement[i + 1] - 2.0 * displacement[i]));
		double energy = 0.0;
		for (int i = 1; i < end; ++i)
		{
			displacement[i] += step * speed[i];
			energy += square(displacement[i]) + square(speed[i]);
		}
		moving = energy > std::numeric_limits<float>::epsilon();
		if (!moving)
		{
			displacement.fill(0.0);
			speed.fill(0.0);
		}
		for (int i = 1; i < end; ++i)
			shape[i].store(static_cast<float>(feel::EXCURSION * std::tanh(displacement[i])), std::memory_order_relaxed);
	}

	double FeelNetwork::motion(double fraction) const
	{
		if (!(fraction > 0.0 && fraction < 1.0))
			return 0.0;
		const double at = fraction * feel::SEGMENTS;
		const auto i = std::min(feel::SEGMENTS - 1, static_cast<int>(at));
		const double a = shape[i].load(std::memory_order_relaxed);
		return a + (at - i) * (shape[i + 1].load(std::memory_order_relaxed) - a);
	}

	void FeelNetwork::excite(int key, float strength, double now)
	{
		auto &note = notes[key];
		note = {now, -1.0, -1.0, note.start == now ? std::max(strength, note.strength) : strength, key};
	}

	void FeelNetwork::hold(int key, unsigned mask, bool down, double now)
	{
		auto &held = fingers[key];
		auto &ringing = sustained[key];
		if (down)
		{
			held |= mask;
			ringing &= ~mask;
			return;
		}
		const auto lifted = held & mask;
		ringing |= lifted & pedals;
		held &= ~mask;
		if (lifted && !(held | ringing))
			notes[key].end = now;
	}

	void FeelNetwork::pedal(unsigned mask, bool down, bool all, double now)
	{
		pedals = down ? pedals | mask : pedals & ~mask;
		if (down && !all)
			return;
		for (std::size_t k = 0; k < notes.size(); ++k)
		{
			const auto before = fingers[k] | sustained[k];
			if (all)
				fingers[k] &= ~mask;
			sustained[k] &= ~mask;
			if (before && !(fingers[k] | sustained[k]))
				notes[k].end = now;
		}
	}

	int FeelNetwork::resolve(int track, int written, unsigned playable, unsigned scale, double now, double memory)
	{
		std::array<double, octave> tension{};
		std::array<double, octave> heard{};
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
			const double since = (now - std::max(note.start, note.end)) / memory;
			const double weight = note.strength * ((fingers[note.key] | sustained[note.key]) ? 1.0 : square(std::max(0.0, 1.0 - since)));
			if (weight == 0.0)
				continue;
			const double proximity = 1.0 / (1.0 + square((written - note.key) / static_cast<double>(octave)));
			contact = std::max(contact, weight);
			couple(note.key, weight * proximity);
			const double influence = weight * proximity;
			auto &evidence = heard[wrap(note.key)];
			evidence = std::max(evidence, influence);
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
				const auto degree = wrap(key);
				double energy = tension[degree] + feel::WRITING * square(key - written - compliance * contact * motion);
				if (key != written && !(scale & (1u << degree)))
				{
					// Borrow only a colour actually heard. Independent pitch classes
					// support one another through the same partials as resolution.
					// Octave doublings and the accompaniment add no evidence.
					double support = 0.0;
					for (int i = 0; i < octave; ++i)
						if (i != degree)
							support += heard[i] * std::max(0.0, 1.0 - strain[wrap(i - degree)]);
					const double confidence = heard[degree] * support;
					if (confidence <= 0.0)
						return std::numeric_limits<double>::infinity();
					energy += feel::WRITING / confidence;
				}
				return energy;
			};
			for (int key = written - feel::REACH; key <= written + feel::REACH; ++key)
				if (key >= MIDI_NOTE_MIN && key <= MIDI_NOTE_MAX && (playable & (1u << wrap(key))) && cost(key) < cost(best))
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
