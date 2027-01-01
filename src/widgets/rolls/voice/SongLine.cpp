// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SongLine.h"
#include <algorithm>
#include "models/window/ui.hpp"
#include "style/TextWidth.h"

namespace
{
	constexpr float NUMBER = 22.0f, SPACE = 6.0f, ROW = 22.0f, EDGE = 4.0f, NOTE = 14.0f, MARK = 2.0f; // px
	constexpr int TOOL = 22; // px
	constexpr float PALE = 0.5f;
	juce::Font words() { return juce::FontOptions(ui::Typography{}.regular); }
	juce::Font small() { return juce::FontOptions(ui::Typography{}.sm); }
}

SongLine::SongLine(int number, juce::Colour colour) : line(number), ink(colour), kept(ui::IconId::lockOpen, "The dice leave this line alone", IconButton::Behaviour::toggle, ui::IconId::lockClosed), dice(ui::IconId::stepsDice, "Another line, that still rhymes")
{
	kept.setName("Keep line " + juce::String(number + 1));
	dice.setName("Dice line " + juce::String(number + 1));
	kept.setClickingTogglesState(false);
	kept.onClick = [this] { if (onKeep) onKeep(); };
	dice.onClick = [this] { if (onDice) onDice(); };
	for (auto *button : {&kept, &dice})
	{
		button->setFaint(true);
		button->setMouseClickGrabsKeyboardFocus(false);
		addAndMakeVisible(button);
	}
	setName("Line " + juce::String(number + 1));
	setTooltip("Click a syllable: the keys go on from there. Double-click: write.");
}

void SongLine::show(std::vector<Piece> pieces)
{
	if (pieces == said)
		return;
	said = std::move(pieces);
	repaint();
}

void SongLine::keep(bool isKept, bool locked)
{
	kept.setToggleState(isKept, juce::dontSendNotification);
	kept.setEnabled(!locked);
	dice.setEnabled(!locked && !isKept);
	dice.setTooltip(isKept ? "This line is locked: open its padlock to roll its words" : "Another line, that still rhymes");
}

void SongLine::resized()
{
	auto tools = getLocalBounds().removeFromTop(static_cast<int>(EDGE + ROW + EDGE)).removeFromRight(2 * TOOL);
	kept.setBounds(tools.removeFromLeft(TOOL).withSizeKeepingCentre(TOOL, TOOL));
	dice.setBounds(tools.withSizeKeepingCentre(TOOL, TOOL));
}

void SongLine::light(int now, int next)
{
	now = holds(now) ? now : -1;
	next = holds(next) ? next : -1;
	if ((std::exchange(sung, now) != now) | (std::exchange(coming, next) != next))
		repaint();
}

bool SongLine::holds(int place) const
{
	return place >= 0 && std::any_of(said.begin(), said.end(), [place](const Piece &p) { return p.place == place; });
}

int SongLine::waiting() const
{
	return static_cast<int>(std::count_if(said.begin(), said.end(), [](const Piece &p) { return p.waits; }));
}

std::vector<SongLine::Laid> SongLine::laid(int width) const
{
	std::vector<Laid> all;
	const float right = static_cast<float>(width - 2 * TOOL) - EDGE;
	float x = NUMBER, y = EDGE;
	for (std::size_t from = 0; from < said.size();)
	{
		auto to = from;
		while (to + 1 < said.size() && said[to].joins)
			++to;
		const auto textOf = [&](std::size_t i) { return (said[i].holds ? juce::String("_") : juce::String(juce::CharPointer_UTF8(said[i].text.c_str()))) + (said[i].joins ? "-" : ""); };
		float wide = 0.0f;
		for (auto i = from; i <= to; ++i)
			wide += static_cast<float>(ui::textWidth(words(), textOf(i)));
		if (x > NUMBER && x + wide > right) // a word is not cut, unless it is longer than the line
		{
			x = NUMBER;
			y += ROW;
		}
		for (auto i = from; i <= to; ++i)
		{
			const auto text = textOf(i);
			const auto own = static_cast<float>(ui::textWidth(words(), text));
			if (x > NUMBER && x + own > right)
			{
				x = NUMBER;
				y += ROW;
			}
			all.push_back({&said[i], text, {x, y, own, ROW}});
			x += own;
		}
		x += SPACE;
		from = to + 1;
	}
	return all;
}

int SongLine::heightFor(int width) const
{
	const auto all = laid(width);
	const float bottom = all.empty() ? EDGE + ROW : all.back().area.getBottom();
	return juce::roundToInt(bottom + (waiting() > 0 ? NOTE : 0.0f) + EDGE);
}

int SongLine::placeAt(juce::Point<float> at) const
{
	for (const auto &one : laid(getWidth()))
		if (one.area.expanded(2.0f, 0.0f).contains(at))
			return one.piece->place;
	return -1;
}

void SongLine::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setFont(small());
	g.setColour(juce::Colour(p.mediumGrey));
	g.drawText(juce::String(line + 1), juce::Rectangle<float>(0.0f, EDGE, NUMBER - 4.0f, ROW), juce::Justification::centredLeft);
	const auto all = laid(getWidth());
	if (all.empty())
		g.drawText(juce::String::fromUTF8("\xe2\x80\xa6"), juce::Rectangle<float>(NUMBER, EDGE, 40.0f, ROW), juce::Justification::centredLeft);
	g.setFont(words());
	for (const auto &one : all)
	{
		const bool now = one.piece->place >= 0 && one.piece->place == sung;
		if (now)
		{
			g.setColour(ink);
			g.fillRoundedRectangle(one.area.expanded(2.0f, -1.0f), 4.0f);
		}
		g.setColour(now ? juce::Colour(p.obsidian) : juce::Colour(p.warmWhite).withMultipliedAlpha(one.piece->waits || one.piece->holds ? PALE : 1.0f));
		g.drawText(one.text, one.area.expanded(1.0f, 0.0f), juce::Justification::centred, false);
		if (one.piece->place >= 0 && one.piece->place == coming)
		{
			g.setColour(juce::Colour(p.goldLight));
			g.fillRect(one.area.withTop(one.area.getBottom() - MARK).translated(0.0f, -2.0f));
		}
	}
	if (const int left = waiting(); left > 0)
	{
		g.setFont(small());
		g.setColour(juce::Colour(p.mediumGrey));
		g.drawText(juce::String(left) + " without a note", juce::Rectangle<float>(NUMBER, all.back().area.getBottom(), static_cast<float>(getWidth()) - NUMBER, NOTE), juce::Justification::centredLeft);
	}
}

void SongLine::mouseMove(const juce::MouseEvent &e) { setMouseCursor(placeAt(e.position) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }

void SongLine::mouseUp(const juce::MouseEvent &e)
{
	if (const int place = placeAt(e.position); place >= 0 && !e.mouseWasDraggedSinceMouseDown() && !e.mods.isPopupMenu() && onChoose)
		onChoose(place);
}

void SongLine::mouseDoubleClick(const juce::MouseEvent &)
{
	if (onWrite)
		onWrite();
}
