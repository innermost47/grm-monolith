// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "models/midi/MappingLink.hpp"
#include "widgets/knobs/NumberDrag.h"
#include "widgets/knobs/Segments.h"
#include "widgets/mapping/RangeBar.h"
#include "widgets/shell/IconButton.h"
#include "widgets/shell/UiContext.h"

// One thing that a control moves: how far and which way for a parameter, what a hit does for a button.
class MappingLine final : public juce::Component
{
public:
	MappingLine(UiContext &context, const instrument::MappingLink &link);

	const instrument::MappingLink &getLink() const { return link; }
	void show(const instrument::MappingLink &now); // the same two things, another range
	void follow(); // at every frame
	int height() const;
	std::function<void(const instrument::MappingTarget &)> onPoint; // the mouse is on it, or has left it
	std::function<void()> onForget;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseEnter(const juce::MouseEvent &) override { point(); }
	void mouseExit(const juce::MouseEvent &) override { point(); }

private:
	void point();
	void set(float low, float high, bool reversed);
	void pull(bool low, int by, bool done);
	void type(bool low, const juce::String &text);
	void tell();
	void hold(bool held);

	UiContext &ui;
	instrument::MappingLink link;
	const juce::Colour colour;
	juce::RangedAudioParameter *parameter = nullptr;
	RangeBar bar;
	NumberDrag least{"Min"}, most{"Max"};
	juce::TextButton invert{"Invert"};
	std::unique_ptr<Segments> mode;
	IconButton forget{ui::IconId::cross, "Forget this link"};
	float from = 0.0f; // where the end was when its number was taken
	bool pulling = false, pointed = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MappingLine)
};
