// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/NoteTraits.h"
#include <algorithm>
#include <cmath>
#include "core/gestures/GestureTargets.h"

namespace instrument
{
	namespace
	{
		constexpr double GONE = 40.0;		  // dB: a hundredth of its amplitude, lost behind whatever plays
		constexpr double DB_PER_NEPER = 8.685889638065037;
		constexpr double STEP = 1.0 / 16.0;	  // quarter notes, between two looks at a loss that moves
	}

	float NoteTraits::at(const Phrase &phrase, const NoteVoice &voice, int target, double time)
	{
		const auto &curve = phrase.curve(target);
		return curve.empty() || !phrase.moves() ? voice.rest[static_cast<std::size_t>(target)].value_or(0.0f) : Phrase::valueAt(curve, time, false);
	}

	float NoteTraits::travel(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice, int target) { return at(phrase, voice, target, note.start); }

	bool NoteTraits::moves(const Phrase &phrase, const NoteVoice &voice)
	{
		return phrase.moves() && (std::any_of(phrase.notes.begin(), phrase.notes.end(), [](const auto &n) { return !n.contour.empty(); }) || std::any_of(std::begin(SHOWN), std::end(SHOWN), [&](int t) { return voice.rest[static_cast<std::size_t>(t)].has_value() && !phrase.curve(t).empty(); }));
	}

	double NoteTraits::rate(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice, double time)
	{
		const auto &fade = voice.fades[static_cast<std::size_t>(std::clamp(note.note, MIDI_NOTE_MIN, MIDI_NOTE_MAX))];
		const auto &rest = voice.rest[LfoLoss];
		if (!rest || phrase.curve(LfoLoss).empty())
			return fade.rate;
		const double ratio = GestureTargets::value(LfoLoss, at(phrase, voice, LfoLoss, time)) / GestureTargets::value(LfoLoss, *rest);
		return std::max(0.0, fade.rate + fade.byLoss * (ratio - 1.0));
	}

	double NoteTraits::fall(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice)
	{
		const double now = rate(phrase, note, voice, note.start);
		return now > 0.0 ? GONE / (DB_PER_NEPER * now) : 0.0;
	}

	std::vector<NoteMoment> NoteTraits::along(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice, double from, double to, int count)
	{
		std::vector<NoteMoment> moments(static_cast<std::size_t>(std::max(count, 2)));
		const auto heard = [&voice](int target) { return voice.rest[static_cast<std::size_t>(target)].has_value(); };
		const bool loses = phrase.moves() && heard(LfoLoss) && !phrase.curve(LfoLoss).empty();
		const double velocity = std::clamp(static_cast<double>(note.velocity), 1e-3, 1.0), knob = heard(LfoPitch) ? GestureTargets::value(LfoPitch, *voice.rest[LfoPitch]) : 0.0;
		double lost = -20.0 * std::log10(velocity), reached = note.start; // dB, up to there
		for (std::size_t i = 0; i < moments.size(); ++i)
		{
			const double time = from + (to - from) * static_cast<double>(i) / static_cast<double>(moments.size() - 1);
			const double stroke = voice.struck ? note.start : time;
			auto &m = moments[i];
			m.drive = static_cast<float>(std::sqrt(velocity * (heard(LfoForce) ? at(phrase, voice, LfoForce, stroke) : 1.0f)));
			m.hardness = heard(LfoHardness) ? at(phrase, voice, LfoHardness, stroke) : 0.0f;
			if (note.contact >= 0.0f)
				m.hardness *= note.contact;
			m.semitones = static_cast<float>(note.offset(time)) + (heard(LfoPitch) ? static_cast<float>(GestureTargets::value(LfoPitch, at(phrase, voice, LfoPitch, time)) - knob) : 0.0f);
			while (reached < time)
			{
				const double next = loses ? std::min(time, reached + STEP) : time;
				lost += DB_PER_NEPER * rate(phrase, note, voice, 0.5 * (reached + next)) * (next - reached) * voice.secondsPerQuarter;
				reached = next;
			}
			m.level = static_cast<float>(std::clamp(1.0 - lost / GONE, 0.0, 1.0));
		}
		return moments;
	}
}
