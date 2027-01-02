// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Diction.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/speech/People.hpp"
#include "core/player/speech/SpokenSounds.h"
#include "core/player/speech/VowelMap.h"

namespace instrument
{
	namespace
	{
		// Where flesh would rather be, and how firmly: hardly.
		constexpr double RESTS[] = {0.17, 0.55, 0.45, 0.50, 0.50}, REST = 0.004;
		constexpr double PALATE_REST = 0.1, PALATE_HOLD = 0.002;
		constexpr double AWAY = -0.12, AWAY_HOLD = 0.12; // a stroke that nobody asks: out of the way
		constexpr double SHAPES[SHUTTERS][4] = {{43.2, 1.0, 2.0, 0.3}, {39.0, 2.2, 1.3, 0.3}, {28.0, 3.5, 3.5, 0.3}, {20.0, 3.0, 3.0, 0.4}}, SHAPE_HOLD = 1e-4;
		// ms, how slowly each changes course: estimates; a jaw starts earlier and arrives later (JSLHR 2024).
		constexpr double ORGANS[] = {27.0, 25.0, 25.0, 21.0, 42.0}, PALATE = 28.0, WEIGHTS[SHUTTERS] = {11.0, 8.0, 12.0, 11.0}, SHAPING[] = {16.0};
		constexpr double GAP_SLOW = 9.0, GAP_AHEAD = 40.0; // ms: cartilages are slow, and asked ahead
		constexpr double FLOW_SLOW = 3.0, TONGUE_SLOW = 6.0;
		constexpr double PLAIN_GAP = 4e-5; // m
		constexpr double HISSING = 700.0;  // Pa behind an s
		// Of what the breath beats: how far past what faces it, pressed for a roll, or hardly for an r of the throat, which claps once or twice; and how
		// wide the mouth stays around it (estimates).
		constexpr double CLOSE_REST = -7e-4, LOOSE_REST = -4e-4, BEATING_ROOM = 0.6; // m, m, cm^2
		constexpr double THERE = 0.85;											// of the way: near enough for the breath to take it
		constexpr double LEAST = 1e-3;	   // a stroke that has not begun

		// From the opening of a p, a t, a k to the voice, in French: 14 to 32, 18 to 35, 32 to 49 ms. What the slow cartilages and the folds
		// take by themselves comes first (estimate).
		constexpr double VOICE_AFTER[SHUTTERS] = {23.0, 26.5, 40.5, 40.5}, BY_ITSELF = 22.0, PUFF = 50.0; // ms
		// Narrower than some 0.3 cm^2, a mouth holds the air back and hisses: that is a consonant (Stevens, "Acoustic Phonetics", 1998, from what Claude
		// knows of it). A vowel keeps more; at the most: an estimate.
		constexpr double WIDEST_ROOM = 0.5, ROOM_SLOW = 8.0; // cm^2, ms
		constexpr double PLAIN_PUSH = 850.0; // Pa: whoever pushes harder opens the mouth as much more (estimate)
		constexpr double TIP_WAY = 1.5, GROOVES = 1.2; // slices, octaves of a width: each way (estimates)
		constexpr double SIGH = 2.5e-4, SIGHS = 60.0; // m, ms: the breath after a voiced sound that lets go with one (estimates)
		constexpr double OVERLAP = 0.6, SLIDES = 0.2; // of the consonant before, that the next one of a cluster sets out in (estimate); cm^2
		constexpr double SEALS = 8.0, NEEDS = 1.6;	  // ms; a jet louder than that needs its pressure
		constexpr int SEALED_AHEAD = 20;			  // ms: the soft palate is shut before the mouth is
		constexpr double IN_A_HURRY = 80.0, BREATHLESS = 0.4; // ms: a shorter stop parts the folds less; of the gap, with no breath asked for (estimates)
		constexpr double EDGES = 6.0; // ms, for the edges of a tongue to drop (estimate)

