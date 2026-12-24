// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "MenuPill.h"
#include "SoundBrowser.h"
#include "TemplateShelf.h"
#include "UiContext.h"

// The template that the sound started from, whoever loaded it (a hand, a scene, the host). What is changed since belongs to the
// project, never to the template. It opens the browser of the templates.
class PresetBar final : public juce::Component, private FrameClock::Listener
{
public:
	explicit PresetBar(UiContext &context);
	~PresetBar() override;
	void resized() override { pill.setBounds(getLocalBounds().reduced(GAP, 4)); }

private:
	void frame(double elapsedSeconds) override;

	UiContext &ui;
	instrument::PresetManager &presets;
	const std::shared_ptr<TemplateShelf> shelf;
	MenuPill pill{"Template"};
	std::unique_ptr<Popover> browser;
	static constexpr int GAP = 6;
};
