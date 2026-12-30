// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/FigureEar.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include "core/feel/MirrorConstants.hpp"
#include "core/feel/PocketEar.h"

namespace instrument
{
	namespace
	{
		constexpr int CELLS = RhythmFigure::PER_QUARTER, SIXTEENTH = CELLS / 4, TRIPLET = CELLS / 3;

		// Two stretches of the same length: what they share, against all that they have. What is not sure says nothing.
		class Likeness
		{
		public:
			void add(float a, float b)
			{
				if (a < 0.0f || b < 0.0f)
					return;
				shared += std::min(a, b);
				all += a + b;
			}
			bool any() const { return all > 0.0; }
			double value() const { return any() ? 2.0 * shared / all : 0.0; }

		private:
			double shared = 0.0, all = 0.0;
		};

		struct Placed
		{
			double cell = 0.0; // before it is brought to its place
			float strength = 0.0f;
			bool doubtful = false;
		};

		double off(double cell, int apart) { return std::abs(cell - apart * std::round(cell / apart)); }
	}

	void FigureEar::lay(const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket, Line &line)
	{
		line.fill(0.0f);
		const auto end = std::llround((now - origin) * CELLS);
		std::array<Placed, 32> beat; // of one beat: its strokes say together whether it goes by three
		int count = 0;
		long long current = 0;
		const auto cellIn = [&](const FigureStroke &one) { return CELLS * PocketEar::straight(pocket, grid, one.quarter - pocket.lag / secondsPerQuarter - origin); };
		const double from = now - static_cast<double>(LINE) / CELLS, until = now + 0.5;
		// Between two beats, a stroke alone may be a late sixteenth as well as a triplet: it goes as all the others do.
		double allFour = 0.0, allThree = 0.0;
		heard.between(from, until, [&](const FigureStroke &one)
		{
			allFour += off(cellIn(one), SIXTEENTH);
			allThree += off(cellIn(one), TRIPLET);
		});
		const bool threes = allThree < mirror::THREES * allFour;
		const auto close = [&]
		{
			double four = 0.0, three = 0.0;
			int between = 0;
			for (int i = 0; i < count; ++i)
			{
				const double cell = beat[static_cast<std::size_t>(i)].cell;
				four += off(cell, SIXTEENTH);
				three += off(cell, TRIPLET);
				between += off(cell, CELLS) > 0.5 * SIXTEENTH ? 1 : 0;
			}
			const int apart = (between > 1 ? three < mirror::THREES * four : threes) ? TRIPLET : SIXTEENTH;
			for (int i = 0; i < count; ++i)
			{
				const auto &one = beat[static_cast<std::size_t>(i)];
				const auto at = apart * std::llround(one.cell / apart) - (end - LINE);
				if (at < 0 || at >= LINE)
					continue;
				auto &here = line[static_cast<std::size_t>(at)];
				here = one.doubtful ? (here > 0.0f ? here : UNSURE) : std::max(here, one.strength);
			}
			count = 0;
		};
		heard.between(from, until, [&](const FigureStroke &one)
		{
			const double at = cellIn(one) / CELLS;
			const auto its = static_cast<long long>(std::floor(at + 0.1));
			if (count > 0 && (its != current || count == static_cast<int>(beat.size())))
				close();
			current = its;
			beat[static_cast<std::size_t>(count++)] = {at * CELLS, one.strength, one.doubtful};
		});
		close();
	}

	bool FigureEar::isPlain(const RhythmFigure &figure)
	{
		int first = -1, last = -1, apart = 0;
		bool even = true;
		for (int i = 0; i < figure.cells; ++i)
		{
			if (figure.force[static_cast<std::size_t>(i)] < mirror::ACCENT)
				continue;
			if (first < 0)
				first = i;
			else if (apart == 0)
				apart = i - last;
			else
				even &= i - last == apart;
			last = i;
		}
		return first < 0 || (even && (apart == 0 || first + figure.cells - last == apart));
	}

