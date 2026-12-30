// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelPlan.h"
#include <cmath>
#include "models/window/ui.hpp"
#include "style/SoftOutline.h"
#include "widgets/knobs/ParamKnob.h"

namespace
{
	constexpr float TURN = juce::MathConstants<float>::twoPi;
	// In rings, px from the flower outwards.
	constexpr float AROUND = 402.0f;												// what stands beside it, on each side
	constexpr float LEAST_FLOWER = 205.0f, LEAST_HALF = 246.0f, MOST_FLOWER = 400.0f; // its radius; half of the height
	constexpr float MODULES_FROM = 7.0f, MODULES_TO = 204.0f, INPUTS_FROM = 214.0f, HEART = -3.0f;
	constexpr float AXIS = 52.0f, AXIS_CARD = 44.0f;								// half heights: where the blocks start, the row between them
	constexpr float NECK = 0.675f, NECK_GAP = 10.0f;								// of the radius: how wide the middle card stays above it
	constexpr float CORNER = 20.0f, THREE_EDGE = 6.0f, INPUT_EDGE = 8.0f;
	constexpr float WAVE = 3.0f, WAVE_LENGTH = 27.0f;								// px: nothing is ruled
	constexpr float KNOB = 84.0f, KNOB_TALL = 78.0f, KNOB_CLOSE = 70.0f, KNOBS_AT = 48.0f;				// px; the last one: where the ring of the first three knobs passes
	constexpr float INPUT_KNOBS[2] = {271.0f, 353.0f}, TITLE = 26.0f;
	constexpr float MANNER_AT = 97.0f, HABITS_AT = 295.0f, HABIT = 176.0f, LEVER = 54.0f, PLAYER = 30.0f, APART = 4.0f;
	constexpr float LETTER = 24.0f, SWITCH = 42.0f, HANDS = 26.0f, NEAR = 7.0f;		// the head of a module: its letter, its switch, who plays it
	constexpr float HEADING = 26.0f, MARGIN = 8.0f, NAMED = 17.0f, LINE = 14.0f, WORDS = 100.0f;	// px, one under the other: these three, its name, each line of how it is
	// Beside it.
	constexpr float FLOWER_SHARE = 0.42f;
	constexpr int GAP = 10, EDGE = 14, CARD = 128, HEAD = 28, CARD_WIDTH = 330, BAR = 12, MARK = 24, STATUS = 150;

	float along(float radius, float down) { return std::sqrt(juce::jmax(0.0f, radius * radius - down * down)); }
	float wave(float angle) { return 0.55f * (6.0f * std::cos(12.0f * angle) + 3.5f * std::cos(20.0f * angle)); }

	SoftOutline::Side arc(float radius, float from, float to)
	{
		SoftOutline::Side side;
		const int steps = juce::jmax(2, static_cast<int>(std::abs(to - from) * radius / 4.0f));
		for (int i = 0; i <= steps; ++i)
		{
			const float angle = from + (to - from) * static_cast<float>(i) / static_cast<float>(steps), reach = radius - wave(angle);
			side.push_back({reach * std::cos(angle), reach * std::sin(angle)});
		}
		return side;
	}

	SoftOutline::Side level(float from, float to, float down) // a line that is not quite straight
	{
		SoftOutline::Side side;
		const int steps = juce::jmax(2, static_cast<int>(std::abs(to - from) / 6.0f));
		for (int i = 0; i <= steps; ++i)
		{
			const float x = from + (to - from) * static_cast<float>(i) / static_cast<float>(steps);
			side.push_back({x, down - WAVE * std::cos(x / WAVE_LENGTH)});
		}
		return side;
	}

	juce::Rectangle<int> box(float x, float y, float width, float height) { return juce::Rectangle<float>(width, height).withCentre({x, y}).toNearestInt(); }
}

