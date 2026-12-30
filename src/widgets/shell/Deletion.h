// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"

// Nothing is deleted without a yes: every deletion of the window goes through here. What a yes does is dropped when the
// `owner` is gone before the answer.
class Deletion
{
public:
	using Then = std::function<void()>;
	static void ask(UiContext &ui, juce::Component &owner, const juce::String &title, const juce::String &message, Then then, const juce::String &button = "Delete");
	// The same for a note, a step or a point, until the hand asks to be left alone with those; Home brings the question back.
	static void askDetail(UiContext &ui, juce::Component &owner, const juce::String &title, const juce::String &message, Then then);
	// Both, for those who know no window: whether it is a detail, the title, the message, the deletion.
	static std::function<void(bool, const juce::String &, const juce::String &, Then)> asking(UiContext &ui, juce::Component &owner);

	static constexpr const char *UNDO = " Ctrl+Z brings it back."; // ends the message

private:
	static Then guarded(juce::Component &owner, Then then);
	static void present(UiContext &ui, std::unique_ptr<Modal> question); // what it is about stays in sight until the answer
};