	HeardFigure FigureEar::listen(const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket)
	{
		Line line;
		lay(heard, grid, origin, now, secondsPerQuarter, pocket, line);
		const int bar = static_cast<int>(std::lround(grid.barQuarters() * CELLS));
		const auto end = std::llround((now - origin) * CELLS);
		HeardFigure best;
		double explains = 0.0;
		int length = 0;
		for (const int cells : {grid.numerator() % 2 == 0 && bar >= 2 * CELLS ? bar / 2 : 0, bar, 2 * bar})
		{
			const double cost = mirror::LONGER * length++;
			if (cells <= 0 || cells > RhythmFigure::MOST)
				continue;
			const auto from = [&](int back) { return line.begin() + (LINE - (back + 1) * cells); };
			double sum = 0.0;
			int again = 0;
			for (; (again + 2) * cells <= LINE; ++again)
			{
				Likeness both;
				for (int i = 0; i < cells; ++i)
					both.add(from(0)[i], from(again + 1)[i]);
				if (both.value() < mirror::SAME)
					break;
				sum += both.value();
			}
			if (again == 0)
				continue;
			HeardFigure found;
			found.cycles = again + 1;
			found.bars = static_cast<double>(found.cycles * cells) / bar;
			found.figure.cells = cells;
			int places = 0;
			float most = 0.0f;
			for (int i = 0; i < cells; ++i)
			{
				float strength = 0.0f;
				int struck = 0, known = 0;
				for (int k = 0; k < found.cycles; ++k)
					if (const float one = from(k)[i]; one >= 0.0f)
					{
						++known;
						struck += one > 0.0f ? 1 : 0;
						strength += one;
					}
				if (struck == 0 || 2 * struck < known)
					continue;
				++places;
				most = std::max(most, found.figure.force[static_cast<std::size_t>(found.figure.place(end - cells + i))] = strength / static_cast<float>(struck));
			}
			for (auto &one : found.figure.force)
				one = most > 0.0f ? one / most : 0.0f;
			if (isPlain(found.figure))
				continue;
			// The more he plays, the more two bars have in common whatever he plays: what counts is that they are alike in that place and no other.
			Likeness anywhere;
			for (int by = SIXTEENTH; by < cells; by += SIXTEENTH)
				for (int i = 0; i < cells; ++i)
					anywhere.add(from(0)[i], from(1)[(i + by) % cells]);
			const double like = sum / again, chance = anywhere.value(), evidence = static_cast<double>(places) * again;
			found.sure = std::max(0.0, (like - chance) / std::max(1.0e-6, 1.0 - chance)) * evidence / (evidence + mirror::DOUBT);
			if (like - cost > explains)
			{
				explains = like - cost;
				best = found;
			}
		}
		return best;
	}

	double FigureEar::agrees(const RhythmFigure &figure, const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter, const Pocket &pocket)
	{
		Line line;
		lay(heard, grid, origin, now, secondsPerQuarter, pocket, line);
		const int bar = std::min(LINE, static_cast<int>(std::lround(grid.barQuarters() * CELLS)));
		const auto end = std::llround((now - origin) * CELLS);
		const float most = *std::max_element(line.end() - bar, line.end());
		if (figure.cells <= 0 || most <= 0.0f)
			return -1.0;
		Likeness both;
		for (int i = 0; i < bar; ++i)
		{
			const float one = line[static_cast<std::size_t>(LINE - bar + i)];
			both.add(one > 0.0f ? one / most : one, figure.at(end - bar + i));
		}
		return both.any() ? both.value() : -1.0;
	}

	double FigureEar::alike(const RhythmFigure &a, const RhythmFigure &b)
	{
		if (a.cells <= 0 || b.cells <= 0)
			return 0.0;
		Likeness both;
		for (int i = 0, all = std::lcm(a.cells, b.cells); i < all; ++i)
			both.add(a.at(i), b.at(i));
		return both.value();
	}
}