FeelPlan::FeelPlan(int width, int height)
{
	const float half = 0.5f * static_cast<float>(height);
	round = half >= LEAST_HALF && 0.5f * static_cast<float>(width) - AROUND >= LEAST_FLOWER;
	round ? ring(static_cast<float>(width), static_cast<float>(height)) : column(width, height);
}

void FeelPlan::ring(float width, float height)
{
	const float middle = 0.5f * width, radius = juce::jmin(MOST_FLOWER, 0.5f * height, middle - AROUND);
	const float neck = NECK * radius, first = radius + MODULES_FROM, last = radius + MODULES_TO, next = radius + INPUTS_FROM, heart = radius + HEART;
	const float tall = juce::jmin(0.5f * height, along(last, neck + CORNER * 1.5f)), slack = juce::jmax(0.0f, middle - radius - AROUND);
	const juce::Point<float> centre(middle, 0.5f * height);
	window = {0, 0, juce::roundToInt(width), juce::roundToInt(height)};
	boardHeight = window.getHeight();
	flower = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre).toNearestInt();
	const auto lay = [&](const SoftOutline &outline, float sx, float sy) { cards.push_back(outline.close(CORNER)); cards.back().applyTransform(juce::AffineTransform::scale(sx, sy).translated(centre)); };

	// The card of the flower: its disc, and what is left above and below it.
	{
		SoftOutline outline;
		const float side = neck - NECK_GAP, meets = std::acos(side / heart), where = along(heart, side);
		outline.line({-side, -tall}, {side, -tall});
		outline.line({side, -tall}, {side, -where});
		outline.add(arc(heart, -meets, meets));
		outline.line({side, where}, {side, tall});
		outline.line({side, tall}, {-side, tall});
		outline.line({-side, tall}, {-side, where});
		outline.add(arc(heart, 0.5f * TURN - meets, 0.5f * TURN + meets));
		outline.line({-side, -where}, {-side, -tall});
		lay(outline, 1.0f, 1.0f);
	}
	// A quarter of each ring, and the row between: the others are its mirrors.
	const auto angleAt = [](float down, float reach) { return std::asin(juce::jlimit(-1.0f, 1.0f, down / reach)); };
	for (const float sx : {-1.0f, 1.0f})
	{
		for (const float sy : {-1.0f, 1.0f})
		{
			SoftOutline module, input;
			module.add(level(along(first, AXIS), along(last, AXIS), AXIS));
			module.add(arc(last, angleAt(AXIS, last), angleAt(tall, last)));
			module.line({along(last, tall), tall}, {neck, tall});
			module.line({neck, tall}, {neck, along(first, neck)});
			module.add(arc(first, std::acos(neck / first), angleAt(AXIS, first)));
			lay(module, sx, sy);
			input.add(level(along(next, AXIS), middle, AXIS));
			input.line({middle, AXIS}, {middle, tall});
			input.line({middle, tall}, {along(next, tall), tall});
			input.add(arc(next, angleAt(tall, next), angleAt(AXIS, next)));
			lay(input, sx, sy);
		}
		SoftOutline manners, levers;
		for (auto *row : {&manners, &levers})
		{
			const bool inner = row == &manners;
			const float from = inner ? first : next, start = along(from, AXIS_CARD), end = inner ? along(last, AXIS_CARD) : middle;
			row->add(level(start, end, -AXIS_CARD + WAVE));
			if (inner)
				row->add(arc(last, -angleAt(AXIS_CARD, last), angleAt(AXIS_CARD, last)));
			else
				row->line({middle, -AXIS_CARD}, {middle, AXIS_CARD});
			row->add(level(end, start, AXIS_CARD));
			row->add(arc(from, angleAt(AXIS_CARD, from), -angleAt(AXIS_CARD, from)));
			lay(*row, sx, 1.0f);
		}
	}

	// On a tall page the ring of the knobs would leave its card: they stay together, near the axis.
	const float filled = juce::jmin(tall, along(radius + KNOBS_AT, neck + 0.5f * KNOB_CLOSE) + 0.5f * KNOB_TALL), room = filled - AXIS - 4.0f;
	for (int i = 0; i < instrument::NUM_MODULES; ++i)
	{
		const float sx = i % 2 == 0 ? -1.0f : 1.0f, sy = i < 2 ? -1.0f : 1.0f;
		const auto at = [&](float x, float y, float w, float h) { return box(centre.x + sx * x, centre.y + sy * y, w, h); };
		auto &module = modules[static_cast<std::size_t>(i)];
		const float each = room / 3.0f, high = juce::jmin(KNOB_TALL, each + 4.0f);
		for (int k = 0; k < 3; ++k)
		{
			const float down = AXIS + 2.0f + each * (static_cast<float>(k) + 0.5f);
			module.knobs[static_cast<std::size_t>(k)] = at(along(radius + KNOBS_AT, down), down, KNOB_CLOSE, high);
		}
		// Beside the first one, its head.
		const auto between = [&](float down) { return 0.5f * (along(radius + KNOBS_AT, down) + 0.5f * KNOB_CLOSE + along(last, down)) - 2.0f; };
		// The two rows away from the axis have room for three, from the flower outwards.
		constexpr std::size_t THREES[2][3] = {{1, 4, 5}, {2, 3, 6}};
		const auto downOf = [&](int row) { return AXIS + 2.0f + each * (static_cast<float>(row) + 1.5f); };
		const auto fromOf = [&](int row) { return juce::jmax(neck, along(first, downOf(row))) + THREE_EDGE; };
		const auto wideOf = [&](int row) { return (along(last, downOf(row)) - THREE_EDGE - fromOf(row)) / 3.0f; };
		const float same = juce::jmin(wideOf(0), wideOf(1)); // one size for all of them
		for (int row = 0; row < 2; ++row)
		{
			for (int place = 0; place < 3; ++place)
				module.knobs[THREES[row][place]] = at(fromOf(row) + wideOf(row) * (static_cast<float>(place) + 0.5f), downOf(row), same, high);
		}
		const float free = 2.0f + 1.5f * each - 0.5f * high;
		const int lines = free >= MARGIN + HEADING + NAMED + 2.0f * LINE ? 2 : 1;
		const float text = HEADING + NAMED + static_cast<float>(lines) * LINE, low = AXIS + MARGIN + 0.5f * text, name = between(low);
		// Read from top to bottom on both sides of the axis: its letter and its switch, its name, how it is.
		const auto word = [&](float x, float top, float w, float h) { return box(centre.x + sx * name + x, centre.y + sy * low - 0.5f * text + top + 0.5f * h, w, h); };
		const float head = LETTER + SWITCH + HANDS + 2.0f * NEAR;
		module.mark = word(0.5f * (LETTER - head), 0.0f, LETTER, HEADING);
		module.lever = word(0.5f * (LETTER - HANDS), 0.0f, SWITCH, HEADING);
		module.player = word(0.5f * (head - HANDS), 0.0f, HANDS, HEADING);
		module.name = word(0.0f, HEADING, WORDS, NAMED);
		module.status = word(0.0f, HEADING + NAMED, WORDS, static_cast<float>(lines) * LINE);

		auto &input = inputs[static_cast<std::size_t>(i)];
		const float heading = tall - TITLE, row = (heading - 14.0f - AXIS) / 2.0f, outside = 0.5f * slack;
		const float from = along(next, heading) + 26.0f, wide = middle - 14.0f - from;
		input.name = at(from + 0.5f * wide, heading, wide, 24.0f);
		input.status = input.name;
		for (int k = 0; k < 4; ++k)
		{
			const int line = sy < 0.0f ? 1 - k / 2 : k / 2, place = sx < 0.0f ? 1 - k % 2 : k % 2;
			const float down = AXIS + 4.0f + row * (static_cast<float>(line) + 0.5f);
			input.knobs[static_cast<std::size_t>(k)] = at(along(radius + INPUT_KNOBS[place] + outside, down), down, KNOB, juce::jmin(KNOB_TALL + 6.0f, row));
		}
		// The row away from the axis is the widest: it has three, the influence at the right.
		{
			const std::size_t head = sy < 0.0f ? 0 : 2;
			const float down = AXIS + 4.0f + 1.5f * row, start = along(next, down) + INPUT_EDGE, each = (middle - INPUT_EDGE - start) / 3.0f;
			const std::size_t threes[] = {head, head + 1, 4};
			for (int k = 0; k < 3; ++k)
				input.knobs[threes[k]] = at(start + each * (static_cast<float>(sx < 0.0f ? 2 - k : k) + 0.5f), down, juce::jmin(KNOB, each), juce::jmin(KNOB_TALL + 6.0f, row));
		}
	}
	for (std::size_t i = 0; i < 2; ++i)
	{
		const float sx = i == 0 ? -1.0f : 1.0f;
		manner[i] = box(centre.x + sx * (radius + MANNER_AT), centre.y - 1.0f, 100.0f, 2.0f * AXIS_CARD - 8.0f);
		habits[i] = box(centre.x + sx * (0.5f * (next + middle)), centre.y, HABIT, 32.0f);
	}
}