		int msOf(double seconds) { return static_cast<int>(std::lround(1000.0 * std::min(seconds, 1e6))); }
		double widthOf(double area) { return 2.0 * std::sqrt(area / PI); } // cm, of a round hole of that many cm^2
		constexpr double LONG = 300.0; // ms, as long as that a vowel is no longer in a hurry
	}

	double Diction::Slow::next(double goal, double milliseconds)
	{
		const double share = 1.0 - std::exp(-1.0 / milliseconds);
		first += share * (goal - first);
		now += share * (first - now);
		return now;
	}

	void Diction::start(int person, OrganNetwork &shared)
	{
		network = &shared;
		who = person;
		count = clock = planned = plannedFrom = 0;
		fresh = stale = true;
		std::fill(busy, busy + SHUTTERS, false);
		order = {};
		flow = edges = room = oral = {};
	}

	void Diction::say(const SoundOnTime &sound)
	{
		if (count == MOST_SOUNDS)
		{
			std::copy(lines + 1, lines + count, lines);
			--count;
		}
		Line line{sound, msOf(sound.from), msOf(sound.to)};
		if (count > 0)
			lines[count - 1].to = std::min(lines[count - 1].to, line.from);
		if (sound.sound >= 0)
		{
			const auto &s = SpokenSounds::at(sound.sound);
			line.unvoiced = !s.vowel && !s.voiced;
			if (s.breathes && count > 0 && lines[count - 1].to == line.from && lines[count - 1].sound.sound >= 0)
			{
				const auto &prior = lines[count - 1].sound;
				const auto &before = SpokenSounds::at(prior.sound);
				line.unvoiced |= !before.vowel && !before.voiced && (prior.puffed || s.gap >= 0.0);
			}
		}
		lines[count++] = line;
		stale = true;
	}

	void Diction::end(double seconds)
	{
		const int at = msOf(seconds);
		while (count > 0 && lines[count - 1].from >= at)
			--count;
		if (count > 0)
			lines[count - 1].to = std::min(lines[count - 1].to, at);
		stale = true;
	}

	void Diction::hold(const MouthGesture &organs, double opens)
	{
		if (opens != opened || organs.jaw != knobs.jaw || organs.tongue != knobs.tongue || organs.height != knobs.height || organs.lips != knobs.lips || organs.larynx != knobs.larynx
			|| organs.velum != knobs.velum)
			stale = true;
		knobs = organs;
		opened = opens;
	}

	void Diction::speaks(const SpeechManner &how)
	{
		stale = stale || how.articulation != manner.articulation || how.blend != manner.blend || how.quick != manner.quick || how.tip != manner.tip || how.groove != manner.groove || how.pronunciation != manner.pronunciation;
		manner = how;
	}

	// Weigh the gestures before solving for the organs. A vowel placed on the map is already a gesture of its own.
	void Diction::Line::shape(const SpeechManner &how)
	{
		first = sound.sound;
		mix = 0.0;
		const int path = SpokenSounds::path(first);
		if (path < 0 || sound.placed)
			return;
		mix = sound.shape >= 0 ? 0.01 * sound.shape : how.pronunciation[static_cast<std::size_t>(path)];
		mix = std::clamp(mix, 0.0, 1.0);
		second = SpokenSounds::variant(path, false);
		if (const int middle = SpokenSounds::variant(path, true); middle >= 0)
		{
			if (mix < 0.5)
				second = middle;
			else
				first = middle;
			mix = mix < 0.5 ? 2.0 * mix : 2.0 * mix - 1.0;
		}
	}

	const SpokenSound *Diction::beating(int with, double &roll) const
	{
		constexpr int AROUND = 60; // ms: it is still on its way there, or back
		const SpokenSound *found = nullptr;
		for (int i = 0; i < count; ++i)
			if (lines[i].sound.sound >= 0 && lines[i].from - AROUND <= clock && clock < lines[i].to + AROUND)
				lines[i].gestures([&](int sound, double share)
				{
					const auto &s = SpokenSounds::at(sound);
					if (s.beats > 0.0 && s.with == with && share > roll)
					{
						found = &s;
						roll = share;
					}
				});
		return found;
	}

