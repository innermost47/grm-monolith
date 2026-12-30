// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/modules/PlayerLinks.h"
#include "widgets/shell/IconButton.h"
#include "widgets/knobs/ParamWatch.h"
#include "widgets/shell/UiContext.h"

// Who plays this module: lit when one musician plays it together with others, that its menu ties and unties.
class PlayerButton final : public juce::Component, private FrameClock::Listener
{
public:
	PlayerButton(UiContext &context, int module);
	~PlayerButton() override;
	juce::PopupMenu menu(); // each line does what it says
	IconButton &getButton() { return button; }
	void resized() override { button.setBounds(getLocalBounds()); }

	static juce::String companions(UiContext &ui, int module); // "Gamma, Delta", empty for none

private:
	void frame(double) override;
	void change(const std::function<void(instrument::Players &)> &tie);
	UiContext &ui;
	const int module;
	const instrument::PlayerLinks links;
	ParamWatch watch;
	IconButton button;
};
