// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Textures.h"
#include "../models/ui.hpp"
#include "Skins.h"
#include <map>
#include <memory>
#include <cmath>
#include <vector>

namespace
{
	constexpr int SIDE = 256;
	constexpr int SEED = 20261222;
	constexpr int BLUR_PASSES = 3; // of a box: close to a bell curve

	using Field = std::vector<float>;

	// Averages along one direction, wrapping at the edge.
	void blur(Field &field, int radius, bool across)
	{
		if (radius < 1)
			return;
		const int step = across ? 1 : SIDE, line = across ? SIDE : 1;
		Field out(field.size());
		for (int l = 0; l < SIDE; ++l)
		{
			const auto at = [&](int i) { return static_cast<size_t>(l * line + ((i + SIDE) % SIDE) * step); };
			float sum = 0.0f;
			for (int i = -radius; i <= radius; ++i)
				sum += field[at(i)];
			for (int i = 0; i < SIDE; ++i)
			{
				out[at(i)] = sum;
				sum += field[at(i + radius + 1)] - field[at(i - radius)];
			}
		}
		field.swap(out);
	}

	// Smooth noise of unit deviation, `wide` by `high` pixels to a grain.
	Field grain(juce::Random &random, int wide, int high)
	{
		Field field(SIDE * SIDE);
		for (auto &v : field)
			v = random.nextFloat() - 0.5f;
		for (int pass = 0; pass < BLUR_PASSES; ++pass)
		{
			blur(field, wide / 2, true);
			blur(field, high / 2, false);
		}
		double mean = 0.0, power = 0.0;
		for (float v : field)
			mean += v;
		mean /= static_cast<double>(field.size());
		for (float v : field)
			power += (v - mean) * (v - mean);
		const double scale = 1.0 / std::sqrt(power / static_cast<double>(field.size()) + 1e-20);
		for (auto &v : field)
			v = static_cast<float>((v - mean) * scale);
		return field;
	}

	// Light where the field is above zero, shade below.
	template <class Height>
	juce::Image veil(float strength, Height height)
	{
		juce::Image image(juce::Image::ARGB, SIDE, SIDE, true);
		juce::Image::BitmapData pixels(image, juce::Image::BitmapData::writeOnly);
		constexpr float HIGHEST = 0.24f;
		for (int y = 0; y < SIDE; ++y)
			for (int x = 0; x < SIDE; ++x)
			{
				const float h = height(x, y);
				const auto tint = h > 0.0f ? juce::Colour(Skins::current().light) : juce::Colours::black;
				pixels.setPixelColour(x, y, tint.withAlpha(juce::jmin(HIGHEST, std::abs(h) * strength)));
			}
		return image;
	}
}

const Textures &Textures::getInstance()
{
	static std::map<int, std::unique_ptr<Textures>> worn; // one for each skin
	auto &instance = worn[Skins::id()];
	if (instance == nullptr)
		instance.reset(new Textures());
	return *instance;
}

Textures::Textures()
{
	juce::Random random(SEED);
	const auto at = [](const Field &f, int x, int y) { return f[static_cast<size_t>(y * SIDE + x)]; };
	{
		const auto fine = grain(random, 1, 1), weft = grain(random, 26, 1), warp = grain(random, 1, 26), folds = grain(random, 64, 64);
		clothImage = veil(0.022f, [&](int x, int y) { return 0.6f * at(fine, x, y) + 0.6f * at(weft, x, y) + 0.5f * at(warp, x, y) + 0.3f * at(folds, x, y); });
	}
	{
		const auto rings = grain(random, 150, 18), knots = grain(random, 90, 8), fibre = grain(random, 50, 1);
		woodImage = veil(0.042f, [&](int x, int y)
			{ return 0.8f * std::sin(3.2f * (1.6f * at(rings, x, y) + 0.5f * at(knots, x, y))) + 0.6f * at(fibre, x, y); });
	}
	{
		const auto fibre = grain(random, 1, 120), stripe = grain(random, 12, 60);
		bambooImage = veil(0.036f, [&](int x, int y)
		{
			const float node = static_cast<float>(y % (SIDE / 2) - SIDE / 4);
			return 0.8f * at(fibre, x, y) + 0.5f * at(stripe, x, y) - 3.0f * std::exp(-node * node / 5.0f) + 1.5f * std::exp(-(node + 6.0f) * (node + 6.0f) / 25.0f);
		});
	}
}

void Textures::lay(juce::Graphics &g, const juce::Image &texture, float strength)
{
	g.setTiledImageFill(texture, 0, 0, strength * Skins::current().matter);
	g.fillAll();
}

void Textures::fillPanel(juce::Graphics &g, juce::Rectangle<float> bounds, juce::Colour colour, const juce::Image &texture, float corner)
{
	g.setColour(colour);
	g.fillRoundedRectangle(bounds, corner);
	g.setTiledImageFill(texture, juce::roundToInt(bounds.getX()), juce::roundToInt(bounds.getY()), Skins::current().matter);
	g.fillRoundedRectangle(bounds, corner);
}

void ui::drawModuleFrame(juce::Graphics &g, juce::Rectangle<float> bounds, int module)
{
	Textures::fillPanel(g, bounds, juce::Colour(modulePalette(module).charcoal), Textures::getInstance().cloth(), PANEL_CORNER);
}

void ui::drawPanelFrame(juce::Graphics &g, juce::Rectangle<float> bounds)
{
	Textures::fillPanel(g, bounds, juce::Colour(palette().charcoal), Textures::getInstance().cloth(), PANEL_CORNER);
}
