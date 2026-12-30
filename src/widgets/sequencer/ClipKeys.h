// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <optional>
#include "models/sequencer/ClipAct.hpp"

// The shortcuts of the clipboard, the same wherever something is written.
inline std::optional<instrument::ClipAct> clipActOf(const juce::KeyPress &key)
{
	using instrument::ClipAct;
	constexpr std::pair<char, ClipAct> LETTERS[] = {{'A', ClipAct::SelectAll}, {'X', ClipAct::Cut}, {'C', ClipAct::Copy}, {'V', ClipAct::Paste}, {'D', ClipAct::Duplicate}};
	for (const auto &[letter, act] : LETTERS)
		if (key == juce::KeyPress(letter, juce::ModifierKeys::commandModifier, 0))
			return act;
	if (key.isKeyCode(juce::KeyPress::deleteKey) || key.isKeyCode(juce::KeyPress::backspaceKey))
		return ClipAct::Delete;
	return std::nullopt;
}
