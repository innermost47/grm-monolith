// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelPetal.h"
#include <cmath>

namespace
{
	constexpr double EASE = 0.09, WAKING = 0.25;		 // s
	constexpr double RINGS[PetalLook::RINGS] = {10.0, 20.0, 30.0}; // s ago
	constexpr float RING_INK = 0.42f;
	constexpr float MOVED = 0.0008f;

	bool glide(float &value, float wanted, double share)
	{
		if (value == wanted)
			return false;
		value = std::abs(wanted - value) < MOVED ? wanted : value + static_cast<float>(share) * (wanted - value);
		return true;
	}
}

float FeelPetal::stood(double ago) const
{
	const double back = ago * RATE + due * RATE;
	const auto whole = static_cast<std::size_t>(back);
	const auto from = [&](std::size_t steps) { return past[(head + past.size() - juce::jmin(past.size() - 1, steps)) % past.size()]; };
	const float a = from(whole), b = from(whole + 1);
	return a + static_cast<float>(back - static_cast<double>(whole)) * (b - a);
}

void FeelPetal::remember(double elapsed)
{
	for (due += elapsed; due >= 1.0 / RATE; due -= 1.0 / RATE)
	{
		head = (head + 1) % past.size();
		past[head] = shown.now;
	}
}

bool FeelPetal::advance(double elapsed)
{
	const auto wanted = answer();
	const auto share = [elapsed](double seconds) { return 1.0 - std::exp(-elapsed / seconds); };
	shown.figure = &figure;
	bool moved = recut();
	moved |= sound(elapsed);
	moved |= shown.outline.approach(wanted.outline, static_cast<float>(share(EASE)));
	moved |= glide(at, wanted.place, share(EASE));
	moved |= glide(shown.now, shown.outline.at(at) * wanted.presence, share(EASE));
	moved |= glide(shown.stored, wanted.stored, share(EASE));
	moved |= glide(shown.body, wanted.body, share(WAKING));
	moved |= glide(shown.awake, wanted.awake ? 1.0f : 0.0f, share(WAKING));
	if (shown.colour != tint)
	{
		shown.colour = tint;
		moved = true;
	}
	remember(elapsed);
	for (std::size_t k = 0; k < shown.rings.size(); ++k)
	{
		const float then = stood(RINGS[k]);
		moved |= std::abs(then - shown.rings[k]) > MOVED;
		if (std::abs(then - shown.rings[k]) > MOVED)
			shown.rings[k] = then;
		shown.fades[k] = RING_INK * (1.0f - static_cast<float>(k) / PetalLook::RINGS);
	}
	for (auto &one : beads)
		if (one.age >= 0.0)
		{
			one.age += elapsed;
			moved = true;
			if (one.age > BEAD_LIFE)
				one.age = -1.0;
		}

	begun.reset();
	sinceStroke += elapsed;
	const float now = struckNow();
	if (strikes(elapsed))
	{
		begun = firm = now;
		sinceStroke = 0.0;
		bead = (bead + 1) % beads.size();
		beads[bead] = {wanted.place, shown.outline.at(wanted.place), 0.0};
	}
	else if (sinceStroke < GROWS)
	{
		firm = juce::jmax(firm, now);
		if (wanted.place > beads[bead].place)
			beads[bead] = {wanted.place, shown.outline.at(wanted.place), beads[bead].age};
	}
	return moved || begun.has_value();
}
