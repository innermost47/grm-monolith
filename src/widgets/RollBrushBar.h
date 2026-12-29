// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "KeyChoice.h"
#include "PhraseSheet.h"
#include "../models/ui.hpp"

// Shared by the full editor and each embedded keyboard.
class RollBrushBar final : public juce::Component
{
public:
	RollBrushBar(UiContext &uiContext, PhraseSheet &shared) : sheet(shared), key(uiContext, "paint_")
	{
		for (auto *button : {&smaller, &larger, &joined, &separate, &pencil, &score, &flow, &keep})
		{
			button->setMouseClickGrabsKeyboardFocus(false);
			button->setName(button->getButtonText());
			addAndMakeVisible(button);
		}
		smaller.setName("Zoom pitch out");
		larger.setName("Zoom pitch in");
		smaller.setTooltip("Shorter key rows. Ctrl and wheel over the keyboard.");
		larger.setTooltip("Taller key rows. Ctrl and wheel over the keyboard.");
		smaller.onClick = [this] { zoom(1.0 / FACTOR); };
		larger.onClick = [this] { zoom(FACTOR); };
		pencil.setClickingTogglesState(true);
		pencil.setTooltip("Draw across existing notes. Off, drag the stroke itself to move it.");
		joined.onClick = [this] { choose(false); };
		separate.onClick = [this] { choose(true); };
		score.onClick = [this] { reading(false); };
		flow.onClick = [this] { reading(true); };
		keep.onClick = [this] { catchPhrase(); };
		score.setTooltip("Read horizontal time. A return draws a second voice. Select a stroke to read its original path again.");
		flow.setTooltip("Follow the hand through turns and pauses. Select a stroke to read its original path again.");
		keep.setTooltip("Copy the latest gold phrase into Paint. Undo leaves the live performance intact.");
		keep.setEnabled(false);
		joined.setTooltip("One connected stroke on the scale. Select a time range to change just that part.");
		separate.setTooltip("One short attack per grid cell. Select a time range to change just that part.");
		mode.setJustificationType(juce::Justification::centredLeft);
		mode.setTooltip("Grey regions wait for the earlier stroke to finish on this voice or string.");
		addAndMakeVisible(mode);
		addChildComponent(key);
	}

	static constexpr int HEIGHT = 24;
	std::function<void(double)> zoom;
	std::function<void(bool)> choose;
	std::function<void(bool)> reading;
	std::function<void()> catchPhrase;
	bool flowing() const { return flow.getToggleState(); }
	void canKeep(bool yes) { keep.setEnabled(yes && !sheet.isLocked(instrument::NOTE_LANE)); }
	void displayReading(bool chronological)
	{
		flow.setToggleState(chronological, juce::dontSendNotification);
		score.setToggleState(!chronological, juce::dontSendNotification);
	}
	bool drawing() const { return pencil.isVisible() && pencil.getToggleState(); }

	void refresh()
	{
		const auto &p = sheet.drawn();
		const auto &palette = ui::palette();
		for (auto *button : {&score, &flow, &keep})
		{
			button->setVisible(p.paint);
			button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(palette.goldLight));
			button->setColour(juce::TextButton::textColourOnId, juce::Colour(palette.obsidian));
		}
		displayReading(flowing());
		for (auto *button : {&score, &flow})
			button->setEnabled(!sheet.isLocked(instrument::NOTE_LANE));
		joined.setColour(juce::TextButton::buttonOnColourId, juce::Colour(palette.cyan));
		separate.setColour(juce::TextButton::buttonOnColourId, juce::Colour(palette.amber));
		for (auto *button : {&joined, &separate})
		{
			button->setColour(juce::TextButton::textColourOnId, juce::Colour(palette.obsidian));
			button->setEnabled(!sheet.isLocked(instrument::NOTE_LANE));
			button->setToggleState((button == &separate) == p.detached, juce::dontSendNotification);
			button->setVisible(p.paint);
		}
		key.setVisible(p.paint);
		pencil.setVisible(p.drawnRoll());
		using V = instrument::Voicing;
		const auto v = sheet.getVoice().mode;
		mode.setText(v == V::Mono ? "Mono" : v == V::MonoLegato ? "Mono legato" : v == V::PerWire ? "Per string" :
			v == V::WireLegato ? "String legato" : "Poly", juce::dontSendNotification);
		mode.setVisible(p.drawnRoll());
		resized();
	}

	void resized() override
	{
		auto area = getLocalBounds().reduced(1);
		const auto place = [&](juce::Component &control, int width)
		{
			if (control.isVisible())
				control.setBounds(area.removeFromLeft(width).reduced(2, 0));
		};
		place(smaller, 40);
		place(larger, 40);
		place(mode, !score.isVisible() || getWidth() >= 800 ? 106 : 0);
		place(pencil, 58);
		place(score, 54);
		place(flow, 50);
		place(keep, 54);
		place(joined, 74);
		place(separate, 84);
		place(key, 226);
	}

private:
	static constexpr double FACTOR = 1.35;
	PhraseSheet &sheet;
	KeyChoice key;
	juce::TextButton smaller{"Y -"}, larger{"Y +"}, pencil{"Draw"}, joined{"Legato"}, separate{"Staccato"};
	juce::Label mode;
	juce::TextButton score{"Score"}, flow{"Flow"}, keep{"Keep"};
};
