// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/ReedTuner.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "core/bodies/topologies/AirColumn.h"
#include "core/bodies/topologies/ConeTopology.h"
#include "core/exciters/CaneReed.h"
#include "core/tuning/Tuning.h"
#include "core/winds/ReedConstants.hpp"
#include "core/winds/Reeds.h"

namespace instrument
{
	namespace
	{
		constexpr double RATE = 48000.0; // about
		constexpr int TRIES = 4;
		constexpr double IN_TUNE = 0.02; // semitones
		constexpr int SETTLES = 24, LISTENS = 10; // periods
		constexpr double FARTHEST = 5.0;		  // semitones from the linear law: past it another register spoke, and the law is kept
		constexpr double FLATTEST = 0.4, STEEPEST = 4.0; // of what a shorter pipe changes, over what it was cut by
		constexpr std::size_t REMEMBERED = 24;	  // instruments, and their lips

		// The air from the reed to one end, open, where the wave comes back upside down. `soft`: what a wave loses of its highs on the way.
		class Leg
		{
		public:
			Leg(int samples, double kept, double soft) : length(std::max(samples, 2)), line(static_cast<std::size_t>(length) + 2, 0.0), keep(kept), side(soft) {}
			// Three neighbours are heard at once, the middle one on time: the highs go, and nothing is late.
			double arriving() const { return -keep * ((1.0 - 2.0 * side) * sent(length) + side * (sent(length - 1) + sent(length + 1))); }
			void send(double wave)
			{
				line[at] = wave;
				at = (at + 1) % line.size();
			}

		private:
			double sent(int ago) const { return line[(at + line.size() - static_cast<std::size_t>(ago)) % line.size()]; }
			int length;
			std::vector<double> line;
			double keep, side;
			std::size_t at = 0;
		};
	}

	double ReedTuner::cut(const BodyModuleParams &params, double hz)
	{
		const double law = Reeds::pull(params, hz);
		double pull = law, was = 0.0, error = 0.0;
		for (int i = 0; i < TRIES; ++i)
		{
			const double heard = blown(params, hz, pull);
			if (std::abs(heard - law) > FARTHEST)
				return law;
			const double off = heard - pull;
			// The next pipe on the line of the last two, and halfway when they do not say.
			const double slope = i > 0 && pull != was ? std::clamp((off - error) / (pull - was), -STEEPEST, -FLATTEST) : -1.0;
			was = pull;
			error = off;
			pull -= off / slope;
			if (std::abs(off) < IN_TUNE)
				break;
		}
		return pull;
	}

	double ReedTuner::blown(const BodyModuleParams &params, double hz, double pull)
	{
		const bool cone = params.geom == GEOM_CONE;
		// Two ways through a closed pipe make half a turn of its note, and once along a cone the whole of it.
		const int whole = std::max(4, static_cast<int>(std::lround(RATE / hz * std::exp2(pull / SEMITONES_PER_OCTAVE) / (cone ? 1.0 : 2.0))));
		const double own = hz * std::exp2(-pull / SEMITONES_PER_OCTAVE), rate = own * whole * (cone ? 1.0 : 2.0), length = SPEED_OF_SOUND / ((cone ? 2.0 : 4.0) * own);
		const double kept = std::exp(-AirColumn::decay(params, own, length) * whole / rate);
		const double holes = std::min(params.reed.cutoff, 0.4 * rate), soft = std::min(0.25, 0.25 / (1.0 - std::cos(2.0 * PI * holes / rate)));
		const int behind = cone ? std::max(2, static_cast<int>(std::lround(whole * Reeds::seated(params, hz / ConeTopology().fundamental(params))))) : 0;
		Leg ahead(whole - behind, kept, soft), back(behind, 1.0, 0.0);

		ReedDesign held = Reeds::held(params, hz);
		held.air = 0.0;
		CaneReed reed;
		reed.rest(held, rate);
		const int period = static_cast<int>(rate / hz) + 1, settled = SETTLES * period, last = settled + LISTENS * period;
		double before = 0.0, first = -1.0, latest = 0.0;
		int turns = 0;
		for (int n = 0; n < last; ++n)
		{
			// The pipe answers a flow at once by its own impedance, or by half of it where it goes both ways.
			const double a = ahead.arriving(), b = cone ? back.arriving() : 0.0;
			const double free = cone ? a + b : 2.0 * a, yields = cone ? 0.5 : 1.0;
			reed.next(reeds::USUAL, free, yields);
			const double p = reed.pressure();
			ahead.send(p - a);
			if (cone)
				back.send(p - b);
			if (n > settled && before < 0.0 && p >= 0.0)
			{
				latest = n - p / (p - before);
				turns += first >= 0.0 ? 1 : 0;
				first = first < 0.0 ? latest : first;
			}
			before = p;
		}
		if (turns < 1)
			return pull;
		return SEMITONES_PER_OCTAVE * std::log2(turns * rate / (latest - first) / own);
	}

	ReedTuner::Pulls ReedTuner::of(const BodyModuleParams &params)
	{
		using Key = std::array<double, 9>;
		thread_local std::vector<std::pair<Key, Pulls>> known;
		const auto &reed = params.reed;
		const Key key{static_cast<double>(params.geom), reed.resonance, reed.ring, reed.opening, reed.cutoff, params.hardness, params.size, params.thickness, params.shape};
		for (const auto &[made, pulls] : known)
			if (made == key)
				return pulls;
		Pulls pulls{};
		for (int i = 0; i < TRIED; ++i)
			pulls[static_cast<std::size_t>(i)] = cut(params, Tuning::noteFrequency(LOWEST + i * STEP));
		if (known.size() >= REMEMBERED)
			known.erase(known.begin());
		known.emplace_back(key, pulls);
		return pulls;
	}

	void ReedTuner::tune(const BodyModuleParams &params, NoteMap &map)
	{
		if (!map.active || !Reeds::is(params))
			return;
		const auto pulls = of(params);
		auto half = pulls, whole = pulls;
		if (params.blow.wheelFrees)
		{
			auto freed = params;
			freed.reed.opening = params.reed.opening * Reeds::room(0.5);
			half = of(freed);
			freed.reed.opening = params.reed.opening * Reeds::room(1.0);
			whole = of(freed);
		}
		for (int k = 0; k < NOTE_MAP_SIZE; ++k)
		{
			const double place = std::clamp((NOTE_MAP_LOWEST_NOTE + k - LOWEST) / static_cast<double>(STEP), 0.0, TRIED - 1.0);
			const auto low = static_cast<std::size_t>(std::min(static_cast<int>(place), TRIED - 2));
			const auto at = [&](const Pulls &of) { return of[low] + (place - static_cast<double>(low)) * (of[low + 1] - of[low]); };
			map.notes[k].pull = at(pulls);
			map.notes[k].freer[0] = at(half);
			map.notes[k].freer[1] = at(whole);
		}
	}
}
