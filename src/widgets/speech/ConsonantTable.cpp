// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/speech/ConsonantTable.h"
#include "core/player/speech/MouthTable.h"
#include "core/player/speech/SpokenSounds.h"
#include "models/window/ui.hpp"

using instrument::MouthTable;
using instrument::SpokenSounds;

namespace
{
	constexpr float NAMES = 62.0f, HEAD = 30.0f, GAP = 2.0f, CORNER = 5.0f, SMALL = 10.0f, SIGN = 15.0f;
	constexpr const char *PLACES[MouthTable::COLUMNS] = {"lips", "lip and\nteeth", "teeth", "ridge", "behind\nthe ridge", "tongue\ncurled", "front of\npalate", "palate", "soft\npalate", "uvula", "throat", "cords"};
	constexpr const char *WAYS[MouthTable::ROWS] = {"shut", "by the nose", "narrow", "near", "at the sides", "rolled", "drawn in"};
	constexpr const char *TOLD[MouthTable::ROWS] = {"shut, then lets go", "shut, the air takes the nose", "narrow, the air hisses", "near, without a hiss", "the air goes around the tongue", "the air makes it beat", "shut, and the throat goes down"};

	juce::String signOf(int sound) { return juce::String::fromUTF8(SpokenSounds::at(sound).symbol); }
}

ConsonantTable::ConsonantTable(juce::Colour colour) : ink(colour)
{
	setName("Consonants");
	setRepaintsOnMouseActivity(false);
}

juce::Rectangle<float> ConsonantTable::cell(int row, int column) const
{
	const float side = narrow ? 0.0f : NAMES, head = narrow ? 0.0f : HEAD;
	const float wide = (static_cast<float>(getWidth()) - side) / MouthTable::COLUMNS, high = (static_cast<float>(getHeight()) - head) / MouthTable::ROWS;
	return juce::Rectangle<float>(side + wide * static_cast<float>(column), head + high * static_cast<float>(row), wide, high).reduced(0.5f * GAP);
}

// Without the cords at the left, with them at the right.
std::vector<ConsonantTable::Sign> ConsonantTable::signs() const
{
	std::vector<Sign> all;
	for (int row = 0; row < MouthTable::ROWS; ++row)
		for (int column = 0; column < MouthTable::COLUMNS; ++column)
		{
			const auto [silent, sung] = MouthTable::all().at(row, column);
			auto area = cell(row, column);
			if (silent != MouthTable::NONE && sung != MouthTable::NONE && narrow)
				all.push_back({beating ? sung : silent, area});
			else if (silent != MouthTable::NONE && sung != MouthTable::NONE)
			{
				all.push_back({silent, area.removeFromLeft(0.5f * area.getWidth())});
				all.push_back({sung, area});
			}
			else if (const int one = juce::jmax(silent, sung); one != MouthTable::NONE)
				all.push_back({one, area});
		}
	return all;
}

juce::Rectangle<float> ConsonantTable::boundsOf(int consonant) const
{
	for (const auto &[sound, area] : signs())
		if (sound == consonant)
			return area;
	return {};
}

int ConsonantTable::at(juce::Point<float> position) const
{
	for (const auto &[sound, area] : signs())
		if (area.contains(position))
			return sound;
	return MouthTable::NONE;
}

void ConsonantTable::setNarrow(bool cords)
{
	if (std::exchange(narrow, true) && beating == cords)
		return;
	beating = cords;
	repaint();
}

void ConsonantTable::light(int consonant)
{
	if (std::exchange(lit, consonant) != consonant)
		repaint();
}

void ConsonantTable::point(int consonant)
{
	if (std::exchange(pointed, consonant) == consonant)
		return;
	if (consonant != MouthTable::NONE)
	{
		const auto stroke = MouthTable::all().find(consonant);
		setTooltip(juce::String(PLACES[stroke.column]).replaceCharacter('\n', ' ') + ": " + TOLD[stroke.row] + (stroke.sung ? ", the cords beat" : ", the cords are apart"));
	}
	setMouseCursor(consonant == MouthTable::NONE || !onPress ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor);
	repaint();
}

void ConsonantTable::mouseMove(const juce::MouseEvent &e) { point(at(e.position)); }

void ConsonantTable::mouseDown(const juce::MouseEvent &e)
{
	const int consonant = at(e.position);
	if (consonant == MouthTable::NONE || !onPress)
		return;
	pressed = true;
	onPress(consonant);
}

void ConsonantTable::mouseUp(const juce::MouseEvent &)
{
	if (std::exchange(pressed, false) && onPress)
		onPress(MouthTable::NONE);
}

void ConsonantTable::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto stroke = MouthTable::all().find(lit);
	g.setFont(juce::FontOptions(SMALL));
	for (int column = 0; column < (narrow ? 0 : MouthTable::COLUMNS); ++column)
	{
		g.setColour(juce::Colour(column == stroke.column ? p.warmWhite : p.mediumGrey));
		g.drawFittedText(PLACES[column], cell(0, column).withY(0.0f).withHeight(HEAD - 4.0f).toNearestInt(), juce::Justification::centredBottom, 2, 0.8f);
	}
	for (int row = 0; row < MouthTable::ROWS; ++row)
	{
		g.setFont(juce::FontOptions(SMALL + 1.0f));
		g.setColour(juce::Colour(stroke.column != MouthTable::NONE && row == stroke.row ? p.warmWhite : p.mediumGrey));
		if (!narrow)
			g.drawFittedText(WAYS[row], cell(row, 0).withX(0.0f).withWidth(NAMES - 6.0f).toNearestInt(), juce::Justification::centredRight, 2, 0.8f);
		for (int column = 0; column < MouthTable::COLUMNS; ++column) // no mouth can, or it has no sign: an empty place
		{
			const auto [silent, sung] = MouthTable::all().at(row, column);
			g.setColour(juce::Colour(p.charcoalLight).withAlpha(silent == MouthTable::NONE && sung == MouthTable::NONE ? 0.25f : 1.0f));
			g.fillRoundedRectangle(cell(row, column), CORNER);
		}
	}
	g.setFont(juce::FontOptions(SIGN, juce::Font::bold));
	for (const auto &[sound, area] : signs())
	{
		const bool on = sound == lit, sung = SpokenSounds::at(sound).voiced;
		if (on || sound == pointed)
		{
			g.setColour(on ? ink : juce::Colour(p.warmWhite).withAlpha(0.16f));
			g.fillRoundedRectangle(area, CORNER);
		}
		g.setColour(juce::Colour(on ? p.obsidian : sung ? p.warmWhite : p.mediumGrey));
		g.drawText(signOf(sound), area, juce::Justification::centred, false);
	}
}
