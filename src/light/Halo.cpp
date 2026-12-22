// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Halo.h"
#include <cmath>
#include "PitchColour.h"

namespace instrument::light
{
	namespace
	{
		constexpr int STOPS = 28;
		constexpr float NARROWEST = 0.12f;				// of the radius, the glow of the highest pitch
		constexpr float CONTRAST = 2.4f;				// of the levels
		constexpr float EXPOSURE = 1.5f, FULL = 0.94f;	// how fast the light builds up, and how opaque it gets
		constexpr float REST_EXPOSURE = 0.35f, REST = 0.34f;
		constexpr double RING_SECONDS = 0.9;			// from the body to the rim
		constexpr float RING_FROM = 0.25f, RING_ALPHA = 0.4f;

		juce::Colour seen(const LinearColour &c)
		{
			return juce::Colour::fromFloatRGBA(PitchColour::encoded(c.r), PitchColour::encoded(c.g), PitchColour::encoded(c.b), 1.0f);
		}
	}

	bool Halo::moves(const LightBoard::Module &light) { return light.loudness > 0.0f || (light.ages.front() >= 0.0 && light.ages.front() < RING_SECONDS); }

	void Halo::paint(juce::Graphics &g, juce::Point<float> centre, float radius) const
	{
		struct Glow
		{
			LinearColour colour;
			float bright, still, narrow; // 1 / (its radius)^2
		};
		std::array<Glow, PITCHES> glows;
		std::size_t count = 0;
		for (int p = 0; p < PITCHES; ++p)
		{
			const auto at = static_cast<std::size_t>(p);
			if (light.level[at] <= 0.0f && light.resting[at] <= 0.0f)
				continue;
			const float wide = 1.0f - (1.0f - NARROWEST) * static_cast<float>(p) / (PITCHES - 1);
			const float bright = std::pow(light.level[at], CONTRAST);
			glows[count++] = {PitchColour::of(light.hz[at]) * bright, bright, light.resting[at] * light.resting[at], 1.0f / (wide * wide)};
		}
		juce::ColourGradient gradient(module.withAlpha(0.0f), centre, module.withAlpha(0.0f), centre.translated(radius, 0.0f), true);
		gradient.clearColours();
		for (int i = 0; i <= STOPS; ++i)
		{
			const float along = static_cast<float>(i) / STOPS;
			LinearColour colour;
			float sounding = 0.0f, still = 0.0f;
			for (std::size_t k = 0; k < count; ++k)
			{
				const float inside = std::max(0.0f, 1.0f - along * along * glows[k].narrow), share = inside * inside;
				colour += glows[k].colour * share;
				sounding += glows[k].bright * share;
				still += glows[k].still * share;
			}
			const float own = -FULL * std::expm1(-EXPOSURE * sounding), rest = -REST * std::expm1(-REST_EXPOSURE * still) * (1.0f - own), alpha = own + rest;
			const auto tint = sounding > 0.0f ? module.interpolatedWith(seen(colour * (1.0f / sounding)), own / alpha) : module;
			gradient.addColour(along, tint.withAlpha(alpha));
		}
		g.setGradientFill(gradient);
		g.fillEllipse(juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre));
		for (const double age : light.ages)
		{
			if (age < 0.0 || age >= RING_SECONDS)
				continue;
			const auto way = static_cast<float>(age / RING_SECONDS), r = radius * (RING_FROM + (1.0f - RING_FROM) * way);
			g.setColour(module.withAlpha(RING_ALPHA * (1.0f - way) * (1.0f - way)));
			g.drawEllipse(juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(centre), 1.0f + 2.0f * (1.0f - way));
		}
	}
}
