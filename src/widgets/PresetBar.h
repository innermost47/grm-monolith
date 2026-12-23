// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "MenuPill.h"
#include "SoundBrowser.h"
#include "TemplateShelf.h"

// The template that is loaded, whoever loaded it (a hand, a pattern, the host), with a star once it was touched. It opens
// the browser of the templates.
class PresetBar final : public juce::Component
{
public:
	PresetBar(instrument::PresetManager &manager, instrument::EditHistory &history, bool standalone, SoundBrowser::Present present);
	void resized() override { pill.setBounds(getLocalBounds().reduced(GAP, 4)); }

private:
	void refresh();

	instrument::PresetManager &presets;
	const std::shared_ptr<TemplateShelf> shelf;
	const SoundBrowser::Present present;
	const bool showEdits; // a DAW keeps the sound itself
	MenuPill pill{"Template"};
	std::unique_ptr<Popover> browser;
	juce::VBlankAttachment vblank{this, [this](double) { refresh(); }};
	static constexpr int GAP = 6;
};
