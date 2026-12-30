// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <functional>
#include <memory>
#include "core/strings/sympathetic/SitarKeys.hpp"
#include "widgets/shell/UiContext.h"

// The keys that play the open strings of a sitar module. No two gestures share one: taking a key that is used gives its owner
// the key that was left.
class SitarKeySet
{
public:
	SitarKeySet(UiContext &context, const juce::String &prefix, std::function<void()> onChange);

	int key(int gesture) const { return keys[static_cast<std::size_t>(gesture)]; }
	bool shared(int gesture) const; // an old session may still have two gestures on one key
	void assign(int gesture, int key);
	void reset(int first, int end);

private:
	static constexpr int COUNT = instrument::sitar::COUNT;
	std::array<int, COUNT> keys{};
	std::array<std::unique_ptr<juce::ParameterAttachment>, COUNT> links;
};