	const Diction::Line *Diction::lineAt(int ms) const
	{
		for (int i = 0; i < count; ++i)
			if (lines[i].from <= ms && ms < lines[i].to)
				return lines + i;
		return nullptr;
	}

	bool Diction::speaks() const { return count > 0 && lines[count - 1].to > clock; }

	int Diction::sound() const
	{
		const auto *line = lineAt(clock);
		return line ? line->sound.sound : -1;
	}

	// What a sound asks of the jaw, the tongue, the lips and the larynx.
	void Diction::claimBody(const Line &line, int sound, double share)
	{
		const int a = line.from - plannedFrom, b = line.to - plannedFrom;
		const double lasts = std::min<double>(line.to - line.from, line.to >= msOf(UNKNOWN) ? LONG : 1e9);
		const int third = static_cast<int>(lasts) / 3, thirds[] = {a, a + third, line.to >= msOf(UNKNOWN) ? b : a + 2 * static_cast<int>(lasts) / 3, b};
		if (sound >= 0 && !SpokenSounds::at(sound).vowel)
		{
			const auto &s = SpokenSounds::at(sound);
			constexpr double GROWS[] = {0.5, 1.0, 0.6};
			for (int q = 0; q < SpokenSound::ORGANS; ++q)
				if (s.taught[q].strength > 0.0)
					for (int k = 0; k < 3; ++k)
						network->claim(thirds[k], thirds[k + 1], q, s.taught[q].place, share * s.taught[q].strength * GROWS[k] * ((q == 1 || q == 2) && !s.teeth ? 1.0 - manner.blend : 1.0));
			if (s.teeth) // no other sound asks so much of a jaw (Mooshammer 2007)
				network->claim(a - 10, b + 5, 0, s.held[0].place, share * s.held[0].strength);
			else
				network->claim(a + static_cast<int>(0.15 * lasts), b - static_cast<int>(std::ceil(0.1 * lasts)), 0, s.held[0].place, share * s.held[0].strength);
			for (int q = 1; q <= SpokenSound::ORGANS; ++q)
				network->claim(a, b, q, s.held[q].place, share * s.held[q].strength);
			return;
		}
		const bool itself = sound == MOUTH_ITSELF;
		if (sound < 0 && !itself)
			return;
		double goal[] = {knobs.jaw, knobs.tongue, knobs.height, knobs.lips, knobs.larynx}, firm[] = {0.8, 0.8, 0.8, 0.8}, past[4] = {};
		if (!itself)
		{
			const auto &s = SpokenSounds::at(sound);
			double there[SpokenSound::ORGANS + 1];
			std::copy(s.stands[who], s.stands[who] + SpokenSound::ORGANS + 1, there);
			if (line.sound.placed)
				VowelMap::stand(who, line.sound.spot, there);
			const double hurry = std::min(1.0, 90.0 / std::max(1.0, lasts));
			for (int q = 0; q < SpokenSound::ORGANS; ++q)
			{
				goal[q] = there[q];
				firm[q] = s.firm[q];
				past[q] = 2.0 * manner.articulation * hurry * hurry * s.past[q]; // in a hurry they aim past the place and do not reach it; on a held note they are there
			}
			goal[4] = std::clamp(there[4] + knobs.larynx - MouthGesture{}.larynx, 0.0, 1.0);
		}
		// The lower lip rides on the jaw. When a quiet singer raises it, the lips can give up some of their
		// rounding to keep the vowel open (articulatory compensation, Maeda 1989). Stop at rest, never spread.
		constexpr double RIDES = (anatomy::JAW.to - anatomy::JAW.from) / (anatomy::LIPS.to - anatomy::LIPS.from);
		const double jaw = std::clamp(goal[0] + opened, 0.0, 1.0);
		if (!itself && jaw < goal[0] && goal[3] < RESTS[3])
			goal[3] = std::min(RESTS[3], goal[3] + (goal[0] - jaw) * RIDES);
		goal[0] = jaw;
		goal[3] = std::clamp(goal[3], 0.02, 1.0);
		constexpr double GROWS[] = {0.45, 1.0, 0.4};
		for (int q = 0; q < SpokenSound::ORGANS; ++q)
			for (int k = 0; k < 3; ++k)
				network->claim(thirds[k], thirds[k + 1], q, std::clamp(goal[q] + past[q], 0.02, 1.05), share * firm[q] * GROWS[k]);
		const int edge = std::min(static_cast<int>(0.22 * lasts), 45), from = a + edge, to = b - edge;
		network->claim(from, to, 4, goal[4], share * 0.6);
		constexpr double LEANS = -0.45; // a high jaw asks less of the tongue
		network->relate(from, to, 3, 0, RIDES, goal[0] * RIDES + goal[3], share * 0.9);
		network->relate(from, to, 2, 0, LEANS, goal[2] + LEANS * goal[0], share * 0.9);
	}

