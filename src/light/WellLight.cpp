// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/WellLight.h"
#include <cmath>
#include "light/ScreenColour.h"

namespace instrument::light
{
	namespace
	{
		constexpr int STOPS = 16;
		constexpr float LOW_REACH = 0.9f, HIGH_REACH = 0.4f; // of the height, how far a pitch tints: a deep sound fills the ground
		constexpr float CONTRAST = 1.8f;					  // of the levels
		constexpr float EXPOSURE = 0.8f, FULL = 0.34f;		  // how fast the light builds up, and the most it covers the ground
		constexpr float REST_EXPOSURE = 0.3f, REST = 0.08f;
	}

	bool WellLight::moves(const LightBoard::Module &light) { return light.loudness > 0.0f; }

	template <typename Share> juce::Colour WellLight::cover(Share share) const
	{
		LinearColour colour;
		float sounding = 0.0f, still = 0.0f;
		for (int p = 0; p < PITCHES; ++p)
		{
			const auto i = static_cast<std::size_t>(p);
			if (light.level[i] <= 0.0f && light.resting[i] <= 0.0f)
				continue;
			const float part = share(static_cast<float>(p) / (PITCHES - 1)), bright = std::pow(light.level[i], CONTRAST) * part;
			colour += PitchColour::of(light.hz[i]) * bright;
			sounding += bright;
			still += light.resting[i] * light.resting[i] * part;
		}
		const float own = -FULL * std::expm1(-EXPOSURE * sounding), rest = -REST * std::expm1(-REST_EXPOSURE * still) * (1.0f - own);
		const auto tint = sounding > 0.0f ? module.interpolatedWith(screenColour(colour * (1.0f / sounding)), own / (own + rest)) : module;
		return tint.withAlpha(own + rest);
	}

	juce::Colour WellLight::at(float height) const
	{
		return well.overlaidWith(cover([height](float place)
		{
			const float way = (height - place) / (LOW_REACH + (HIGH_REACH - LOW_REACH) * place), near = std::max(0.0f, 1.0f - way * way);
			return near * near;
		}));
	}

	void WellLight::paintGlow(juce::Graphics &g, juce::Point<float> centre, float radius) const
	{
		glow(g, centre, radius, cover([](float) { return 1.0f; }));
	}

	void WellLight::glow(juce::Graphics &g, juce::Point<float> centre, float radius, juce::Colour colour)
	{
		juce::ColourGradient gradient(colour, centre, colour.withAlpha(0.0f), centre.translated(radius, 0.0f), true);
		for (int i = 1; i < STOPS; ++i) // no rim is seen
		{
			const float along = static_cast<float>(i) / STOPS, inside = 1.0f - along * along;
			gradient.addColour(along, colour.withMultipliedAlpha(inside * inside));
		}
		g.setGradientFill(gradient);
		g.fillEllipse(juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre));
	}

	void WellLight::paint(juce::Graphics &g, const juce::Path &ground) const
	{
		const auto place = ground.getBounds();
		juce::ColourGradient gradient(at(0.0f), place.getBottomLeft(), at(1.0f), place.getTopLeft(), false);
		for (int i = 1; i < STOPS; ++i)
			gradient.addColour(static_cast<double>(i) / STOPS, at(static_cast<float>(i) / STOPS));
		g.setGradientFill(gradient);
		g.fillPath(ground);
	}
}
