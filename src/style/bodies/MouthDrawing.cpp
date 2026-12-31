// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/BodyDrawings.h"
#include <cmath>
#include "core/winds/MouthConstants.hpp"

using namespace sketch;

void bodies::drawMouth(BodySketch &s)
{
	enum { Jaw, Tongue, Height, Lips, Larynx, Velum };
	const auto &o = s.pose.organs;
	const float narrow = 0.38f + 0.38f * o[Tongue];
	const auto mix = [](float a, float b, float c, float d, float u) { const float v = 1.0f - u; return v * v * v * a + 3.0f * v * v * u * b + 3.0f * v * u * u * c + u * u * u * d; };
	const auto along = [&](float u) { return Spot(mix(96.0f, 96.0f, 104.0f, 196.0f, u), mix(154.0f, 72.0f, 46.0f, 72.0f + 6.0f * o[Jaw], u)); };
	const float ripple = s.pose.energy;
	const auto open = [&](float u)
	{
		const float mouth = 13.0f * o[Jaw] * juce::jmax(0.0f, u - 0.5f) * 2.0f, throat = u < 0.5f ? 7.0f * (1.0f - o[Tongue] * 0.4f) : 3.0f;
		const float hump = std::exp(-juce::square((u - narrow) / 0.13f)), lips = u > 0.9f ? 0.12f + 1.13f * o[Lips] : 1.0f;
		const float tube = 1.0f - 0.7f * s.pose.ring * juce::jlimit(0.0f, 1.0f, (0.2f - u) / 0.06f);
		return juce::jmax(1.5f, (8.0f + mouth + throat) * (1.0f - 0.82f * o[Height] * hump) * lips * tube * (1.0f + 0.04f * ripple * sway(s.pose, 9.0f, -8.0f * u)));
	};
	const juce::Colour face(0xffC9BFB2);
	Path profile;
	profile.startNewSubPath(150.0f, 2.0f);
	profile.quadraticTo(196.0f, 6.0f, 204.0f, 32.0f);
	profile.quadraticTo(206.0f, 42.0f, 220.0f, 54.0f);
	profile.quadraticTo(222.0f, 60.0f, 208.0f, 62.0f);
	profile.startNewSubPath(206.0f, 84.0f + 14.0f * o[Jaw]);
	profile.quadraticTo(214.0f, 92.0f + 16.0f * o[Jaw], 200.0f, 106.0f + 16.0f * o[Jaw]);
	profile.quadraticTo(180.0f, 124.0f + 14.0f * o[Jaw], 138.0f, 130.0f);
	profile.lineTo(134.0f, 160.0f);
	s.line(profile, 2.4f, 0.7f, face);
	const Ribbon tract(along, open);
	s.fill(tract.outline(), 0.35f, juce::Colour(0xffC98A78));
	for (int j = 1; j < 10; ++j)
		s.line(tract.rung(j / 10.0f), 1.0f + 2.0f * s.pose.energy * std::abs(sway(s.pose, 3.0f, j * 0.5f)), 0.65f);
	s.line(tract.inner(-1.0f), 2.4f, 1.0f);
	s.line(tract.inner(1.0f), 2.4f, 1.0f);
	Path nose;
	nose.startNewSubPath(124.0f, 66.0f);
	nose.quadraticTo(150.0f, 28.0f, 212.0f, 50.0f);
	s.line(nose, 1.5f + 7.0f * o[Velum], 0.25f + 0.5f * o[Velum]);
	const float folds = 150.0f - 10.0f * o[Larynx];
	const float reach = 14.0f * std::exp2(s.pose.folds - 0.5f);
	s.line(segment({96.0f - reach, folds}, {96.0f + reach, folds - 6.0f + 4.0f * s.pose.energy * sway(s.pose, 12.0f)}), 3.0f, 1.0f, BONE);
	const auto id = [](int organ) { return instrument::mouth::ORGANS[organ].id; };
	const auto hump = along(narrow);
	s.hold({hump.x + 4.0f, hump.y + open(narrow) + 8.0f}, id(Tongue), 60.0f, id(Height), -60.0f);
	s.hold({198.0f, along(1.0f).y + open(1.0f) + 9.0f}, id(Lips), 50.0f, id(Jaw), 60.0f);
	s.hold({146.0f, 42.0f}, "", 1.0f, id(Velum), 60.0f);
	s.hold({78.0f, folds}, "", 1.0f, id(Larynx), -60.0f);
}
