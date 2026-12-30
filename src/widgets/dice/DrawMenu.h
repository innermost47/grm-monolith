// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/shell/UiContext.h"

// How the dice of a track draw: the rhythm, the notes or both, alone or beside what another track plays. Lit when it is not the usual way.
class DrawMenu final : public juce::Component, private FrameClock::Listener
{
public:
	DrawMenu(UiContext &context, int track);
	~DrawMenu() override;

	juce::PopupMenu choices() const;
	void take(int item);
	void edit(const std::function<void(instrument::DrawRules &)> &change);
	juce::String said() const; // "Random rhythm, answering Gamma"
	void resized() override { button.setBounds(getLocalBounds()); }

	enum Item { What = 1, Beside = 10, Alone = 20, Other = 21, Follow = 40 }; // then each DrawWhat, DrawBeside, track

private:
	void frame(double elapsedSeconds) override;
	void open();

	UiContext &ui;
	const int track;
	instrument::DrawRules &rules() const;
	IconButton button;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrawMenu)
};
