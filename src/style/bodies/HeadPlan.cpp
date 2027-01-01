// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/HeadPlan.h"
#include <cmath>
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/speech/MouthStrokes.h"

using sketch::Spot;

namespace
{
	// The palate, then the back of the throat, from behind the teeth to the folds.
	constexpr float ROOF[][2] = {{132, 190}, {142, 172}, {158, 152}, {184, 133}, {216, 123}, {248, 122}, {276, 130}, {299, 147}, {314, 170}, {324, 200}, {329, 232}, {331, 264}, {330, 296}, {327, 330}};
	constexpr int LAST = static_cast<int>(sizeof(ROOF) / sizeof(*ROOF)) - 1;
	constexpr float LONG = 391.0f;							// of that line on the plan
	constexpr float DEEPEST = 84.0f;						// the floor of the mouth
	constexpr float LIP_WIDTH = 3.6f;						// cm, from one corner to the other: an opening of so many cm^2 is that wide and the rest high (estimate)
	constexpr float SHEET_SCALE = 0.42f, SHEET_LEFT = 45.0f; // 430 by 392 in the sheet of BodySketch
	constexpr int PUFFS = 30;
	constexpr float CROSSES = 0.55f, OUTSIDE = 0.3f; // of the way each second, slowed down for the eye; the share of it past the lips
	constexpr float NOSE_DOOR = 0.6f;				 // where the soft palate opens

	Spot along(float u)
	{
		const float x = juce::jlimit(0.0f, 0.9999f, u) * LAST, t = x - std::floor(x);
		const int i = static_cast<int>(x);
		const auto p = [](int k) { return Spot(ROOF[juce::jlimit(0, LAST, k)][0], ROOF[juce::jlimit(0, LAST, k)][1]); };
		const Spot a = p(i - 1), b = p(i), c = p(i + 1), d = p(i + 2);
		return (b * 2.0f + (c - a) * t + (a * 2.0f - b * 5.0f + c * 4.0f - d) * t * t + (b * 3.0f - a - c * 3.0f + d) * t * t * t) * 0.5f;
	}

	float part(float x) { return x - std::floor(x); }
}

juce::AffineTransform HeadPlan::onSheet() { return juce::AffineTransform::scale(-SHEET_SCALE, SHEET_SCALE).translated(SHEET_LEFT + 430.0f * SHEET_SCALE, 2.0f); }

HeadPlan::HeadPlan(const ui::BodyPose &shown) : pose(shown)
{
	namespace anatomy = instrument::anatomy;
	const auto &o = pose.organs;
	instrument::MouthGesture g{o[0], o[1], o[2], o[3], o[4], o[5], pose.ring};
	auto air = instrument::Mouth::airway(pose.singer, g);
	instrument::MouthStrokes::put(air, pose.strokes);
	const double scale = LONG / (anatomy::LIP_PLACE * 100.0 * air.step);
	for (int i = 0; i < instrument::AIRWAY_SECTIONS; ++i)
		wide[i] = scale * 2.0 * std::sqrt(air.area[i] / juce::MathConstants<double>::pi);
	const auto lips = static_cast<float>(air.area[instrument::AIRWAY_SECTIONS - 1]);
	gap = static_cast<float>(scale) * lips / LIP_WIDTH;
	round = static_cast<float>(scale * anatomy::LIPS_PUSHED * instrument::Mouth::pouting(g).push);
	jaw = 6.0f + 26.0f * o[0];
	folds = 352.0f - 13.0f * (2.0f * o[4] - 1.0f);
	hump = 1.0f - static_cast<float>(anatomy::TONGUE.at(o[1]) / anatomy::LIP_PLACE);
	sings = pose.energy > 0.0f && !pose.inhales;
	parted = pose.inhales ? 9.0f : sings ? pose.energy * (2.2f + 2.2f * sketch::sway(pose, 47.0f)) : 4.0f;
}

float HeadPlan::width(float u) const
{
	const double x = juce::jlimit(0.0, instrument::AIRWAY_SECTIONS - 1.001, (1.0 - u) * instrument::anatomy::LIP_PLACE - 0.5);
	const int i = static_cast<int>(x);
	return juce::jmin(DEEPEST, static_cast<float>(wide[i] + (x - i) * (wide[i + 1] - wide[i])));
}

Spot HeadPlan::under(float u, float distance) const
{
	const Spot way = along(u + 0.004f) - along(u - 0.004f);
	const float length = juce::jmax(1e-4f, way.getDistanceFromOrigin());
	return along(u) + Spot(-way.y, way.x) * (distance / length);
}

std::vector<Spot> HeadPlan::roof(float from, float to, const std::function<float(float)> &distance) const
{
	constexpr int STEPS = 44;
	std::vector<Spot> out;
	for (int i = 0; i <= STEPS; ++i)
	{
		const float u = from + (to - from) * i / STEPS;
		out.push_back(under(u, distance(u)));
	}
	return out;
}

std::vector<Spot> HeadPlan::palate() const
{
	const float hang = 17.0f * pose.organs[5];
	return roof(0.47f, 0.66f, [hang](float u) { return hang * (u - 0.47f) / 0.19f; });
}

// The air goes out as the breath sounds, and comes back in as the lungs fill.
std::vector<HeadPlan::Puff> HeadPlan::puffs() const
{
	std::vector<Puff> out;
	const float strength = pose.inhales ? 0.7f : pose.energy;
	if (strength <= 0.0f)
		return out;
	const float nasal = juce::jlimit(0.0f, 1.0f, pose.organs[5]), shut = juce::jlimit(0.0f, 1.0f, gap / 4.0f);
	for (int i = 0; i < PUFFS; ++i)
	{
		const float shift = part(i * 0.618034f), side = part(i * 0.754878f) - 0.5f;
		const float gone = part(static_cast<float>(std::fmod(pose.time * CROSSES * (0.8 + 0.4 * part(i * 0.569840f)), 1.0)) + shift), way = pose.inhales ? 1.0f - gone : gone;
		const bool byNose = part(i * 0.381966f) < nasal * (1.3f - 0.8f * shut);
		const float u = 1.0f - way / (1.0f - OUTSIDE);
		if (u > (byNose ? NOSE_DOOR : 0.0f))
			out.push_back({under(u, width(u) * (0.5f + 0.7f * side)), strength * 0.8f});
		else if (byNose)
		{
			const float up = juce::jlimit(0.0f, 1.0f, (NOSE_DOOR - u) / 0.75f);
			out.push_back({{318.0f - 246.0f * up, 150.0f - 52.0f * std::sin(juce::MathConstants<float>::pi * juce::jmin(1.0f, up * 1.02f)) + side * 12.0f}, strength * 0.8f * (1.0f - 0.7f * up)});
		}
		else
		{
			const float past = -u * (1.0f - OUTSIDE) / OUTSIDE;
			out.push_back({{96.0f - round - 52.0f * past, 194.0f + gap / 2.0f + side * (gap * 0.7f + 34.0f * past)}, strength * 0.8f * shut * (1.0f - past)});
		}
	}
	return out;
}
