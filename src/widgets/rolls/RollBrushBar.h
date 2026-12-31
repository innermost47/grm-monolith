// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/dice/KeyChoice.h"
#include "widgets/rolls/phrase/PaintPencil.h"
#include "widgets/rolls/phrase/PhraseSheet.h"
#include "models/window/ui.hpp"

// Shared by the full editor and each embedded keyboard.
class RollBrushBar final : public juce::Component
{
public:
	RollBrushBar(UiContext &uiContext, PhraseSheet &shared) : sheet(shared), key(uiContext, "paint_"), letters(uiContext.letters, "Paint", [this] { return takesLetters(); })
	{
		for (auto *button : tools)
			addAndMakeVisible(button);
		for (auto *voice : voices)
		{
			addAndMakeVisible(voice);
			voice->setTooltip("Add a linked voice in the current scale. Combine intervals or hold a number while drawing.");
			voice->onClick = [this, voice]
			{
				const bool on = !voice->getToggleState();
				voice->setToggleState(on, juce::dontSendNotification);
				const auto bit = 1u << (voice->code - '0');
				if (link && link(bit))
					voice->setToggleState(false, juce::dontSendNotification);
			};
		}
		for (auto *button : {&smaller, &larger, &score, &flow, &keep})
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
		pencil.onClick = [this] { selectTool(0); };
		joined.onClick = [this] { selectTool(0); choose(false); };
		separate.onClick = [this] { selectTool(0); choose(true); };
		for (auto *tool : nuances)
			tool->onClick = [this, tool] { selectTool(selected == tool->code ? 0 : tool->code); };
		force.setTooltip("Start on a note. Higher adds force, lower softens the touch.");
		hardness.setTooltip("Start on a note. Higher hardens the contact, lower softens it.");
		rise.setTooltip("Drag across the notes to grow in the direction of the hand.");
		fall.setTooltip("Drag across the notes to fade in the direction of the hand.");
		accent.setTooltip("Lean into the attacks under the tip.");
		ghost.setTooltip("Brush the attacks lightly.");
		animate.setTooltip("Draw a flexible line or sweep between two pins on a stroke. Drag one pin to move it, click the stroke to free or hold it whole. The strokes of its instrument make it wave, and those of the others when it follows them (Feel).");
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

	static constexpr int HEIGHT = 24, PAINT_HEIGHT = 39;
	int tool() const
	{
		if (!sheet.drawn().paint || sheet.isLocked(instrument::NOTE_LANE))
			return 0;
		const auto mods = juce::ModifierKeys::getCurrentModifiers();
		if (!mods.isCommandDown() && !mods.isAltDown() && !mods.isCtrlDown())
			for (auto *button : tools)
				if (button != &fall && button->isEnabled() && juce::KeyPress::isKeyCurrentlyDown(button->code))
					return button == &rise && mods.isShiftDown() ? fall.code : button->code;
		return selected;
	}
	bool shortcut(int code) const
	{
		for (auto *button : voices)
			if (button->isVisible() && button->isEnabled() && code == button->code)
				return true;
		for (auto *button : tools)
			if (button->isVisible() && button->isEnabled() && code == button->code)
				return true;
		return false;
	}
	// An editor that is open keeps the letters; a lane of the sequencer has them while the hand is over it.
	bool inLane = false;
	bool takesLetters() const { return isShowing() && sheet.drawn().paint && (!inLane || (getParentComponent() != nullptr && getParentComponent()->isMouseOverOrDragging(true))); }
	void showTool()
	{
		if (!isShowing() || !sheet.drawn().paint)
			return;
		const bool ours = takesLetters(); // elsewhere they may be playing notes
		const auto current = ours ? tool() : selected;
		for (auto *button : tools)
			button->lend(current == button->code);
		const auto chord = intervals(ours);
		for (auto *button : voices)
			button->lend((chord & (1u << (button->code - '0'))) != 0);
	}
	unsigned intervals(bool lent = true) const // `lent`: those of the digits held down too
	{
		unsigned chord = 0;
		const auto mods = juce::ModifierKeys::getCurrentModifiers();
		const bool borrow = lent && !mods.isAltDown() && !mods.isCommandDown() && !mods.isCtrlDown();
		for (auto *voice : voices)
			if (voice->isVisible() && voice->isEnabled() && (voice->getToggleState() || (borrow && juce::KeyPress::isKeyCurrentlyDown(voice->code))))
				chord |= 1u << (voice->code - '0');
		return chord;
	}
	std::function<bool(unsigned)> link;
	static bool shades(int code) { return code && code != 'D' && code != 'S' && code != 'L'; }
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
	bool drawing() const
	{
		const int code = tool();
		return pencil.isVisible() && (code ? !shades(code) : pencil.getToggleState());
	}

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
		for (auto *button : voices)
		{
			button->setVisible(p.paint);
			button->setEnabled(!sheet.isLocked(instrument::NOTE_LANE));
		}
		pencil.setVisible(p.drawnRoll());
		for (auto *button : nuances)
		{
			button->setVisible(p.paint);
			button->setEnabled(!sheet.isLocked(instrument::NOTE_LANE));
		}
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
		const bool painting = score.isVisible();
		const int controls = painting ? 46 : 0;
		const int toolWidth = juce::jlimit(32, 72, (getWidth() - 80 - 3 * controls - 200) / static_cast<int>(tools.size() + voices.size()));
		const auto place = [&](juce::Component &control, int width)
		{
			if (control.isVisible())
			{
				auto box = area.removeFromLeft(width).reduced(1, 0);
				if (!dynamic_cast<PaintPencil *>(&control))
					box = box.withSizeKeepingCentre(box.getWidth(), juce::jmin(HEIGHT, box.getHeight()));
				control.setBounds(box);
			}
		};
		place(smaller, 40);
		place(larger, 40);
		place(mode, !painting || getWidth() >= 1490 ? 106 : 0);
		place(score, controls);
		place(flow, controls);
		place(keep, controls);
		for (auto *button : tools)
			place(*button, toolWidth);
		for (auto *button : voices)
			place(*button, toolWidth);
		place(key, 226);
	}

private:
	static constexpr double FACTOR = 1.35;
	PhraseSheet &sheet;
	KeyChoice key;
	const LetterOwners::Owner letters; // each brush has its own
	void selectTool(int code)
	{
		selected = code;
		if (code)
			pencil.setToggleState(false, juce::dontSendNotification);
		for (auto *button : nuances)
			button->setToggleState(button->code == code, juce::dontSendNotification);
	}
	int selected = 0;
	juce::TextButton smaller{"Y -"}, larger{"Y +"};
	PaintPencil pencil{"Draw", 'D', "M2 14 L4 9 L12 1 L15 4 L7 12 Z M4 9 L7 12"};
	PaintPencil joined{"Legato", 'L', "M1 12 Q8 -4 15 12 M1 14 L15 14"};
	PaintPencil separate{"Staccato", 'S', "M1 9 L4 9 M7 9 L10 9 M13 9 L16 9 M2 4 L3 4 M8 4 L9 4 M14 4 L15 4"};
	PaintPencil force{"Force", 'F', "M1 13 L3 13 L3 11 L1 11 Z M7 13 L9 13 L9 6 L7 6 Z M13 13 L15 13 L15 1 L13 1 Z"};
	PaintPencil hardness{"Hardness", 'H', "M1 11 L7 2 L13 11 M1 14 L15 14"};
	PaintPencil rise{"Cresc.", 'C', "M15 2 L1 8 L15 14"};
	PaintPencil fall{"Fade", 'c', "M1 2 L15 8 L1 14"};
	PaintPencil accent{"Accent", 'V', "M1 2 L15 6 L1 10 M5 14 L10 14"};
	PaintPencil ghost{"Ghost", 'G', "M4 1 Q-2 8 4 15 M12 1 Q18 8 12 15 M6 8 L10 8"};
	PaintPencil animate{"Animate", 'A', "M1 12 C4 12 3 3 6.5 3 C10 3 8.5 13 12 13 C15 13 13.5 6 16 5"};
	const std::array<PaintPencil *, 7> nuances{&force, &hardness, &rise, &fall, &accent, &ghost, &animate};
	PaintPencil third{"Third", '3', "M1 14 Q7 9 15 13 M1 9 Q7 4 15 8"};
	PaintPencil fifth{"Fifth", '5', "M1 14 Q7 9 15 13 M1 6 Q7 1 15 5"};
	PaintPencil sixth{"Sixth", '6', "M1 14 Q7 9 15 13 M1 5 Q7 0 15 4"};
	PaintPencil octave{"Octave", '8', "M1 15 L15 15 M1 1 L15 1 M8 4 L8 12 M5 7 L8 4 L11 7"};
	const std::array<PaintPencil *, 4> voices{&third, &fifth, &sixth, &octave};
	const std::array<PaintPencil *, 10> tools{&pencil, &joined, &separate, &force, &hardness, &rise, &fall, &accent, &ghost, &animate};
	juce::Label mode;
	juce::TextButton score{"Score"}, flow{"Flow"}, keep{"Keep"};
};
