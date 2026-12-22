// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/SingerAirways.h"
#include <algorithm>
#include <cmath>
#include "core/VocalConstants.hpp"
#include "core/player/AirwayAcoustics.h"
#include "core/player/Physiques.hpp"
#include "models/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		using namespace anatomy;

		double areaAt(const AirwayShape &shape, double place)
		{
			const double x = std::clamp(place / shape.step - 0.5, 0.0, AIRWAY_SECTIONS - 1.0);
			const int i = std::min(static_cast<int>(x), AIRWAY_SECTIONS - 2);
			return shape.area[i] + (x - i) * (shape.area[i + 1] - shape.area[i]);
		}

		// Each region of the man's tract takes the woman's length.
		AirwayShape womans(const AirwayShape &man)
		{
			const double pharynx = man.step * AIRWAY_SECTIONS - EPILARYNX - MOUTH;
			const double throat = EPILARYNX * WOMAN_EPILARYNX, neck = pharynx * WOMAN_PHARYNX;
			AirwayShape woman;
			woman.step = (throat + neck + MOUTH * WOMAN_MOUTH) / AIRWAY_SECTIONS;
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			{
				const double x = (i + 0.5) * woman.step;
				const double place = x < throat ? x / WOMAN_EPILARYNX
					: x < throat + neck ? EPILARYNX + (x - throat) / WOMAN_PHARYNX : EPILARYNX + pharynx + (x - throat - neck) / WOMAN_MOUTH;
				woman.area[i] = areaAt(man, place) * WOMAN_AREA;
			}
			return woman;
		}

		constexpr double OPEN_VOWEL = 0.25;
		constexpr double FIRST_OVER_NOTE = 1.1; // the folds sing best just under the first resonance

		// The tongue moves by proportion: a narrow place opens first.
		AirwayShape morph(const AirwayShape &a, const AirwayShape &b, double t)
		{
			AirwayShape result;
			result.step = a.step + t * (b.step - a.step);
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
				result.area[i] = std::pow(a.area[i], 1.0 - t) * std::pow(b.area[i], t);
			return result;
		}

		AirwayShape openMouth()
		{
			AirwayShape open = MAN[VowelA];
			const double behindMouth = open.step * AIRWAY_SECTIONS - MOUTH;
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
				open.area[i] *= std::pow(WIDEST_LIPS, std::max(0.0, ((i + 0.5) * open.step - behindMouth) / MOUTH));
			open.step *= RAISED_LARYNX;
			return open;
		}

		AirwayShape ofSinger(int singer, AirwayShape shape)
		{
			if (singer != SingerMan)
				shape = womans(shape);
			if (singer == SingerChild)
			{
				shape.step *= CHILD_LENGTH;
				for (double &a : shape.area)
					a *= CHILD_AREA;
			}
			return shape;
		}

		AirwayShape bronchi(double scale)
		{
			double total = 0.0;
			for (const auto &tube : AIRWAYS)
				total += tube.length;
			AirwayShape shape;
			shape.step = total / AIRWAY_SECTIONS;
			int generation = 0;
			double end = AIRWAYS[0].length;
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			{
				while ((i + 0.5) * shape.step > end)
					end += AIRWAYS[++generation].length;
				shape.area[i] = AIRWAYS[generation].area * scale * scale;
			}
			shape.step *= scale;
			return shape;
		}
	}

	AirwayShape SingerAirways::shape(int singer, double vowel, double mouth)
	{
		const double position = std::clamp(vowel, 0.0, 1.0) * (VOWELS - 1);
		const int from = std::min(static_cast<int>(position), VOWELS - 2);
		return ofSinger(singer, morph(morph(MAN[from], MAN[from + 1], position - from), openMouth(), mouth));
	}

	SingerAirways::SingerAirways()
	{
		for (int who = 0; who < SINGER_COUNT; ++who)
		{
			for (int mouth = 0; mouth < MOUTHS; ++mouth)
				for (int i = 0; i < SHAPES; ++i)
					above[who][mouth][i] = AirwayAcoustics::solve(shape(who, static_cast<double>(i) / (SHAPES - 1), static_cast<double>(mouth) / (MOUTHS - 1)));
			for (int i = 0; i < TONGUES; ++i)
				tongue[who][i] = AirwayAcoustics::solve(ofSinger(who, morph(MAN[VowelI], MAN[VowelU], static_cast<double>(i) / (TONGUES - 1))));
			below[who] = AirwayAcoustics::solve(bronchi(physique::PEOPLE[who].windpipe), LUNG_MODES);
		}
	}

	const SingerAirways &SingerAirways::get()
	{
		static const SingerAirways airways;
		return airways;
	}

	namespace
	{
		AirwayModes between(const AirwayModes &a, const AirwayModes &b, double t)
		{
			AirwayModes modes;
			modes.count = a.count;
			for (int k = 0; k < modes.count; ++k)
			{
				const auto mix = [&](const double (&x)[AIRWAY_MODES], const double (&y)[AIRWAY_MODES]) { return x[k] + t * (y[k] - x[k]); };
				modes.hz[k] = mix(a.hz, b.hz);
				modes.decay[k] = mix(a.decay, b.decay);
				modes.glottis[k] = mix(a.glottis, b.glottis);
				modes.radiated[k] = mix(a.radiated, b.radiated);
			}
			return modes;
		}

		// The same air spread over a longer tube.
		AirwayModes lengthened(AirwayModes modes, double stretch)
		{
			const double lower = 1.0 / stretch, thinner = std::sqrt(lower);
			for (int k = 0; k < modes.count; ++k)
			{
				modes.hz[k] *= lower;
				modes.decay[k] *= lower;
				modes.glottis[k] *= thinner;
				modes.radiated[k] *= thinner * lower;
			}
			return modes;
		}
	}

	AirwayModes SingerAirways::tract(int singer, double vowel, double note, double stretch) const
	{
		const auto &singers = above[std::clamp(singer, 0, SINGER_COUNT - 1)];
		const double position = std::clamp(vowel, 0.0, 1.0) * (SHAPES - 1);
		const int from = std::min(static_cast<int>(position), SHAPES - 2);
		const double t = position - from;
		const double wanted = note * FIRST_OVER_NOTE * stretch;
		const auto first = [&](int mouth) { return singers[mouth][from].hz[0] + t * (singers[mouth][from + 1].hz[0] - singers[mouth][from].hz[0]); };
		int mouth = 0;
		while (mouth < MOUTHS - 2 && first(mouth + 1) < wanted)
			++mouth;
		const double narrow = first(mouth), wide = first(mouth + 1);
		const double open = wide > narrow ? std::clamp((wanted - narrow) / (wide - narrow), 0.0, 1.0) : 0.0;
		auto modes = between(between(singers[mouth][from], singers[mouth][from + 1], t), between(singers[mouth + 1][from], singers[mouth + 1][from + 1], t), open);
		return lengthened(modes, stretch);
	}

	AirwayModes SingerAirways::overtone(int singer, double harmonic, double stretch) const
	{
		const auto &shapes = tongue[std::clamp(singer, 0, SINGER_COUNT - 1)];
		const double wanted = harmonic * stretch;
		int from = 0; // the second resonance falls from i to u
		while (from < TONGUES - 2 && shapes[from + 1].hz[1] > wanted)
			++from;
		const double high = shapes[from].hz[1], low = shapes[from + 1].hz[1];
		return lengthened(between(shapes[from], shapes[from + 1], std::clamp((high - wanted) / (high - low), 0.0, 1.0)), stretch);
	}

	AirwayModes SingerAirways::mouth(const BodyModuleParams &p, double note)
	{
		if (p.geom != GEOM_VOCAL_TRACT)
			return get().tract(p.singer, OPEN_VOWEL, note);
		const double stretch = p.size / vocal::TRACT_LENGTHS[std::clamp(p.singer, 0, SINGER_COUNT - 1)];
		if (p.vocal.style == vocal::Overtone)
			return get().overtone(p.singer, note * std::clamp(p.harmonic, vocal::FIRST_PARTIAL, vocal::LAST_PARTIAL), stretch);
		return get().tract(p.singer, p.shape, note, stretch);
	}
}
