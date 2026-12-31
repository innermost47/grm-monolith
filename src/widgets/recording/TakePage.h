// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/recording/TakeCanvas.h"
#include "widgets/recording/TakeFinish.h"
#include "widgets/recording/TakeOverview.h"
#include "widgets/recording/TakeTools.h"
#include "widgets/shell/UiContext.h"

// The editor of a take, in the place of the view. The recording is never written again: what is made of it stands beside it, and each
// gesture can be undone. Escape closes it.
class TakePage final : public juce::Component, private FrameClock::Listener
{
public:
	TakePage(UiContext &context, instrument::TakeSession &session);
	~TakePage() override;

	void paint(juce::Graphics &g) override;
	void resized() override;
	bool keyPressed(const juce::KeyPress &key) override;
	std::function<void()> onClose;

private:
	void frame(double elapsedSeconds) override;
	void refresh();
	void rename(const juce::String &name);
	void remove();
	void step(int way, bool choosing); // the arrows
	static std::optional<instrument::TakeAct> actOf(const juce::KeyPress &key);
	juce::Rectangle<int> waveCard() const;

	UiContext &ui;
	instrument::TakeSession &take;
	const LetterOwners::Owner letters;
	juce::Label name, length;
	juce::TextButton folder{"Show in folder"};
	IconButton bin{ui::IconId::trash, "Delete this take"}, cross{ui::IconId::cross, "Close the editor (Escape)"};
	TakeOverview overview;
	TakeCanvas canvas;
	TakeTools tools;
	TakeFinish finish;
	int shown = -1;
	bool ready = false; // the keys came to it
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TakePage)
};