void FeelPlan::column(int width, int height)
{
	const int side = juce::jmin(height, juce::roundToInt(FLOWER_SHARE * static_cast<float>(width)));
	flower = juce::Rectangle<int>(0, (height - side) / 2, side, side);
	window = {side + GAP, 0, juce::jmax(1, width - side - GAP), height};
	const int across = window.getWidth() - BAR, columns = juce::jmax(1, (across + GAP) / (CARD_WIDTH + GAP)), wide = (across - (columns - 1) * GAP) / columns;
	int laid = 0;
	const auto take = [&]
	{
		const juce::Rectangle<int> card((laid % columns) * (wide + GAP), (laid / columns) * (CARD + GAP), wide, CARD);
		++laid;
		boardHeight = card.getBottom();
		juce::Path path;
		path.addRoundedRectangle(card.toFloat(), ui::PANEL_CORNER);
		cards.push_back(path);
		return card.reduced(EDGE, 8);
	};
	const auto share = [](juce::Rectangle<int> row, juce::Rectangle<int> *into, int count)
	{
		const int each = row.getWidth() / count;
		for (int i = 0; i < count; ++i)
			into[i] = row.removeFromLeft(each);
	};
	for (auto &input : inputs)
	{
		auto card = take();
		input.name = input.status = card.removeFromTop(HEAD);
		share(card, input.knobs.data(), FeelSeat::OF_AN_INPUT);
	}
	for (auto &module : modules)
	{
		auto card = take();
		auto head = card.removeFromTop(HEAD);
		module.lever = head.removeFromRight(static_cast<int>(LEVER)).withSizeKeepingCentre(static_cast<int>(LEVER), 26);
		head.removeFromRight(static_cast<int>(APART));
		module.player = head.removeFromRight(static_cast<int>(PLAYER)).withSizeKeepingCentre(static_cast<int>(PLAYER), 28);
		module.mark = head.removeFromLeft(MARK).withSizeKeepingCentre(MARK - 4, MARK - 4);
		module.status = head.removeFromRight(juce::jmin(STATUS, head.getWidth() / 2)).withTrimmedRight(8);
		module.name = head.withTrimmedLeft(6);
		module.aside = juce::Justification::centredLeft;
		share(card, module.knobs.data(), FeelSeat::KNOBS);
	}
	auto card = take();
	share(card, manner.data(), 2);
	card = take();
	for (auto &one : habits)
		one = card.removeFromTop(card.getHeight() / (&one == &habits.front() ? 2 : 1)).withSizeKeepingCentre(juce::jmin(card.getWidth(), static_cast<int>(HABIT)), 32);
}