	const SpokenSound *Diction::consonantAt(int ms) const
	{
		const auto *line = lineAt(ms);
		return line && line->sound.sound >= 0 && !SpokenSounds::at(line->sound.sound).vowel ? &SpokenSounds::at(line->sound.sound) : nullptr;
	}

	// In gl, kl, pl, the tip is at its place for the l while something else still shuts the mouth: what opens then opens on an l.
	int Diction::startOf(int i) const
	{
		const auto &line = lines[i];
		if (i == 0 || line.sound.sound < 0 || lines[i - 1].sound.sound < 0 || lines[i - 1].to < line.from)
			return line.from;
		const auto &s = SpokenSounds::at(line.sound.sound), &before = SpokenSounds::at(lines[i - 1].sound.sound);
		const bool slides = s.sided || (!s.vowel && s.voiced && s.area >= SLIDES);
		return slides && !before.vowel && before.with != s.with ? line.from - static_cast<int>(OVERLAP * (line.from - lines[i - 1].from)) : line.from;
	}

	void Diction::claimStroke(int which, int with, int sound, double share)
	{
		const auto &line = lines[which];
		if (sound < 0 || SpokenSounds::at(sound).vowel)
			return;
		const auto &s = SpokenSounds::at(sound);
		const int a = startOf(which) - plannedFrom, b = line.to - plannedFrom, lasts = line.to - line.from;
		const bool closes = s.area == 0.0;
		if (s.with == with)
		{
			// The tongue aims past the palate and arrives at full speed; it is let go a little before the sound is over.
			const int burst = closes && !s.voiced ? std::min(22, lasts / 4) : closes && !s.nose ? std::min(8, lasts / 6) : 0;
			network->claim(a, b - burst, 0, closes && s.beats == 0.0 ? 1.55 : 1.0, share * (closes ? 1.0 : s.obstacle > 1.6 ? 1.6 : 0.7));
		}
		if (with == ShutRoot && s.second[2] > 0.0)
			network->claim(a, b, 0, 1.0, share * 0.5);
	}

