// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "DrumKeyboard.h"
#include <cmath>
#include "../core/Drums.h"
#include "../core/Tuning.h"

namespace
{
	constexpr int WHITE[] = {0, 2, 4, 5, 7, 9, 11};
	// Each black key and the white key it follows.
	constexpr int BLACK[][2] = {{1, 0}, {3, 1}, {6, 3}, {8, 4}, {10, 5}};
	constexpr int WHITE_COUNT = 7;
	constexpr float BLACK_WIDTH = 0.92f, BLACK_HEIGHT = 0.46f;
	constexpr int NAME_LINES = 3;
	constexpr double GLOW_SECONDS = 0.22; // time constant of a struck key's light
	constexpr float GLOW_OUT = 0.01f, NAME_TURNS_DARK = 0.55f;
}

DrumKeyboard::DrumKeyboard(std::function<unsigned()> strokes)
	: takeStrokes(std::move(strokes)), vblankAttachment(this, [this](double seconds) { refresh(seconds); })
{
	takeStrokes(); // those played before this view opened
}

void DrumKeyboard::refresh(double seconds)
{
	const auto fade = static_cast<float>(std::exp(-juce::jmax(0.0, seconds - lastRefresh) / GLOW_SECONDS));
	lastRefresh = seconds;
	const unsigned struck = takeStrokes();
	bool changed = false;
	for (int key = 0; key < KEYS; ++key)
	{
		auto &light = glow[static_cast<std::size_t>(key)];
		changed |= light > 0.0f;
		light = light * fade < GLOW_OUT ? 0.0f : light * fade;
		if ((struck & (1u << key)) != 0)
		{
			light = 1.0f;
			changed = true;
		}
	}
	if (changed)
		repaint();
}

void DrumKeyboard::setDrum(int id, bool strokes)
{
	drum = id;
	plays = strokes;
	repaint();
}

void DrumKeyboard::paintKey(juce::Graphics &g, juce::Rectangle<float> area, int semitone, bool black) const
{
	const auto &stroke = instrument::Drums::strokeAt(drum, semitone);
	const bool used = plays && stroke.plays();
	const auto key = area.reduced(1.0f);
	const float light = used ? glowOf(semitone) : 0.0f;
	g.setColour(juce::Colour(black ? palette.obsidian : palette.charcoalLight).interpolatedWith(juce::Colour(palette.terracottaPale), light));
	g.fillRoundedRectangle(key, borders.modalCorner * 0.5f);
	g.setColour(juce::Colour(used ? palette.terracotta : palette.darkGrey));
	g.drawRoundedRectangle(key, borders.modalCorner * 0.5f, borders.base);
	auto text = key.reduced(static_cast<float>(space.xs));
	g.setFont(juce::FontOptions(type.small));
	const auto note = text.removeFromBottom(type.small * 1.4f);
	const bool dark = light > NAME_TURNS_DARK;
	g.setColour(juce::Colour(dark ? palette.obsidian : palette.mediumGrey));
	g.drawText(juce::String(instrument::Tuning::noteName(semitone)).retainCharacters("ABCDEFG#"), note, juce::Justification::centred, false);
	if (!used)
		return;
	g.setColour(juce::Colour(dark ? palette.obsidian : palette.warmWhite));
	auto name = black ? text : text.withTrimmedTop(key.getHeight() * BLACK_HEIGHT);
	g.drawFittedText(stroke.name, name.toNearestInt(), juce::Justification::centred, NAME_LINES, 0.8f);
}

void DrumKeyboard::paint(juce::Graphics &g)
{
	const auto area = getLocalBounds().toFloat();
	const float width = area.getWidth() / WHITE_COUNT;
	for (int i = 0; i < WHITE_COUNT; ++i)
		paintKey(g, {area.getX() + i * width, area.getY(), width, area.getHeight()}, WHITE[i], false);
	for (const auto &key : BLACK)
	{
		const float centre = area.getX() + (key[1] + 1) * width;
		paintKey(g, {centre - 0.5f * BLACK_WIDTH * width, area.getY(), BLACK_WIDTH * width, area.getHeight() * BLACK_HEIGHT}, key[0], true);
	}
}
