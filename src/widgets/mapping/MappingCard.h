// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/mapping/MappingLine.h"

// A control and all that it moves.
class MappingCard final : public juce::Component
{
public:
	MappingCard(UiContext &context, int control, const std::vector<instrument::MappingLink> &links);

	int getControl() const { return control; }
	const std::vector<std::unique_ptr<MappingLine>> &getLines() const { return lines; }
	int height() const;
	void follow(double elapsedSeconds);
	void flash() { light = 1.0f; } // it has just moved
	std::function<void(const instrument::MappingTarget &)> onPoint;
	std::function<void()> onReplace; // the next control that moves takes its place

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	juce::PopupMenu choices(); // each line does what it says
	void forgetAll();
	void forgetOne(const MappingLine &line);

	UiContext &ui;
	const int control;
	juce::String title, device;
	IconButton more{ui::IconId::caretDown, "What this control can become"};
	std::vector<std::unique_ptr<MappingLine>> lines;
	float light = 0.0f;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MappingCard)
};