	void Diction::plan()
	{
		constexpr int LENGTH = OrganNetwork::MOST;
		plannedFrom = clock;
		int gone = 0; // what is long over is forgotten; the last one still tells the next how to begin
		while (gone + 1 < count && lines[gone].to < clock - 100)
			++gone;
		if (gone > 0)
		{
			std::copy(lines + gone, lines + count, lines);
			count -= gone;
		}

		// A muscle that works harder turns its organ sooner; the tip and the lips, light, gain less by it.
		const double pace = std::exp2(1.0 - 2.0 * manner.articulation), light = std::sqrt(pace) * std::exp2(1.0 - 2.0 * manner.quick);
		double organs[5], weights[SHUTTERS];
		std::transform(ORGANS, ORGANS + 5, organs, [&](double ms) { return pace * ms; });
		std::transform(WEIGHTS, WEIGHTS + SHUTTERS, weights, [&](double ms) { return light * ms; });
		OrganNetwork::Past pasts[5];
		for (int q = 0; q < 5; ++q)
			pasts[q] = body[q].past;
		network->begin(LENGTH, 5, organs, fresh ? nullptr : pasts);
		for (int q = 0; q < 5; ++q)
			network->claim(0, LENGTH, q, RESTS[q], REST);
		for (int i = 0; i < count; ++i)
		{
			lines[i].shape(manner);
			lines[i].gestures([&](int sound, double share) { claimBody(lines[i], sound, share); });
		}
		network->settle();
		for (int q = 0; q < 5; ++q)
			for (int i = 0; i < HOP; ++i)
				body[q].at[i] = network->at(i, q);

		const auto alone = [&](Way &way, const double &inertia, bool begins, double rest, double hold, auto &&claims)
		{
			network->begin(LENGTH, 1, &inertia, begins ? nullptr : &way.past);
			network->claim(0, LENGTH, 0, rest, hold);
			claims();
			network->settle();
			for (int i = 0; i < HOP; ++i)
				way.at[i] = network->at(i, 0);
		};
		alone(palate, PALATE, fresh, PALATE_REST, PALATE_HOLD, [&]
		{
			for (int i = 0; i < count; ++i)
			{
				const int a = lines[i].from - plannedFrom, b = lines[i].to - plannedFrom, sound = lines[i].sound.sound;
				if (sound >= 0)
					network->claim(a, b, 0, SpokenSounds::at(sound).palate.place, SpokenSounds::at(sound).palate.strength);
				else if (sound == MOUTH_ITSELF)
					network->claim(a, b, 0, 0.0, 0.3);
				else if (b - a > 120)
					network->claim(a + 60, b - 40, 0, 0.5, 0.3);
			}
		});
		for (int with = 0; with < SHUTTERS; ++with)
		{
			constexpr int AROUND = 25; // ms: how early a tongue takes its shape
			const auto asks = [&](const Line &line)
			{
				if (line.sound.sound < 0 || SpokenSounds::at(line.sound.sound).vowel)
					return false;
				bool moves = false;
				line.gestures([&](int sound, double)
				{
					const auto &s = SpokenSounds::at(sound);
					moves |= s.with == with || (with == ShutRoot && s.second[2] > 0.0);
				});
				return moves && startOf(static_cast<int>(&line - lines)) - AROUND < clock + LENGTH && line.to + AROUND > clock;
			};
			const bool wanted = std::any_of(lines, lines + count, asks), was = busy[with];
			busy[with] = wanted || (was && shut[with].past.last > 0.0);
			if (!busy[with])
			{
				std::fill(shut[with].at, shut[with].at + HOP, AWAY);
				for (int p = 0; p < 4; ++p)
					std::fill(shape[with][p].at, shape[with][p].at + HOP, SHAPES[with][p]);
				continue;
			}
			if (!was)
				shut[with].past = {AWAY, AWAY};
			alone(shut[with], weights[with], fresh, AWAY, AWAY_HOLD, [&]
			{
				for (int i = 0; i < count; ++i)
					lines[i].gestures([&](int sound, double share) { claimStroke(i, with, sound, share); });
			});
			for (int p = 0; p < 4; ++p)
				alone(shape[with][p], SHAPING[0], fresh || !was, SHAPES[with][p], SHAPE_HOLD, [&]
				{
					for (int i = 0; i < count; ++i)
						if (asks(lines[i]))
							lines[i].gestures([&](int sound, double share)
							{
								const auto &s = SpokenSounds::at(sound);
								if (s.with != with && !(with == ShutRoot && s.second[2] > 0.0))
									return;
								const bool hisses = with == ShutTip && s.area > 0.0 && s.obstacle > 1.6;
								const double left = (who == 0 ? 1.0 : 0.8) * (hisses ? std::exp2(GROOVES * (1.0 - 2.0 * manner.groove)) : 1.0);
								const double main[] = {s.place - (hisses ? TIP_WAY * (2.0 * manner.tip - 1.0) : 0.0), s.behind, s.ahead, widthOf(s.area * left)}, root[] = {s.second[0], s.second[1], s.second[1], widthOf(s.second[2])};
								network->claim(startOf(i) - AROUND - plannedFrom, lines[i].to + AROUND - plannedFrom, 0, (s.with == with ? main : root)[p], share);
							});
				});
		}
		planned = HOP;
		stale = false;
	}

	double Diction::gapAt(int ms, const GlottisNow &glottis) const
	{
		double gap = glottis.modal;
		for (int i = 0; i < count; ++i)
		{
			if (lines[i].sound.sound < 0)
				continue;
			const auto &s = SpokenSounds::at(lines[i].sound.sound);
			if (s.vowel)
				continue;
			const bool closes = s.area == 0.0;
			const double late = manner.release * VOICE_AFTER[s.with] - BY_ITSELF - 12.0;
			const int from = lines[i].from + (s.voiced ? 0 : closes ? 4 : -10), to = lines[i].to + (s.voiced ? (lines[i].sound.puffed ? static_cast<int>(SIGHS) : 0) : static_cast<int>(closes ? (lines[i].sound.puffed ? std::max(PUFF, late) : late) : lines[i].sound.puffed ? PUFF : -18.0));
			// The folds come together early for a following vowel. Without one, keep them apart as the lungs empty.
			const bool finalBreath = lines[i].unvoiced && (i + 1 == count || (lines[i + 1].from > lines[i].to && ms < lines[i + 1].from));
			if (ms < from || (ms >= to && !finalBreath))
				continue;
			double wanted = 0.0;
			lines[i].gestures([&](int sound, double share)
			{
				const auto &part = SpokenSounds::at(sound);
				wanted += share * (part.gap < 0.0 ? glottis.modal : part.gap > 0.0 && part.voiced ? std::max(part.gap, glottis.modal) : part.gap);
			});
			if (s.voiced && lines[i].sound.puffed && ms >= lines[i].to)
				wanted = std::max(SIGH, glottis.modal);
			if (s.voiced && lines[i].unvoiced)
				wanted = 1.0e-3;
			if (!s.voiced && closes && !lines[i].sound.puffed)
				wanted *= std::min(1.0, (lines[i].to - lines[i].from) / IN_A_HURRY) * (BREATHLESS + (1.0 - BREATHLESS) * std::min(1.0, manner.release));
			gap = who != 0 && (!s.voiced || s.gap > PLAIN_GAP) ? 0.72 * wanted : wanted;
			// Whoever pushes hard to sing holds the air back while a consonant hisses: the folds open just enough to leave the mouth what it has in
			// speech (Bernoulli through both; that they do, an estimate).
			if (!s.voiced && !closes && glottis.push > 1.15 * HISSING)
				gap = std::min(gap, std::max(0.0, 1e-4 * s.area * (who == 0 ? 1.0 : 0.8) / std::sqrt(glottis.push / HISSING - 1.0) - glottis.leak) / glottis.length);
		}
		return gap;
	}

	const MouthOrder &Diction::next(const GlottisNow &glottis)
	{
		if (stale || clock - plannedFrom >= planned)
			plan();
		const int i = clock - plannedFrom;
		if (fresh)
		{
			gap = {glottis.modal, glottis.modal};
			gapBefore = gapNow = glottis.modal;
			tongue = {body[1].at[i], body[1].at[i]};
			fresh = false;
		}
		const auto go = [i](Way &way)
		{
			way.past = {way.at[i], way.past.last};
			return way.at[i];
		};
		const auto needs = [](const SpokenSound *s) { return s != nullptr && !s->nose && (s->area == 0.0 || s->obstacle > NEEDS); };
		const bool presses = needs(consonantAt(clock)) || needs(consonantAt(clock + SEALED_AHEAD));
		double *organs[] = {&order.organs.jaw, &order.organs.tongue, &order.organs.height, &order.organs.lips, &order.organs.larynx};
		for (int q = 0; q < 5; ++q)
			*organs[q] = std::clamp(go(body[q]), 0.0, 1.0);
		order.organs.velum = std::clamp(go(palate) + knobs.velum * (1.0 - manner.seal * oral.next(presses ? 1.0 : 0.0, SEALS)), 0.0, 1.0);
		order.organs.ring = knobs.ring;

		const auto *line = lineAt(clock);
		const SpokenSound *said = line && line->sound.sound >= 0 && !SpokenSounds::at(line->sound.sound).vowel ? &SpokenSounds::at(line->sound.sound) : nullptr;
		order.flutter.near = 0.0;
		const auto *soon = said;
		for (int k = 0; k < count; ++k)
			if (lines[k].sound.sound >= 0 && SpokenSounds::at(lines[k].sound.sound).sided && startOf(k) <= clock && clock < lines[k].to)
				soon = &SpokenSounds::at(lines[k].sound.sound);
		if (soon && soon->sided)
			edging = soon->with;
		const double sided = manner.sides * edges.next(soon && soon->sided ? 1.0 : 0.0, EDGES);
		order.sides.open = 0.0;
		const double top = tongue.next(order.organs.tongue, TONGUE_SLOW);
		for (int with = 0; with < SHUTTERS; ++with)
		{
			auto &stroke = order.strokes[with];
			double amount = std::clamp(go(shut[with]), 0.0, 1.0), place = go(shape[with][0]);
			const double behind = go(shape[with][1]), ahead = go(shape[with][2]);
			stroke.width = std::max(0.0, go(shape[with][3]));
			if (with == ShutBack && place < 31.0) // the back of a tongue shuts where the tongue is
				place += 25.5 + 5.0 * std::clamp((top - 0.25) / 0.55, 0.0, 1.0) - 27.0;
			const auto [slice, larger] = people::sliceOf(who, place);
			double roll = 0.0;
			if (const auto *loose = beating(with, roll); loose != nullptr && amount > 0.0)
			{
				order.flutter = {slice, roll * std::min(1.0, amount / THERE), loose->beats, loose->area > 0.0 ? LOOSE_REST : CLOSE_REST, 1.0 / larger};
				stroke.width = std::max(stroke.width, roll * widthOf(BEATING_ROOM * (who == 0 ? 1.0 : 0.8)));
			}
			if (sided > 0.0 && with == edging)
			{
				stroke.width *= 1.0 - sided;
				order.sides = {slice, behind * larger, ahead * larger, sided * std::min(1.0, amount)};
			}
			stroke.place = slice;
			stroke.behind = behind * larger;
			stroke.ahead = ahead * larger;
			stroke.amount = amount < LEAST ? 0.0 : amount;
		}

		// The gap of the next millisecond is known: its slope at this one tells the slow cartilages where it goes,
		// past shut when they must be there in time.
		const double coming = gap.next(gapAt(clock + 1, glottis), GAP_SLOW);
		order.gap = gapNow + GAP_AHEAD * 0.5 * (coming - gapBefore);
		gapBefore = gapNow;
		gapNow = coming;

		constexpr double QUIETER[] = {1.0, 0.8, 0.7}, SMALLER[] = {1.0, 0.5, 0.35}; // of a smaller mouth
		order.obstacle = 1.0;
		for (int k = 0; k < count; ++k)
			if (const int sound = lines[k].sound.sound; sound >= 0 && !SpokenSounds::at(sound).vowel && clock >= lines[k].from - 10 && clock < lines[k].to + 45)
			{
				order.obstacle = 0.0;
				lines[k].gestures([&](int index, double share) { order.obstacle += share * SpokenSounds::at(index).obstacle * QUIETER[who]; });
			}
		order.piston = 0.0;
		if (said && said->widens > 0.0) // the throat widens, so the folds keep beating
		{
			// It grows only so far: held longer than it is said, the cords fall silent behind a mouth that is shut.
			const double lasts = line->to >= msOf(UNKNOWN) ? 1000.0 * said->seconds : line->to - line->from;
			order.piston = -said->widens * SMALLER[who] * std::pow(std::max(0.0, 1.0 - (clock - line->from) / lasts), 0.7);
		}
		order.piston = flow.next(manner.murmur * order.piston, FLOW_SLOW);
		order.room = room.next(line && line->sound.sound >= 0 ? WIDEST_ROOM * manner.room * (who == 0 ? 1.0 : 0.8) * std::max(1.0, glottis.push / PLAIN_PUSH) : 0.0, ROOM_SLOW);
		++clock;
		return order;
	}
}
